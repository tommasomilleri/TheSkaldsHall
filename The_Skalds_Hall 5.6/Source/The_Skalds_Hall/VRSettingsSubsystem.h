#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/SaveGame.h"
#include "Engine/TimerHandle.h"
#include "VRSettingsSubsystem.generated.h"

class APawn;
class UWorld;

/** Dati persistenti delle impostazioni VR e di gameplay. */
UCLASS()
class THE_SKALDS_HALL_API UVRSettingsSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	float MasterVolume = 1.f;

	UPROPERTY()
	bool bSeatedMode = false;

	UPROPERTY()
	float HeightOffset = 0.f;

	UPROPERTY()
	bool bHapticsEnabled = true;

	UPROPERTY()
	float ThrowVelocityScale = 1.2f;

	UPROPERTY()
	bool bAutoReturnObjects = true;

	UPROPERTY()
	bool bEasyAxeMode = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnVRSettingsChanged);

/**
 * Backend centralizzato delle impostazioni VR e delle variabili di gameplay.
 */
UCLASS()
class THE_SKALDS_HALL_API UVRSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UPROPERTY(BlueprintAssignable, Category = "VR Settings")
	FOnVRSettingsChanged OnSettingsChanged;

	// ---------- Comfort VR & Audio ----------
	UFUNCTION(BlueprintCallable, Category = "VR Settings")
	void SetMasterVolume(float NewVolume);

	UFUNCTION(BlueprintPure, Category = "VR Settings")
	float GetMasterVolume() const { return MasterVolume; }

	UFUNCTION(BlueprintCallable, Category = "VR Settings")
	void RecenterView();

	UFUNCTION(BlueprintCallable, Category = "VR Settings")
	void SetSeatedMode(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "VR Settings")
	bool IsSeatedMode() const { return bSeatedMode; }

	UFUNCTION(BlueprintCallable, Category = "VR Settings")
	void SetHeightOffset(float NewOffset);

	UFUNCTION(BlueprintPure, Category = "VR Settings")
	float GetHeightOffset() const { return HeightOffset; }

	UFUNCTION(BlueprintPure, Category = "VR Settings")
	float GetTotalCameraZOffset() const;

	UFUNCTION(BlueprintCallable, Category = "VR Settings")
	void SetHapticsEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "VR Settings")
	bool IsHapticsEnabled() const { return bHapticsEnabled; }

	// ---------- Variabili Gameplay ----------
	UFUNCTION(BlueprintCallable, Category = "VR Settings|Gameplay")
	void SetThrowVelocityScale(float NewScale);

	UFUNCTION(BlueprintPure, Category = "VR Settings|Gameplay")
	float GetThrowVelocityScale() const { return ThrowVelocityScale; }

	UFUNCTION(BlueprintCallable, Category = "VR Settings|Gameplay")
	void SetAutoReturnObjects(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "VR Settings|Gameplay")
	bool IsAutoReturnObjects() const { return bAutoReturnObjects; }

	UFUNCTION(BlueprintCallable, Category = "VR Settings|Gameplay")
	void SetEasyAxeMode(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "VR Settings|Gameplay")
	bool IsEasyAxeMode() const { return bEasyAxeMode; }

	UFUNCTION(BlueprintCallable, Category = "VR Settings|Gameplay")
	void ResetAllTargets();

	UFUNCTION(BlueprintCallable, Category = "VR Settings")
	void ApplySettingsToWorld(UWorld* TargetWorld);

	UFUNCTION(BlueprintCallable, Category = "VR Settings")
	void SaveSettings();

private:
	float MasterVolume = 1.f;
	bool bSeatedMode = false;
	float HeightOffset = 0.f;
	bool bHapticsEnabled = true;

	float ThrowVelocityScale = 1.2f;
	bool bAutoReturnObjects = true;
	bool bEasyAxeMode = false;

	FTimerHandle SaveDebounceTimer;
	TWeakObjectPtr<APawn> LastOffsetPawn;
	float LastAppliedZOffset = 0.f;

	static constexpr float SeatedModeZBoost = 45.f;

	void LoadSettings();
	void ApplyVolume() const;
	void ApplyHeightToPawn(APawn* Pawn);
	void NotifyChanged();
};
