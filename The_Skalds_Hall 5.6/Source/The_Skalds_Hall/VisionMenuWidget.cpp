#include "VisionMenuWidget.h"
#include "VRSettingsSubsystem.h"
#include "VisionMenuActor.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/TextBlock.h"
#include "Components/BorderSlot.h"
#include "Components/SizeBox.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace VisionStyle
{
	const FLinearColor PanelBg(0.01f, 0.01f, 0.015f, 0.42f);
	const FLinearColor PanelEdge(1.f, 1.f, 1.f, 0.24f);
	const FLinearColor CardBg(1.f, 1.f, 1.f, 0.06f);
	const FLinearColor CardEdge(1.f, 1.f, 1.f, 0.12f);
	const FLinearColor TextPrimary(1.f, 1.f, 1.f, 0.96f);
	const FLinearColor TextSecondary(1.f, 1.f, 1.f, 0.58f);
	const FLinearColor SliderTrack(1.f, 1.f, 1.f, 0.22f);
	const FLinearColor Accent(1.f, 1.f, 1.f, 1.f);
	const FLinearColor ActiveTabBg(0.85f, 0.68f, 0.30f, 0.38f);
	const FLinearColor ActiveTabEdge(0.95f, 0.80f, 0.45f, 0.65f);

	const FName MainMenuLevel(TEXT("/Game/Livelli/MenuPrincipale"));
}

TSharedRef<SWidget> UVisionMenuWidget::RebuildWidget()
{
	using namespace VisionStyle;

	UBorder* Root = MakeGlassPanel();
	WidgetTree->RootWidget = Root;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Root->SetContent(Column);
	if (UBorderSlot* BSlot = Cast<UBorderSlot>(Column->Slot))
	{
		BSlot->SetPadding(FMargin(32.f, 26.f));
	}

	UTextBlock* Title = MakeText(TEXT("The Skald's Hall"), 28.f, TextPrimary);
	{
		FSlateFontInfo F = Title->GetFont();
		F.TypefaceFontName = FName("Bold");
		Title->SetFont(F);
	}
	UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(Title);
	TitleSlot->SetPadding(FMargin(6.f, 0.f, 0.f, 2.f));

	UTextBlock* Subtitle = MakeText(TEXT("Impostazioni esperienza VR & Gameplay"), 14.f, TextSecondary);
	UVerticalBoxSlot* SubSlot = Column->AddChildToVerticalBox(Subtitle);
	SubSlot->SetPadding(FMargin(6.f, 0.f, 0.f, 16.f));

	// Tab bar
	ComfortTabButton = MakePillButton(TEXT("Comfort VR"));
	GameplayTabButton = MakePillButton(TEXT("Gameplay"));
	UVerticalBoxSlot* TabSlot = Column->AddChildToVerticalBox(MakeButtonRow(ComfortTabButton, GameplayTabButton));
	TabSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 16.f));

	// Switcher delle due pagine
	ContentSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	UVerticalBoxSlot* SwitchSlot = Column->AddChildToVerticalBox(ContentSwitcher);
	SwitchSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// ---------- Pagina 0: Comfort VR ----------
	UVerticalBox* ComfortPage = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());

	VolumeSlider = MakeVisionSlider(0.f, 1.f);
	VolumeValueText = MakeText(TEXT("100%"), 15.f, TextSecondary);
	ComfortPage->AddChildToVerticalBox(MakeCard(TEXT("Volume"), VolumeSlider, VolumeValueText));

	HeightSlider = MakeVisionSlider(-30.f, 30.f);
	HeightValueText = MakeText(TEXT("0 cm"), 15.f, TextSecondary);
	ComfortPage->AddChildToVerticalBox(MakeCard(TEXT("Altezza"), HeightSlider, HeightValueText));

	SeatedCheck = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
	SeatedCheck->SetRenderScale(FVector2D(1.4f, 1.4f));
	ComfortPage->AddChildToVerticalBox(MakeCard(TEXT("Modalita' seduti"), SeatedCheck, nullptr));

	HapticsCheck = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
	HapticsCheck->SetRenderScale(FVector2D(1.4f, 1.4f));
	ComfortPage->AddChildToVerticalBox(MakeCard(TEXT("Vibrazione controller"), HapticsCheck, nullptr));

	ContentSwitcher->AddChild(ComfortPage);

	// ---------- Pagina 1: Gameplay ----------
	UVerticalBox* GameplayPage = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());

	ThrowScaleSlider = MakeVisionSlider(0.6f, 2.0f);
	ThrowScaleValueText = MakeText(TEXT("1.2x"), 15.f, TextSecondary);
	GameplayPage->AddChildToVerticalBox(MakeCard(TEXT("Forza lancio"), ThrowScaleSlider, ThrowScaleValueText));

	ReturnHomeCheck = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
	ReturnHomeCheck->SetRenderScale(FVector2D(1.4f, 1.4f));
	GameplayPage->AddChildToVerticalBox(MakeCard(TEXT("Ritorno automatico oggetti"), ReturnHomeCheck, nullptr));

	EasyAxeCheck = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
	EasyAxeCheck->SetRenderScale(FVector2D(1.4f, 1.4f));
	GameplayPage->AddChildToVerticalBox(MakeCard(TEXT("Ascia facilitata"), EasyAxeCheck, nullptr));

	ResetTargetButton = MakePillButton(TEXT("Azzera punteggio bersaglio"));
	UVerticalBoxSlot* ResetSlot = GameplayPage->AddChildToVerticalBox(ResetTargetButton);
	ResetSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));

	ContentSwitcher->AddChild(GameplayPage);

	// ---------- Azioni fisse in basso ----------
	RecenterButton = MakePillButton(TEXT("Ricentra vista"));
	ResumeButton = MakePillButton(TEXT("Riprendi"));
	MainMenuButton = MakePillButton(TEXT("Menu principale"));
	QuitButton = MakePillButton(TEXT("Esci dal gioco"));

	UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(MakeButtonRow(RecenterButton, ResumeButton));
	RowSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	RowSlot = Column->AddChildToVerticalBox(MakeButtonRow(MainMenuButton, QuitButton));
	RowSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));

	return Super::RebuildWidget();
}

void UVisionMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ComfortTabButton)  ComfortTabButton->OnClicked.AddUniqueDynamic(this, &UVisionMenuWidget::HandleComfortTabClicked);
	if (GameplayTabButton) GameplayTabButton->OnClicked.AddUniqueDynamic(this, &UVisionMenuWidget::HandleGameplayTabClicked);

	if (VolumeSlider)      VolumeSlider->OnValueChanged.AddUniqueDynamic(this, &UVisionMenuWidget::HandleVolumeChanged);
	if (HeightSlider)      HeightSlider->OnValueChanged.AddUniqueDynamic(this, &UVisionMenuWidget::HandleHeightChanged);
	if (SeatedCheck)       SeatedCheck->OnCheckStateChanged.AddUniqueDynamic(this, &UVisionMenuWidget::HandleSeatedChanged);
	if (HapticsCheck)      HapticsCheck->OnCheckStateChanged.AddUniqueDynamic(this, &UVisionMenuWidget::HandleHapticsChanged);

	if (ThrowScaleSlider)  ThrowScaleSlider->OnValueChanged.AddUniqueDynamic(this, &UVisionMenuWidget::HandleThrowScaleChanged);
	if (ReturnHomeCheck)   ReturnHomeCheck->OnCheckStateChanged.AddUniqueDynamic(this, &UVisionMenuWidget::HandleReturnHomeChanged);
	if (EasyAxeCheck)      EasyAxeCheck->OnCheckStateChanged.AddUniqueDynamic(this, &UVisionMenuWidget::HandleEasyAxeChanged);
	if (ResetTargetButton) ResetTargetButton->OnClicked.AddUniqueDynamic(this, &UVisionMenuWidget::HandleResetTargetClicked);

	if (RecenterButton)    RecenterButton->OnClicked.AddUniqueDynamic(this, &UVisionMenuWidget::HandleRecenterClicked);
	if (ResumeButton)      ResumeButton->OnClicked.AddUniqueDynamic(this, &UVisionMenuWidget::HandleResumeClicked);
	if (MainMenuButton)    MainMenuButton->OnClicked.AddUniqueDynamic(this, &UVisionMenuWidget::HandleMainMenuClicked);
	if (QuitButton)        QuitButton->OnClicked.AddUniqueDynamic(this, &UVisionMenuWidget::HandleQuitClicked);

	if (UVRSettingsSubsystem* S = GetSettings())
	{
		if (VolumeSlider)     VolumeSlider->SetValue(S->GetMasterVolume());
		if (HeightSlider)     HeightSlider->SetValue(S->GetHeightOffset());
		if (SeatedCheck)      SeatedCheck->SetIsChecked(S->IsSeatedMode());
		if (HapticsCheck)     HapticsCheck->SetIsChecked(S->IsHapticsEnabled());

		if (ThrowScaleSlider) ThrowScaleSlider->SetValue(S->GetThrowVelocityScale());
		if (ReturnHomeCheck)  ReturnHomeCheck->SetIsChecked(S->IsAutoReturnObjects());
		if (EasyAxeCheck)     EasyAxeCheck->SetIsChecked(S->IsEasyAxeMode());

		if (VolumeValueText)
		{
			VolumeValueText->SetText(FText::FromString(
				FString::Printf(TEXT("%d%%"), FMath::RoundToInt(S->GetMasterVolume() * 100.f))));
		}
		if (HeightValueText)
		{
			HeightValueText->SetText(FText::FromString(
				FString::Printf(TEXT("%d cm"), FMath::RoundToInt(S->GetHeightOffset()))));
		}
		if (ThrowScaleValueText)
		{
			ThrowScaleValueText->SetText(FText::FromString(
				FString::Printf(TEXT("%.1fx"), S->GetThrowVelocityScale())));
		}
	}

	SetActiveTab(0);
}

