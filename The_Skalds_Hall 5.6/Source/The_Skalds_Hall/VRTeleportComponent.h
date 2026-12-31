#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "VRTeleportComponent.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnTeleportArcUpdated,
	const TArray<FVector>&, Points, FVector, Destination, bool, bValid);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTeleported, FVector, NewLocation);

UCLASS(ClassGroup = (VR), meta = (BlueprintSpawnableComponent))
class THE_SKALDS_HALL_API UVRTeleportComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UVRTeleportComponent();

	UPROPERTY(BlueprintAssignable, Category = "VR|Teleport")
	FOnTeleportArcUpdated OnArcUpdated;

	UPROPERTY(BlueprintAssignable, Category = "VR|Teleport")
	FOnTeleported OnTeleported;

	/** Inizia a mirare (chiamalo quando spingi lo stick avanti). */
	UFUNCTION(BlueprintCallable, Category = "VR|Teleport")
	void StartAiming(USceneComponent* AimSource);

	/** Conferma: blink + teleport. */
	UFUNCTION(BlueprintCallable, Category = "VR|Teleport")
	void ConfirmTeleport(float SnapYaw = 0.f);

	/** Annulla la mira senza teleportare. */
	UFUNCTION(BlueprintCallable, Category = "VR|Teleport")
	void CancelAiming();

	UFUNCTION(BlueprintPure, Category = "VR|Teleport")
	bool HasValidDestination() const { return bHasValidDest; }

	/** Velocita' iniziale dell'arco (cm/s). */
	UPROPERTY(EditAnywhere, Category = "VR|Teleport", meta = (ClampMin = "100.0"))
	float LaunchSpeed = 900.f;

	/** Durata fade a nero (blink out). */
	UPROPERTY(EditAnywhere, Category = "VR|Teleport", meta = (ClampMin = "0.01"))
	float FadeOutTime = 0.1f;

	/** Durata ritorno dal nero (blink in). */
	UPROPERTY(EditAnywhere, Category = "VR|Teleport", meta = (ClampMin = "0.01"))
	float FadeInTime = 0.15f;

	/** Tolleranza di proiezione sulla NavMesh (cm). */
	UPROPERTY(EditAnywhere, Category = "VR|Teleport")
	FVector NavProjectionExtent = FVector(50.f, 50.f, 100.f);

	/** Materiale dell'arco (carica di default /Game/Materials/M_VRLaser). */
	UPROPERTY(EditAnywhere, Category = "VR|Teleport|Visuals")
	TObjectPtr<UMaterialInterface> LaserMaterial;

	/** Materiale del disco a terra (carica di default /Game/Materials/M_VRCursorDot). */
	UPROPERTY(EditAnywhere, Category = "VR|Teleport|Visuals")
	TObjectPtr<UMaterialInterface> CursorMaterial;

	/** Raggio del raggio laser in cm. */
	UPROPERTY(EditAnywhere, Category = "VR|Teleport|Visuals", meta = (ClampMin = "0.1"))
	float BeamRadiusCm = 0.8f;

	/** Diametro del disco di atterraggio a terra in cm. */
	UPROPERTY(EditAnywhere, Category = "VR|Teleport|Visuals", meta = (ClampMin = "5.0"))
	float LandingMarkerDiameterCm = 55.f;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Source;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeamMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CursorMID;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ArcSegments;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LandingMarker;

	FVector ValidDestination = FVector::ZeroVector;
	bool bHasValidDest = false;
	bool bTeleportInProgress = false;

	void DoTeleport(float SnapYaw);
	void EnsureVisualsCreated(int32 NeededSegments);
	void UpdateVisuals(const TArray<FVector>& Points);
	void HideVisuals();

	FTimerHandle FadeTimer;
};
