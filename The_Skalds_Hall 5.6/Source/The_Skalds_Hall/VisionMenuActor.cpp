#include "VisionMenuActor.h"
#include "VisionMenuWidget.h"
#include "Components/WidgetComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MotionControllerComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AVisionMenuActor::AVisionMenuActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	MenuWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("MenuWidget"));
	MenuWidget->SetupAttachment(Root);
	MenuWidget->SetWidgetClass(UVisionMenuWidget::StaticClass());
	MenuWidget->SetDrawSize(FVector2D(760.f, 780.f));
	MenuWidget->SetTwoSided(true);
	MenuWidget->SetWorldScale3D(FVector(0.068f));
	MenuWidget->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	MenuWidget->SetCollisionProfileName(TEXT("UI"));
	MenuWidget->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	MenuWidget->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	MenuWidget->SetWindowFocusable(true);
	MenuWidget->SetBlendMode(EWidgetBlendMode::Transparent);
	MenuWidget->SetBackgroundColor(FLinearColor::Transparent);

	LaserLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LaserLeft"));
	LaserRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LaserRight"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Game/Materials/M_VRLaser.M_VRLaser"));
	if (BaseMat.Succeeded()) LaserBaseMaterial = BaseMat.Object;

	for (UStaticMeshComponent* Laser : { LaserLeft.Get(), LaserRight.Get() })
	{
		Laser->SetupAttachment(Root);
		if (CylinderMesh.Succeeded()) Laser->SetStaticMesh(CylinderMesh.Object);
		if (LaserBaseMaterial) Laser->SetMaterial(0, LaserBaseMaterial);
		Laser->SetUsingAbsoluteLocation(true);
		Laser->SetUsingAbsoluteRotation(true);
		Laser->SetUsingAbsoluteScale(true);
		Laser->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Laser->SetCastShadow(false);
		Laser->SetGenerateOverlapEvents(false);
		Laser->SetVisibility(false);
	}

	CursorLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CursorLeft"));
	CursorRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CursorRight"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CursorMat(TEXT("/Game/Materials/M_VRCursorDot.M_VRCursorDot"));
	if (CursorMat.Succeeded()) CursorMaterial = CursorMat.Object;

	for (UStaticMeshComponent* Cursor : { CursorLeft.Get(), CursorRight.Get() })
	{
		Cursor->SetupAttachment(Root);
		if (PlaneMesh.Succeeded()) Cursor->SetStaticMesh(PlaneMesh.Object);
		if (CursorMaterial) Cursor->SetMaterial(0, CursorMaterial);
		Cursor->SetUsingAbsoluteLocation(true);
		Cursor->SetUsingAbsoluteRotation(true);
		Cursor->SetUsingAbsoluteScale(true);
		Cursor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cursor->SetCastShadow(false);
		Cursor->SetGenerateOverlapEvents(false);
		Cursor->SetVisibility(false);
	}
}

void AVisionMenuActor::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMeshComponent* Laser : { LaserLeft.Get(), LaserRight.Get() })
	{
		if (!Laser) continue;

		UMaterialInterface* BaseMat = Laser->GetMaterial(0);
		if (!BaseMat) BaseMat = LaserBaseMaterial.Get();
		if (!BaseMat) continue;

		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, Laser))
		{
			MID->SetVectorParameterValue(TEXT("Color"), LaserColor);
			Laser->SetMaterial(0, MID);
		}
	}

	for (UStaticMeshComponent* Cursor : { CursorLeft.Get(), CursorRight.Get() })
	{
		if (!Cursor) continue;

		UMaterialInterface* BaseCursorMat = CursorMaterial ? CursorMaterial.Get() : Cursor->GetMaterial(0);
		if (!BaseCursorMat) continue;

		if (UMaterialInstanceDynamic* CursorMID = UMaterialInstanceDynamic::Create(BaseCursorMat, Cursor))
		{
			CursorMID->SetVectorParameterValue(TEXT("Color"), LaserColor);
			Cursor->SetMaterial(0, CursorMID);
		}
	}

	bOpen = true;
	SetMenuOpen(false);
}

void AVisionMenuActor::ToggleMenu() { SetMenuOpen(!bOpen); }
void AVisionMenuActor::OpenMenu() { SetMenuOpen(true); }
void AVisionMenuActor::CloseMenu() { SetMenuOpen(false); }

void AVisionMenuActor::SetMenuOpen(bool bNewOpen)
{
	if (bOpen == bNewOpen) return;
	bOpen = bNewOpen;

	SetActorHiddenInGame(!bOpen);
	SetActorTickEnabled(bOpen);
	SetActorEnableCollision(bOpen);
	if (MenuWidget) MenuWidget->SetVisibility(bOpen);

	if (bOpen)
	{
		bRepositioning = false;
		SetActorLocation(ComputeTargetLocation());
		FVector ViewLoc;
		FRotator ViewRot;
		if (GetPlayerView(ViewLoc, ViewRot))
		{
			FRotator LookAt = (ViewLoc - GetActorLocation()).Rotation();
			LookAt.Pitch = 0.f;
			LookAt.Roll = 0.f;
			SetActorRotation(LookAt);
		}
		FindPointers();
	}
	else
	{
		ReleasePointers();
		if (LaserLeft) LaserLeft->SetVisibility(false);
		if (LaserRight) LaserRight->SetVisibility(false);
		if (CursorLeft) CursorLeft->SetVisibility(false);
		if (CursorRight) CursorRight->SetVisibility(false);
	}
}

