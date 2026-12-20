#include "VRSettingsSubsystem.h"
#include "VRHandComponent.h"
#include "HandGrabComponent.h"
#include "StickOnImpactComponent.h"
#include "ThrowTargetComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

static const FString SettingsSlot = TEXT("VRSettings");

void UVRSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadSettings();
	ApplyVolume();
}

void UVRSettingsSubsystem::SetMasterVolume(float NewVolume)
{
	MasterVolume = FMath::Clamp(NewVolume, 0.f, 1.f);
	ApplyVolume();
	NotifyChanged();
}

void UVRSettingsSubsystem::RecenterView()
{
	UHeadMountedDisplayFunctionLibrary::ResetOrientationAndPosition();
}

void UVRSettingsSubsystem::SetSeatedMode(bool bEnabled)
{
	bSeatedMode = bEnabled;
	NotifyChanged();
}

void UVRSettingsSubsystem::SetHeightOffset(float NewOffset)
{
	HeightOffset = FMath::Clamp(NewOffset, -30.f, 30.f);
	NotifyChanged();
}

float UVRSettingsSubsystem::GetTotalCameraZOffset() const
{
	return HeightOffset + (bSeatedMode ? SeatedModeZBoost : 0.f);
}

void UVRSettingsSubsystem::SetHapticsEnabled(bool bEnabled)
{
	bHapticsEnabled = bEnabled;
	NotifyChanged();
}

void UVRSettingsSubsystem::SetThrowVelocityScale(float NewScale)
{
	ThrowVelocityScale = FMath::Clamp(NewScale, 0.6f, 2.0f);
	NotifyChanged();
}

void UVRSettingsSubsystem::SetAutoReturnObjects(bool bEnabled)
{
	bAutoReturnObjects = bEnabled;
	NotifyChanged();
}

void UVRSettingsSubsystem::SetEasyAxeMode(bool bEnabled)
{
	bEasyAxeMode = bEnabled;
	NotifyChanged();
}

void UVRSettingsSubsystem::ResetAllTargets()
{
	UWorld* TargetWorld = GetWorld();
	if (!TargetWorld) return;

	for (TActorIterator<AActor> It(TargetWorld); It; ++It)
	{
		if (UThrowTargetComponent* Target = It->FindComponentByClass<UThrowTargetComponent>())
		{
			Target->ResetScore();
		}
	}
}

void UVRSettingsSubsystem::ApplyHeightToPawn(APawn* Pawn)
{
	if (!Pawn) return;

	if (LastOffsetPawn.Get() != Pawn)
	{
		LastOffsetPawn = Pawn;
		LastAppliedZOffset = 0.f;
	}

	const float TargetOffset = GetTotalCameraZOffset();
	const float DeltaZ = TargetOffset - LastAppliedZOffset;
	if (FMath::IsNearlyZero(DeltaZ)) return;

	// Se la Camera ha un genitore diverso dalla Root (es. VROrigin figlio), sposta quello;
	// altrimenti sposta l'intero Pawn del solo delta.
	UCameraComponent* Cam = Pawn->FindComponentByClass<UCameraComponent>();
	USceneComponent* CamParent = Cam ? Cam->GetAttachParent() : nullptr;
	if (CamParent && CamParent != Pawn->GetRootComponent())
	{
		FVector RelLoc = CamParent->GetRelativeLocation();
		RelLoc.Z += DeltaZ;
		CamParent->SetRelativeLocation(RelLoc);
	}
	else
	{
		Pawn->AddActorWorldOffset(FVector(0.f, 0.f, DeltaZ), false);
	}

	LastAppliedZOffset = TargetOffset;
}

void UVRSettingsSubsystem::ApplySettingsToWorld(UWorld* TargetWorld)
{
	if (!TargetWorld) return;

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(TargetWorld, 0))
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			ApplyHeightToPawn(Pawn);

			TArray<UVRHandComponent*> Hands;
			Pawn->GetComponents<UVRHandComponent>(Hands);
			for (UVRHandComponent* Hand : Hands)
			{
				if (!Hand) continue;
				Hand->ThrowVelocityScale = ThrowVelocityScale;
				Hand->bHapticsOnHover = bHapticsEnabled;
			}
		}
	}

	for (TActorIterator<AActor> It(TargetWorld); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor) continue;

		UStickOnImpactComponent* Stick = Actor->FindComponentByClass<UStickOnImpactComponent>();
		if (Stick)
		{
			Stick->MinStickSpeed = bEasyAxeMode ? 120.f : 250.f;
			Stick->MinBladeDot = bEasyAxeMode ? -1.0f : 0.15f;
		}

		if (UHandGrabComponent* Grab = Actor->FindComponentByClass<UHandGrabComponent>())
		{
			// Non forziamo il ritorno immediato sull'ascia da lancio per non staccarla subito dal bersaglio.
			if (!Stick)
			{
				Grab->bReturnHome = bAutoReturnObjects;
			}
		}
	}
}

void UVRSettingsSubsystem::SaveSettings()
{
	UVRSettingsSaveGame* Save = Cast<UVRSettingsSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UVRSettingsSaveGame::StaticClass()));
	if (Save)
	{
		Save->MasterVolume = MasterVolume;
		Save->bSeatedMode = bSeatedMode;
		Save->HeightOffset = HeightOffset;
		Save->bHapticsEnabled = bHapticsEnabled;
		Save->ThrowVelocityScale = ThrowVelocityScale;
		Save->bAutoReturnObjects = bAutoReturnObjects;
		Save->bEasyAxeMode = bEasyAxeMode;
		UGameplayStatics::SaveGameToSlot(Save, SettingsSlot, 0);
	}
}

void UVRSettingsSubsystem::LoadSettings()
{
	if (UGameplayStatics::DoesSaveGameExist(SettingsSlot, 0))
	{
		UVRSettingsSaveGame* Save = Cast<UVRSettingsSaveGame>(
			UGameplayStatics::LoadGameFromSlot(SettingsSlot, 0));
		if (Save)
		{
			MasterVolume = Save->MasterVolume;
			bSeatedMode = Save->bSeatedMode;
			HeightOffset = Save->HeightOffset;
			bHapticsEnabled = Save->bHapticsEnabled;
			ThrowVelocityScale = FMath::Clamp(Save->ThrowVelocityScale, 0.6f, 2.0f);
			bAutoReturnObjects = Save->bAutoReturnObjects;
			bEasyAxeMode = Save->bEasyAxeMode;
		}
	}
}

void UVRSettingsSubsystem::ApplyVolume() const
{
	if (!GEngine) return;
	FAudioDeviceHandle H = GEngine->GetMainAudioDevice();
	if (H.IsValid())
	{
		H->SetTransientPrimaryVolume(MasterVolume);
	}
}

void UVRSettingsSubsystem::NotifyChanged()
{
	if (UWorld* TargetWorld = GetWorld())
	{
		ApplySettingsToWorld(TargetWorld);
		TargetWorld->GetTimerManager().SetTimer(SaveDebounceTimer, this,
			&UVRSettingsSubsystem::SaveSettings, 1.0f, false);
	}
	else
	{
		SaveSettings();
	}
	OnSettingsChanged.Broadcast();
}