void UVisionMenuWidget::SetActiveTab(int32 TabIndex)
{
	if (ContentSwitcher)
	{
		ContentSwitcher->SetActiveWidgetIndex(TabIndex);
	}
	ApplyPillStyle(ComfortTabButton, TabIndex == 0);
	ApplyPillStyle(GameplayTabButton, TabIndex == 1);
}

void UVisionMenuWidget::HandleComfortTabClicked() { SetActiveTab(0); }
void UVisionMenuWidget::HandleGameplayTabClicked() { SetActiveTab(1); }

void UVisionMenuWidget::HandleVolumeChanged(float Value)
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->SetMasterVolume(Value);
	if (VolumeValueText)
	{
		VolumeValueText->SetText(FText::FromString(
			FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.f))));
	}
}

void UVisionMenuWidget::HandleHeightChanged(float Value)
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->SetHeightOffset(Value);
	if (HeightValueText)
	{
		HeightValueText->SetText(FText::FromString(
			FString::Printf(TEXT("%d cm"), FMath::RoundToInt(Value))));
	}
}

void UVisionMenuWidget::HandleSeatedChanged(bool bChecked)
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->SetSeatedMode(bChecked);
}

void UVisionMenuWidget::HandleHapticsChanged(bool bChecked)
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->SetHapticsEnabled(bChecked);
}

void UVisionMenuWidget::HandleThrowScaleChanged(float Value)
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->SetThrowVelocityScale(Value);
	if (ThrowScaleValueText)
	{
		ThrowScaleValueText->SetText(FText::FromString(FString::Printf(TEXT("%.1fx"), Value)));
	}
}

void UVisionMenuWidget::HandleReturnHomeChanged(bool bChecked)
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->SetAutoReturnObjects(bChecked);
}

void UVisionMenuWidget::HandleEasyAxeChanged(bool bChecked)
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->SetEasyAxeMode(bChecked);
}

void UVisionMenuWidget::HandleResetTargetClicked()
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->ResetAllTargets();
}

void UVisionMenuWidget::HandleRecenterClicked()
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->RecenterView();
}

void UVisionMenuWidget::HandleResumeClicked()
{
	if (AVisionMenuActor* Menu = Cast<AVisionMenuActor>(
		UGameplayStatics::GetActorOfClass(this, AVisionMenuActor::StaticClass())))
	{
		Menu->CloseMenu();
	}
}

void UVisionMenuWidget::HandleMainMenuClicked()
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->SaveSettings();
	UGameplayStatics::OpenLevel(this, VisionStyle::MainMenuLevel);
}

void UVisionMenuWidget::HandleQuitClicked()
{
	if (UVRSettingsSubsystem* S = GetSettings()) S->SaveSettings();
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

UVRSettingsSubsystem* UVisionMenuWidget::GetSettings() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UVRSettingsSubsystem>();
	}
	return nullptr;
}

UBorder* UVisionMenuWidget::MakeGlassPanel()
{
	using namespace VisionStyle;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	FSlateBrush Glass;
	Glass.DrawAs = ESlateBrushDrawType::RoundedBox;
	Glass.TintColor = PanelBg;
	Glass.OutlineSettings.CornerRadii = FVector4(34.f, 34.f, 34.f, 34.f);
	Glass.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Glass.OutlineSettings.Width = 1.5f;
	Glass.OutlineSettings.Color = PanelEdge;
	Panel->SetBrush(Glass);
	return Panel;
}

UWidget* UVisionMenuWidget::MakeCard(const FString& Label, UWidget* Control, UTextBlock* ValueText)
{
	using namespace VisionStyle;

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	FSlateBrush CardBrush;
	CardBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	CardBrush.TintColor = CardBg;
	CardBrush.OutlineSettings.CornerRadii = FVector4(20.f, 20.f, 20.f, 20.f);
	CardBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	CardBrush.OutlineSettings.Width = 1.f;
	CardBrush.OutlineSettings.Color = CardEdge;
	Card->SetBrush(CardBrush);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Card->SetContent(Row);
	if (UBorderSlot* CSlotPad = Cast<UBorderSlot>(Row->Slot))
	{
		CSlotPad->SetPadding(FMargin(20.f, 14.f));
	}

	UTextBlock* LabelText = MakeText(Label, 17.f, TextPrimary);
	UHorizontalBoxSlot* LSlot = Row->AddChildToHorizontalBox(LabelText);
	LSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	LSlot->SetVerticalAlignment(VAlign_Center);

	if (ValueText)
	{
		UHorizontalBoxSlot* VSlot = Row->AddChildToHorizontalBox(ValueText);
		VSlot->SetVerticalAlignment(VAlign_Center);
		VSlot->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
	}

	USizeBox* ControlBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ControlBox->SetWidthOverride(220.f);
	ControlBox->AddChild(Control);
	UHorizontalBoxSlot* CSlot = Row->AddChildToHorizontalBox(ControlBox);
	CSlot->SetVerticalAlignment(VAlign_Center);

	UVerticalBox* Wrapper = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UVerticalBoxSlot* WSlot = Wrapper->AddChildToVerticalBox(Card);
	WSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
	return Wrapper;
}

