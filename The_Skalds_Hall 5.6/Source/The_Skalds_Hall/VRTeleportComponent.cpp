#include "VRTeleportComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

UVRTeleportComponent::UVRTeleportComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylFinder.Succeeded())
	{
		CylinderMesh = CylFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> LaserFinder(
		TEXT("/Game/Materials/M_VRLaser.M_VRLaser"));
	if (LaserFinder.Succeeded())
	{
		LaserMaterial = LaserFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CursorFinder(
		TEXT("/Game/Materials/M_VRCursorDot.M_VRCursorDot"));
	if (CursorFinder.Succeeded())
	{
		CursorMaterial = CursorFinder.Object;
	}
}

void UVRTeleportComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FadeTimer);
	}
	HideVisuals();
	Super::EndPlay(EndPlayReason);
}

void UVRTeleportComponent::StartAiming(USceneComponent* AimSource)
{
	if (bTeleportInProgress || !AimSource) return;
	Source = AimSource;
	SetComponentTickEnabled(true);
}

void UVRTeleportComponent::CancelAiming()
{
	Source = nullptr;
	bHasValidDest = false;
	HideVisuals();
	static const TArray<FVector> Empty;
	OnArcUpdated.Broadcast(Empty, FVector::ZeroVector, false);
	SetComponentTickEnabled(false);
}

void UVRTeleportComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* World = GetWorld();
	if (!Source || !World)
	{
		CancelAiming();
		return;
	}

	FPredictProjectilePathParams Params(
		0.f,
		Source->GetComponentLocation(),
		Source->GetForwardVector() * LaunchSpeed,
		2.f);
	Params.bTraceWithCollision = true;
	Params.TraceChannel = ECC_WorldStatic;
	Params.SimFrequency = 15.f;
	Params.ActorsToIgnore.Add(GetOwner());

	FPredictProjectilePathResult Result;
	bHasValidDest = false;

	if (UGameplayStatics::PredictProjectilePath(this, Params, Result))
	{
		if (const UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(World))
		{
			FNavLocation NavLoc;
			if (Nav->ProjectPointToNavigation(
				Result.HitResult.Location, NavLoc, NavProjectionExtent))
			{
				ValidDestination = NavLoc.Location;
				bHasValidDest = true;
			}
		}
	}

	TArray<FVector> Pts;
	Pts.Reserve(Result.PathData.Num());
	for (const FPredictProjectilePathPointData& P : Result.PathData)
	{
		Pts.Add(P.Location);
	}

	UpdateVisuals(Pts);
	OnArcUpdated.Broadcast(Pts, ValidDestination, bHasValidDest);
}

void UVRTeleportComponent::ConfirmTeleport(float SnapYaw)
{
	if (bTeleportInProgress) return;
	if (!bHasValidDest)
	{
		CancelAiming();
		return;
	}

	HideVisuals();

	UWorld* World = GetWorld();
	APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);

	if (!World || !Cam)
	{
		DoTeleport(SnapYaw);
		return;
	}

	bTeleportInProgress = true;
	SetComponentTickEnabled(false);

	Cam->StartCameraFade(0.f, 1.f, FadeOutTime, FLinearColor::Black, false, true);

	TWeakObjectPtr<UVRTeleportComponent> WeakThis(this);
	World->GetTimerManager().SetTimer(FadeTimer,
		[WeakThis, SnapYaw]()
		{
			if (!WeakThis.IsValid()) return;
			WeakThis->DoTeleport(SnapYaw);
			if (APlayerCameraManager* C = UGameplayStatics::GetPlayerCameraManager(WeakThis.Get(), 0))
			{
				C->StartCameraFade(1.f, 0.f, WeakThis->FadeInTime, FLinearColor::Black);
			}
			WeakThis->bTeleportInProgress = false;
		},
		FadeOutTime, false);
}

void UVRTeleportComponent::DoTeleport(float SnapYaw)
{
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		FRotator NewRot = Pawn->GetActorRotation();
		NewRot.Yaw += SnapYaw;
		Pawn->TeleportTo(ValidDestination, NewRot);
		OnTeleported.Broadcast(ValidDestination);
	}
	CancelAiming();
}