void AVisionMenuActor::FindPointers()
{
	PointerLeft = nullptr;
	PointerRight = nullptr;

	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn) return;

	TInlineComponentArray<UWidgetInteractionComponent*> Pointers(Pawn);
	for (UWidgetInteractionComponent* Pointer : Pointers)
	{
		FString HandName = Pointer->GetName();
		for (const USceneComponent* Parent = Pointer->GetAttachParent(); Parent; Parent = Parent->GetAttachParent())
		{
			if (const UMotionControllerComponent* Hand = Cast<UMotionControllerComponent>(Parent))
			{
				HandName = Hand->MotionSource.ToString();
				break;
			}
		}

		if (HandName.Contains(TEXT("Left")))
		{
			if (!PointerLeft) PointerLeft = Pointer;
		}
		else if (!PointerRight)
		{
			PointerRight = Pointer;
		}
	}
}

void AVisionMenuActor::ReleasePointers()
{
	for (UWidgetInteractionComponent* Pointer : { PointerLeft.Get(), PointerRight.Get() })
	{
		if (Pointer)
		{
			Pointer->ReleasePointerKey(EKeys::LeftMouseButton);
		}
	}
}

void AVisionMenuActor::UpdateLaser(const UWidgetInteractionComponent* Pointer, UStaticMeshComponent* Laser, UStaticMeshComponent* Cursor) const
{
	if (!Laser) return;

	if (!Pointer)
	{
		Laser->SetVisibility(false);
		if (Cursor) Cursor->SetVisibility(false);
		return;
	}

	const FVector Start = Pointer->GetComponentLocation();
	const FVector Direction = Pointer->GetForwardVector();
	float Length = FMath::Min(Pointer->InteractionDistance, 150.f);
	const FHitResult& Hit = Pointer->GetLastHitResult();

	if (Hit.bBlockingHit)
	{
		Length = FMath::Max(static_cast<float>(FVector::Dist(Start, Hit.ImpactPoint)), 1.f);
		if (Cursor)
		{
			FVector Normal = Hit.ImpactNormal.GetSafeNormal();
			if (Normal.IsNearlyZero()) Normal = -Direction;

			const FRotator PlaneRot = FRotationMatrix::MakeFromZ(Normal).Rotator();
			Cursor->SetWorldLocationAndRotation(Hit.ImpactPoint + Normal * 0.5f, PlaneRot);
			Cursor->SetWorldScale3D(FVector(0.025f, 0.025f, 1.f));
			Cursor->SetVisibility(true);
		}
	}
	else if (Cursor)
	{
		Cursor->SetVisibility(false);
	}

	Laser->SetWorldLocationAndRotation(Start + Direction * (Length * 0.5f), FRotationMatrix::MakeFromZ(Direction).Rotator());
	Laser->SetWorldScale3D(FVector(LaserThickness / 100.f, LaserThickness / 100.f, Length / 100.f));
	Laser->SetVisibility(true);
}

void AVisionMenuActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateLaser(PointerLeft, LaserLeft, CursorLeft);
	UpdateLaser(PointerRight, LaserRight, CursorRight);

	FVector ViewLoc;
	FRotator ViewRot;
	if (!GetPlayerView(ViewLoc, ViewRot)) return;

	const FVector Target = ComputeTargetLocation();
	if (RecenterAngleDeg <= 0.f)
	{
		bRepositioning = true;
	}
	else if (!bRepositioning)
	{
		FVector ToMenu = GetActorLocation() - ViewLoc;
		ToMenu.Z = 0.f;
		FVector Forward = ViewRot.Vector();
		Forward.Z = 0.f;
		const float CosAngle = FVector::DotProduct(ToMenu.GetSafeNormal(), Forward.GetSafeNormal());
		const bool bOutOfView = CosAngle < FMath::Cos(FMath::DegreesToRadians(RecenterAngleDeg));
		const bool bTooFar = FVector::DistSquared(GetActorLocation(), Target) > FMath::Square(DistanceFromPlayer);
		bRepositioning = bOutOfView || bTooFar;
	}

	if (bRepositioning)
	{
		SetActorLocation(FMath::VInterpTo(GetActorLocation(), Target, DeltaTime, FollowSpeed));
		if (RecenterAngleDeg > 0.f && FVector::DistSquared(GetActorLocation(), Target) < FMath::Square(2.f))
		{
			bRepositioning = false;
		}
	}

	FRotator LookAt = (ViewLoc - GetActorLocation()).Rotation();
	LookAt.Pitch = 0.f;
	LookAt.Roll = 0.f;
	SetActorRotation(LookAt);
}

bool AVisionMenuActor::GetPlayerView(FVector& OutLocation, FRotator& OutRotation) const
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) return false;
	PC->GetPlayerViewPoint(OutLocation, OutRotation);
	return true;
}

FVector AVisionMenuActor::ComputeTargetLocation() const
{
	FVector ViewLoc;
	FRotator ViewRot;
	if (!GetPlayerView(ViewLoc, ViewRot)) return GetActorLocation();
	FVector Forward = ViewRot.Vector();
	Forward.Z = 0.f;
	Forward.Normalize();
	return ViewLoc + Forward * DistanceFromPlayer - FVector(0.f, 0.f, 10.f);
}
