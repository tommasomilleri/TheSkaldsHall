#include "MjolnirRecallComponent.h"
#include "MotionControllerComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Kismet/GameplayStatics.h"

UMjolnirRecallComponent::UMjolnirRecallComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UMjolnirRecallComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!Owner) return;

	HammerPrimitive = Cast<UPrimitiveComponent>(Owner->GetRootComponent());
	if (!HammerPrimitive)
	{
		HammerPrimitive = Owner->FindComponentByClass<UPrimitiveComponent>();
	}

	if (FlightLoopSound && HammerPrimitive)
	{
		FlightAudio = NewObject<UAudioComponent>(Owner, TEXT("MjolnirFlightAudio"));
		FlightAudio->SetSound(FlightLoopSound);
		FlightAudio->bAutoActivate = false;
		FlightAudio->bAllowSpatialization = true;
		if (BinauralAttenuation)
		{
			FlightAudio->AttenuationSettings = BinauralAttenuation;
		}
		FlightAudio->SetupAttachment(HammerPrimitive);
		FlightAudio->RegisterComponent();
	}
}

bool UMjolnirRecallComponent::IsAlreadyHeld() const
{
	if (!HammerPrimitive) return false;
	for (const USceneComponent* P = HammerPrimitive->GetAttachParent(); P; P = P->GetAttachParent())
	{
		if (P->IsA<UMotionControllerComponent>())
		{
			return true;
		}
	}
	return false;
}

void UMjolnirRecallComponent::StartRecall(UMotionControllerComponent* TargetController)
{
	if (!TargetController || !HammerPrimitive || bIsRecalling || IsAlreadyHeld())
	{
		return;
	}

	TargetHand = TargetController;
	StartLocation = HammerPrimitive->GetComponentLocation();
	LastLocation = StartLocation;
	CurrentVelocity = FVector::ZeroVector;

	const float Dist = FVector::Dist(StartLocation, TargetHand->GetComponentLocation());
	FlightDuration = FMath::Clamp(Dist / FMath::Max(RecallSpeed, 100.f), MinFlightDuration, MaxFlightDuration);
	ElapsedTime = 0.f;

	// Salva e disattiva fisica/collisione così non si incastra su tavoli o sul Pawn
	SavedCollisionEnabled = HammerPrimitive->GetCollisionEnabled();
	HammerPrimitive->SetSimulatePhysics(false);
	HammerPrimitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (FlightAudio)
	{
		FlightAudio->FadeIn(0.12f);
	}

	bIsRecalling = true;
	SetComponentTickEnabled(true);
}

void UMjolnirRecallComponent::CancelRecall()
{
	if (!bIsRecalling) return;

	bIsRecalling = false;
	SetComponentTickEnabled(false);

	if (FlightAudio)
	{
		FlightAudio->FadeOut(0.15f, 0.f);
	}

	if (HammerPrimitive)
	{
		HammerPrimitive->SetCollisionEnabled(SavedCollisionEnabled);
		HammerPrimitive->SetSimulatePhysics(true);
		HammerPrimitive->SetPhysicsLinearVelocity(CurrentVelocity * 0.45f);
	}

	TargetHand = nullptr;
}

void UMjolnirRecallComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsRecalling || !IsValid(TargetHand) || !IsValid(HammerPrimitive))
	{
		CancelRecall();
		return;
	}

	ElapsedTime += DeltaTime;
	const float Alpha = FMath::Clamp(ElapsedTime / FlightDuration, 0.f, 1.f);

	// Parte con uno strappo morbido e accelera verso la mano (effetto "richiamo magnetico")
	const float T = FMath::InterpEaseIn(0.f, 1.f, Alpha, 1.7f);
	const FVector HandLoc = TargetHand->GetComponentLocation();

	// Parabola leggera che si azzera perfettamente in partenza e in arrivo
	const float ArcOffset = FMath::Sin(Alpha * PI) * ArcHeight;
	const FVector NewLoc = FMath::Lerp(StartLocation, HandLoc, T) + FVector(0.f, 0.f, ArcOffset);

	if (DeltaTime > KINDA_SMALL_NUMBER)
	{
		CurrentVelocity = (NewLoc - LastLocation) / DeltaTime;
	}
	LastLocation = NewLoc;

	// Rotazione: gira su se stesso nel primo 70% del volo, poi si allinea al palmo
	const FQuat DesiredHandQuat = TargetHand->GetComponentQuat() * FinalHandRotationOffset.Quaternion();
	FQuat NewQuat;
	if (Alpha < 0.7f)
	{
		const FQuat SpinDelta(HammerPrimitive->GetRightVector(), FMath::DegreesToRadians(SpinSpeedDegPerSec * DeltaTime));
		NewQuat = SpinDelta * HammerPrimitive->GetComponentQuat();
	}
	else
	{
		const float AlignAlpha = (Alpha - 0.7f) / 0.3f;
		NewQuat = FQuat::Slerp(HammerPrimitive->GetComponentQuat(), DesiredHandQuat, FMath::Clamp(AlignAlpha * 10.f * DeltaTime + 0.15f, 0.f, 1.f));
	}

	HammerPrimitive->SetWorldLocationAndRotation(NewLoc, NewQuat);

	if (Alpha >= 1.f || FVector::Dist(NewLoc, HandLoc) <= CatchDistance)
	{
		FinishCatch();
	}
}

void UMjolnirRecallComponent::FinishCatch()
{
	bIsRecalling = false;
	SetComponentTickEnabled(false);

	if (FlightAudio)
	{
		FlightAudio->Stop();
	}

	UMotionControllerComponent* CaughtBy = TargetHand;
	TargetHand = nullptr;

	if (HammerPrimitive && IsValid(CaughtBy))
	{
		const FQuat DesiredHandQuat = CaughtBy->GetComponentQuat() * FinalHandRotationOffset.Quaternion();
		HammerPrimitive->SetWorldLocationAndRotation(CaughtBy->GetComponentLocation(), DesiredHandQuat);
		HammerPrimitive->SetCollisionEnabled(SavedCollisionEnabled);

		if (CatchImpactSound)
		{
			UGameplayStatics::PlaySoundAtLocation(
				this,
				CatchImpactSound,
				CaughtBy->GetComponentLocation(),
				1.f, 1.f, 0.f,
				BinauralAttenuation);
		}
	}

	OnHammerArrived.Broadcast(CaughtBy);
}