void UVRTeleportComponent::EnsureVisualsCreated(int32 NeededSegments)
{
	AActor* Owner = GetOwner();
	if (!Owner || !CylinderMesh) return;

	if (!BeamMID && LaserMaterial)
	{
		BeamMID = UMaterialInstanceDynamic::Create(LaserMaterial, this);
	}
	if (!CursorMID && CursorMaterial)
	{
		CursorMID = UMaterialInstanceDynamic::Create(CursorMaterial, this);
	}

	UMaterialInterface* SegMat = BeamMID
		? static_cast<UMaterialInterface*>(BeamMID.Get())
		: LaserMaterial.Get();
	UMaterialInterface* MarkMat = CursorMID
		? static_cast<UMaterialInterface*>(CursorMID.Get())
		: (CursorMaterial ? CursorMaterial.Get() : SegMat);

	USceneComponent* Root = Owner->GetRootComponent();

	auto SetupComp = [this, Root](UStaticMeshComponent* Comp, UMaterialInterface* Mat)
		{
			Comp->SetMobility(EComponentMobility::Movable);
			Comp->SetStaticMesh(CylinderMesh);
			if (Mat) Comp->SetMaterial(0, Mat);
			Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Comp->SetGenerateOverlapEvents(false);
			Comp->SetCastShadow(false);
			Comp->SetCanEverAffectNavigation(false);
			Comp->SetUsingAbsoluteLocation(true);
			Comp->SetUsingAbsoluteRotation(true);
			Comp->SetUsingAbsoluteScale(true);
			Comp->SetVisibility(false);
			if (Root)
			{
				Comp->SetupAttachment(Root);
			}
			Comp->RegisterComponent();
		};

	const int32 Cap = FMath::Min(NeededSegments, 64);
	while (ArcSegments.Num() < Cap)
	{
		UStaticMeshComponent* Seg = NewObject<UStaticMeshComponent>(Owner);
		SetupComp(Seg, SegMat);
		ArcSegments.Add(Seg);
	}

	if (!LandingMarker)
	{
		LandingMarker = NewObject<UStaticMeshComponent>(Owner);
		SetupComp(LandingMarker, MarkMat);
	}
}

void UVRTeleportComponent::UpdateVisuals(const TArray<FVector>& Points)
{
	const int32 NumSegments = FMath::Max(0, Points.Num() - 1);
	EnsureVisualsCreated(NumSegments);

	const FLinearColor Col = bHasValidDest
		? FLinearColor(0.f, 0.9f, 1.f, 1.f)
		: FLinearColor(1.f, 0.1f, 0.1f, 1.f);

	auto ApplyColor = [&Col](UMaterialInstanceDynamic* MID)
		{
			if (!MID) return;
			MID->SetVectorParameterValue(TEXT("Color"), Col);
			MID->SetVectorParameterValue(TEXT("EmissiveColor"), Col);
			MID->SetVectorParameterValue(TEXT("Tint"), Col);
		};
	ApplyColor(BeamMID);
	ApplyColor(CursorMID);

	const float XYScale = BeamRadiusCm / 50.f;
	for (int32 i = 0; i < ArcSegments.Num(); ++i)
	{
		UStaticMeshComponent* Seg = ArcSegments[i];
		if (!Seg) continue;

		if (i < NumSegments)
		{
			const FVector& A = Points[i];
			const FVector& B = Points[i + 1];
			const FVector Delta = B - A;
			const float Len = Delta.Size();

			if (Len > 0.1f)
			{
				const FVector Mid = (A + B) * 0.5f;
				const FQuat Rot = FRotationMatrix::MakeFromZ(Delta / Len).ToQuat();
				Seg->SetWorldLocationAndRotation(Mid, Rot);
				Seg->SetWorldScale3D(FVector(XYScale, XYScale, Len / 100.f));
				Seg->SetVisibility(true);
			}
			else
			{
				Seg->SetVisibility(false);
			}
		}
		else
		{
			Seg->SetVisibility(false);
		}
	}

	if (LandingMarker)
	{
		if (bHasValidDest)
		{
			const float MarkerScale = LandingMarkerDiameterCm / 100.f;
			LandingMarker->SetWorldLocationAndRotation(
				ValidDestination + FVector(0.f, 0.f, 2.f), FQuat::Identity);
			LandingMarker->SetWorldScale3D(FVector(MarkerScale, MarkerScale, 0.015f));
			LandingMarker->SetVisibility(true);
		}
		else
		{
			LandingMarker->SetVisibility(false);
		}
	}
}

void UVRTeleportComponent::HideVisuals()
{
	for (UStaticMeshComponent* Seg : ArcSegments)
	{
		if (Seg) Seg->SetVisibility(false);
	}
	if (LandingMarker)
	{
		LandingMarker->SetVisibility(false);
	}
}
