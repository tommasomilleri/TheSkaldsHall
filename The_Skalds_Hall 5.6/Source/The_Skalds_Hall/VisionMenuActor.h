#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VisionMenuActor.generated.h"

class UWidgetComponent;
class UWidgetInteractionComponent;
class UStaticMeshComponent;
class UMaterialInterface;

UCLASS()
class THE_SKALDS_HALL_API AVisionMenuActor : public AActor
{
	GENERATED_BODY()

public:
	AVisionMenuActor();

	UPROPERTY(VisibleAnywhere, Category = "Menu")
	TObjectPtr<UWidgetComponent> MenuWidget;

	UPROPERTY(EditAnywhere, Category = "Menu")
	float DistanceFromPlayer = 120.f;

	UPROPERTY(EditAnywhere, Category = "Menu")
	float FollowSpeed = 5.f;

	UPROPERTY(EditAnywhere, Category = "Menu", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float RecenterAngleDeg = 40.f;

	UPROPERTY(EditAnywhere, Category = "Menu|Laser", meta = (ClampMin = "0.05"))
	float LaserThickness = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Menu|Laser")
	FLinearColor LaserColor = FLinearColor(0.85f, 0.75f, 0.45f, 1.f);

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ToggleMenu();

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void OpenMenu();

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void CloseMenu();

	UFUNCTION(BlueprintPure, Category = "Menu")
	bool IsMenuOpen() const { return bOpen; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Menu|Laser")
	TObjectPtr<UStaticMeshComponent> LaserLeft;

	UPROPERTY(VisibleAnywhere, Category = "Menu|Laser")
	TObjectPtr<UStaticMeshComponent> LaserRight;
	UPROPERTY(VisibleAnywhere, Category = "Menu | Laser")
	TObjectPtr<UStaticMeshComponent> CursorLeft;

	UPROPERTY(VisibleAnywhere, Category = "Menu | Laser")
	TObjectPtr<UStaticMeshComponent> CursorRight;

	UPROPERTY(EditDefaultsOnly, Category = "Menu | Laser")
	TObjectPtr<UMaterialInterface> CursorMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> LaserBaseMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UWidgetInteractionComponent> PointerLeft;

	UPROPERTY(Transient)
	TObjectPtr<UWidgetInteractionComponent> PointerRight;

	bool bOpen = false;
	bool bRepositioning = false;

	void SetMenuOpen(bool bNewOpen);
	void FindPointers();
	void ReleasePointers();
	void UpdateLaser(const UWidgetInteractionComponent* Pointer, UStaticMeshComponent* Laser, UStaticMeshComponent* Cursor) const;

	bool GetPlayerView(FVector& OutLocation, FRotator& OutRotation) const;
	FVector ComputeTargetLocation() const;
};