USlider* UVisionMenuWidget::MakeVisionSlider(float MinVal, float MaxVal)
{
	using namespace VisionStyle;

	USlider* SliderWidget = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	SliderWidget->SetMinValue(MinVal);
	SliderWidget->SetMaxValue(MaxVal);
	SliderWidget->SetSliderBarColor(SliderTrack);
	SliderWidget->SetSliderHandleColor(Accent);

	FSliderStyle Style = SliderWidget->GetWidgetStyle();
	Style.SetBarThickness(6.f);

	FSlateBrush Thumb;
	Thumb.DrawAs = ESlateBrushDrawType::RoundedBox;
	Thumb.TintColor = Accent;
	Thumb.OutlineSettings.CornerRadii = FVector4(11.f, 11.f, 11.f, 11.f);
	Thumb.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Thumb.ImageSize = FVector2D(22.f, 22.f);
	Style.SetNormalThumbImage(Thumb);
	Style.SetHoveredThumbImage(Thumb);

	SliderWidget->SetWidgetStyle(Style);
	return SliderWidget;
}

UTextBlock* UVisionMenuWidget::MakeText(const FString& Text, float Size, FLinearColor Color)
{
	UTextBlock* TB = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	TB->SetText(FText::FromString(Text));
	FSlateFontInfo Font = TB->GetFont();
	Font.Size = Size;
	TB->SetFont(Font);
	TB->SetColorAndOpacity(FSlateColor(Color));
	return TB;
}

void UVisionMenuWidget::ApplyPillStyle(UButton* Button, bool bSelected) const
{
	using namespace VisionStyle;
	if (!Button) return;

	FButtonStyle Pill = Button->GetStyle();

	FSlateBrush PillNormal;
	PillNormal.DrawAs = ESlateBrushDrawType::RoundedBox;
	PillNormal.TintColor = bSelected ? ActiveTabBg : FLinearColor(1.f, 1.f, 1.f, 0.14f);
	PillNormal.OutlineSettings.CornerRadii = FVector4(24.f, 24.f, 24.f, 24.f);
	PillNormal.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	PillNormal.OutlineSettings.Width = bSelected ? 1.5f : 1.f;
	PillNormal.OutlineSettings.Color = bSelected ? ActiveTabEdge : FLinearColor(1.f, 1.f, 1.f, 0.20f);
	Pill.SetNormal(PillNormal);

	FSlateBrush PillHover = PillNormal;
	PillHover.TintColor = bSelected ? FLinearColor(0.90f, 0.72f, 0.34f, 0.48f) : FLinearColor(1.f, 1.f, 1.f, 0.28f);
	Pill.SetHovered(PillHover);

	FSlateBrush PillPressed = PillNormal;
	PillPressed.TintColor = FLinearColor(1.f, 1.f, 1.f, 0.38f);
	Pill.SetPressed(PillPressed);

	Button->SetStyle(Pill);
}

UButton* UVisionMenuWidget::MakePillButton(const FString& Label)
{
	using namespace VisionStyle;

	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	ApplyPillStyle(Button, false);

	UTextBlock* LabelText = MakeText(Label, 16.f, TextPrimary);
	{
		FSlateFontInfo F = LabelText->GetFont();
		F.TypefaceFontName = FName("Bold");
		LabelText->SetFont(F);
	}
	Button->AddChild(LabelText);
	if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(LabelText->Slot))
	{
		LabelSlot->SetPadding(FMargin(18.f, 12.f));
		LabelSlot->SetHorizontalAlignment(HAlign_Center);
	}
	return Button;
}

UWidget* UVisionMenuWidget::MakeButtonRow(UButton* Left, UButton* Right)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	UHorizontalBoxSlot* LeftSlot = Row->AddChildToHorizontalBox(Left);
	LeftSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	LeftSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));

	UHorizontalBoxSlot* RightSlot = Row->AddChildToHorizontalBox(Right);
	RightSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	RightSlot->SetPadding(FMargin(6.f, 0.f, 0.f, 0.f));
	return Row;
}
