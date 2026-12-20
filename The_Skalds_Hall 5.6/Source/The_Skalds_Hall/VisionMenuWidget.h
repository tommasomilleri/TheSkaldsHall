#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VisionMenuWidget.generated.h"

class UVerticalBox;
class UWidgetSwitcher;
class USlider;
class UCheckBox;
class UButton;
class UTextBlock;
class UBorder;
class UVRSettingsSubsystem;

UCLASS()
class THE_SKALDS_HALL_API UVisionMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	// Tab navigation
	UPROPERTY() TObjectPtr<UWidgetSwitcher> ContentSwitcher = nullptr;
	UPROPERTY() TObjectPtr<UButton> ComfortTabButton = nullptr;
	UPROPERTY() TObjectPtr<UButton> GameplayTabButton = nullptr;

	// Tab 0: Comfort VR
	UPROPERTY() TObjectPtr<USlider> VolumeSlider = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> VolumeValueText = nullptr;
	UPROPERTY() TObjectPtr<USlider> HeightSlider = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> HeightValueText = nullptr;
	UPROPERTY() TObjectPtr<UCheckBox> SeatedCheck = nullptr;
	UPROPERTY() TObjectPtr<UCheckBox> HapticsCheck = nullptr;

	// Tab 1: Gameplay
	UPROPERTY() TObjectPtr<USlider> ThrowScaleSlider = nullptr;
	UPROPERTY() TObjectPtr<UTextBlock> ThrowScaleValueText = nullptr;
	UPROPERTY() TObjectPtr<UCheckBox> ReturnHomeCheck = nullptr;
	UPROPERTY() TObjectPtr<UCheckBox> EasyAxeCheck = nullptr;
	UPROPERTY() TObjectPtr<UButton> ResetTargetButton = nullptr;

	// Azioni fisse in basso
	UPROPERTY() TObjectPtr<UButton> RecenterButton = nullptr;
	UPROPERTY() TObjectPtr<UButton> ResumeButton = nullptr;
	UPROPERTY() TObjectPtr<UButton> MainMenuButton = nullptr;
	UPROPERTY() TObjectPtr<UButton> QuitButton = nullptr;

	UFUNCTION() void HandleComfortTabClicked();
	UFUNCTION() void HandleGameplayTabClicked();
	UFUNCTION() void HandleVolumeChanged(float Value);
	UFUNCTION() void HandleHeightChanged(float Value);
	UFUNCTION() void HandleSeatedChanged(bool bChecked);
	UFUNCTION() void HandleHapticsChanged(bool bChecked);
	UFUNCTION() void HandleThrowScaleChanged(float Value);
	UFUNCTION() void HandleReturnHomeChanged(bool bChecked);
	UFUNCTION() void HandleEasyAxeChanged(bool bChecked);
	UFUNCTION() void HandleResetTargetClicked();
	UFUNCTION() void HandleRecenterClicked();
	UFUNCTION() void HandleResumeClicked();
	UFUNCTION() void HandleMainMenuClicked();
	UFUNCTION() void HandleQuitClicked();

	UVRSettingsSubsystem* GetSettings() const;
	void SetActiveTab(int32 TabIndex);
	void ApplyPillStyle(UButton* Button, bool bSelected) const;

	UBorder* MakeGlassPanel();
	UWidget* MakeCard(const FString& Label, UWidget* Control, UTextBlock* ValueText);
	USlider* MakeVisionSlider(float MinVal, float MaxVal);
	UTextBlock* MakeText(const FString& Text, float Size, FLinearColor Color);
	UButton* MakePillButton(const FString& Label);
	UWidget* MakeButtonRow(UButton* Left, UButton* Right);
};
