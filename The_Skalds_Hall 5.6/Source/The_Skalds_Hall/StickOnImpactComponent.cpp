#include "StickOnImpactComponent.h"
#include "ThrowTargetComponent.h"
#include "HandGrabComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"

UStickOnImpactComponent::UStickOnImpactComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UStickOnImpactComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	if (!Owner) return;

	Mesh = UHandGrabComponent::FindMainMesh(Owner);
	if (!Mesh) return;

	TArray<UBoxComponent*> Boxes;
	Owner->GetComponents<UBoxComponent>(Boxes);
	for (UBoxComponent* Box : Boxes)
	{
		if (Box && Box->ComponentHasTag(BladeTag))
		{
			BladeBox = Box;
			break;
		}
	}

	Mesh->SetNotifyRigidBodyCollision(true);
	Mesh->OnComponentHit.AddDynamic(this, &UStickOnImpactComponent::HandleHit);
}

void UStickOnImpactComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// Velocita' prima dell'urto: nel callback e' gia' stata modificata dalla fisica.
	if (Mesh && Mesh->IsSimulatingPhysics())
	{
		LastVelocity = Mesh->GetPhysicsLinearVelocity();
	}
}

void UStickOnImpactComponent::HandleHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	if (!Mesh || !Mesh->IsSimulatingPhysics() || !OtherComp || !OtherActor) return;
	if (!OtherActor->ActorHasTag(TargetTag) && !OtherComp->ComponentHasTag(TargetTag)) return;

	const float Speed = LastVelocity.Size();
	if (Speed < MinStickSpeed) return;

	// 1. Il punto d'impatto deve cadere dentro il box del filo della lama.
	if (BladeBox)
	{
		const FVector LocalHit = BladeBox->GetComponentTransform().InverseTransformPositionNoScale(Hit.ImpactPoint);
		const FVector Extent = BladeBox->GetScaledBoxExtent() + FVector(BladeHitTolerance);
		const bool bHitOnBlade =
			FMath::Abs(LocalHit.X) <= Extent.X &&
			FMath::Abs(LocalHit.Y) <= Extent.Y &&
			FMath::Abs(LocalHit.Z) <= Extent.Z;
		if (!bHitOnBlade) return;
	}

	// 2. La lama deve puntare dentro la superficie del bersaglio (scarta i colpi di piatto).
	const FVector Dir = LastVelocity / Speed;
	const FVector IntoTarget = -Hit.ImpactNormal.GetSafeNormal();
	const FVector BladeDir = BladeBox
		? BladeBox->GetForwardVector()
		: Mesh->GetComponentTransform().TransformVectorNoScale(BladeAxis).GetSafeNormal();

	if (MinBladeDot > -1.f && !IntoTarget.IsNearlyZero() && FVector::DotProduct(BladeDir, IntoTarget) < MinBladeDot)
	{
		return;
	}

	TWeakObjectPtr<UStaticMeshComponent> WeakMesh = Mesh;
	TWeakObjectPtr<UPrimitiveComponent> WeakTarget = OtherComp;
	TWeakObjectPtr<AActor> WeakActor = OtherActor;
	const FTransform ImpactTransform = Mesh->GetComponentTransform();
	const FVector ImpactPoint = Hit.ImpactPoint;
	const FVector StickDir = !IntoTarget.IsNearlyZero() ? IntoTarget : Dir;
	const float Depth = PenetrationDepth;
	USoundBase* Sound = StickSound;

	// Le modifiche alla fisica dentro il callback d'urto vanno rimandate al frame dopo.
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,
		[WeakMesh, WeakTarget, WeakActor, ImpactTransform, StickDir, ImpactPoint, Depth, Sound, this]()
		{
			if (!WeakMesh.IsValid() || !WeakTarget.IsValid()) return;
			UStaticMeshComponent* M = WeakMesh.Get();
			if (!M->IsSimulatingPhysics()) return;

			M->SetSimulatePhysics(false);
			M->SetWorldTransform(ImpactTransform, false, nullptr, ETeleportType::TeleportPhysics);
			M->AddWorldOffset(StickDir * Depth);
			M->AttachToComponent(WeakTarget.Get(), FAttachmentTransformRules::KeepWorldTransform);

			if (Sound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, Sound, ImpactPoint);
			}
			if (WeakActor.IsValid())
			{
				if (UThrowTargetComponent* T = WeakActor->FindComponentByClass<UThrowTargetComponent>())
				{
					T->RegisterHit(ImpactPoint);
				}
			}
		}));
}
