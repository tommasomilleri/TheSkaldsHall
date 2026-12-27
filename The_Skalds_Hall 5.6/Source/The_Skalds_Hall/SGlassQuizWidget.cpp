#include "SGlassQuizWidget.h"
#include "Fonts/CompositeFont.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace GlassQuizColors
{
	const FLinearColor DormantBg(0.015f, 0.018f, 0.026f, 0.80f);
	const FLinearColor DormantBorder(0.70f, 0.70f, 0.74f, 0.22f);
	const FLinearColor GoldAccent(0.95f, 0.78f, 0.42f, 1.00f);
	const FLinearColor GoldBorder(0.95f, 0.78f, 0.42f, 0.95f);

	const FLinearColor BtnNormalBg(0.06f, 0.075f, 0.10f, 0.62f);
	const FLinearColor BtnNormalBrd(1.00f, 1.00f, 1.00f, 0.22f);
	const FLinearColor BtnHoverBg(0.50f, 0.38f, 0.18f, 0.45f);
	const FLinearColor BtnHoverBrd(0.95f, 0.78f, 0.42f, 0.95f);
	const FLinearColor BtnPressedBg(0.32f, 0.24f, 0.10f, 0.68f);

	const FLinearColor CorrectBg(0.10f, 0.38f, 0.24f, 0.72f);
	const FLinearColor CorrectBrd(0.42f, 0.92f, 0.64f, 0.95f);
	const FLinearColor WrongBg(0.45f, 0.12f, 0.14f, 0.72f);
	const FLinearColor WrongBrd(0.95f, 0.40f, 0.40f, 0.95f);
}

FSlateFontInfo SGlassQuizWidget::MakeFont(UFont* CustomFont, const FName FallbackStyle, float Size) const
{
	const int32 RoundedSize = FMath::RoundToInt(FMath::Max(Size, 8.f));
	if (CustomFont)
	{
		FName TypefaceName = NAME_None;
		if (const FCompositeFont* Composite = CustomFont->GetCompositeFont())
		{
			if (Composite->DefaultTypeface.Fonts.Num() > 0)
			{
				TypefaceName = Composite->DefaultTypeface.Fonts[0].Name;
			}
		}
		return FSlateFontInfo(CustomFont, static_cast<float>(RoundedSize), TypefaceName);
	}
	return FCoreStyle::GetDefaultFontStyle(FallbackStyle, RoundedSize);
}

FButtonStyle SGlassQuizWidget::MakeButtonStyle(
	const FLinearColor& NormalBg, const FLinearColor& NormalBorder,
	const FLinearColor& HoverBg, const FLinearColor& HoverBorder,
	const FLinearColor& PressedBg) const
{
	auto MakeRounded = [](const FLinearColor& Fill, const FLinearColor& Border, float BorderWidth)
		{
			FSlateRoundedBoxBrush Brush(Fill, 14.f, Border, BorderWidth);
			Brush.OutlineSettings.bUseBrushTransparency = false;
			return Brush;
		};

	FButtonStyle Style;
	Style.SetNormal(MakeRounded(NormalBg, NormalBorder, 1.8f));
	Style.SetHovered(MakeRounded(HoverBg, HoverBorder, 2.4f));
	Style.SetPressed(MakeRounded(PressedBg, HoverBorder, 2.4f));
	Style.SetDisabled(MakeRounded(
		NormalBg * FLinearColor(1.f, 1.f, 1.f, 0.55f),
		NormalBorder * FLinearColor(1.f, 1.f, 1.f, 0.45f),
		1.4f));
	Style.SetNormalPadding(FMargin(22.f, 14.f));
	Style.SetPressedPadding(FMargin(22.f, 16.f, 22.f, 12.f));
	return Style;
}

void SGlassQuizWidget::Construct(const FArguments& InArgs)
{
	const float Width = FMath::Max(InArgs._Width, 400.f);
	const float TitleSize = FMath::Max(InArgs._TitleSize, 12.f);
	const float BodySize = FMath::Max(InArgs._BodySize, 10.f);
	ActiveBgOpacity = FMath::Clamp(InArgs._BackgroundOpacity, 0.f, 1.f);

	OnAnswerClickedDelegate = InArgs._OnAnswerClicked;
	OnRetryClickedDelegate = InArgs._OnRetryClicked;

	const float PadX = 40.f;
	const float PadY = 32.f;
	const float TextWidth = Width - PadX * 2.f;

	const FSlateFontInfo TitleFontInfo = MakeFont(InArgs._TitleFont, "Bold", TitleSize);
	const FSlateFontInfo BodyFontInfo = MakeFont(InArgs._BodyFont, "Regular", BodySize);
	const FSlateFontInfo SmallFontInfo = MakeFont(InArgs._BodyFont, "Regular", BodySize * 0.85f);
	const FSlateFontInfo ScoreFontInfo = MakeFont(InArgs._TitleFont, "Bold", TitleSize * 2.1f);

	// Parte nello stato "spento" (vetro scuro e bordo neutro tenue)
	GlassBrush = MakeShared<FSlateRoundedBoxBrush>(
		GlassQuizColors::DormantBg, 28.f, GlassQuizColors::DormantBorder, 1.5f);
	GlassBrush->OutlineSettings.bUseBrushTransparency = false;

	AccentBrush = MakeShared<FSlateRoundedBoxBrush>(GlassQuizColors::GoldAccent, 3.f);
	DividerBrush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(1.f, 1.f, 1.f, 0.18f), 1.f);

	FeedbackBrush = MakeShared<FSlateRoundedBoxBrush>(
		FLinearColor(1.f, 1.f, 1.f, 0.06f), 14.f, FLinearColor(1.f, 1.f, 1.f, 0.22f), 1.6f);
	FeedbackBrush->OutlineSettings.bUseBrushTransparency = false;

	DefaultButtonStyle = MakeButtonStyle(
		GlassQuizColors::BtnNormalBg, GlassQuizColors::BtnNormalBrd,
		GlassQuizColors::BtnHoverBg, GlassQuizColors::BtnHoverBrd,
		GlassQuizColors::BtnPressedBg);

	CorrectButtonStyle = MakeButtonStyle(
		GlassQuizColors::CorrectBg, GlassQuizColors::CorrectBrd,
		GlassQuizColors::CorrectBg, GlassQuizColors::CorrectBrd,
		GlassQuizColors::CorrectBg);

	WrongButtonStyle = MakeButtonStyle(
		GlassQuizColors::WrongBg, GlassQuizColors::WrongBrd,
		GlassQuizColors::WrongBg, GlassQuizColors::WrongBrd,
		GlassQuizColors::WrongBg);

	// --- Costruzione dei 4 pulsanti risposta ---
	TSharedRef<SVerticalBox> AnswersBox = SNew(SVerticalBox);
	AnswerButtons.Empty(MaxAnswers);
	AnswerLabels.Empty(MaxAnswers);

	for (int32 i = 0; i < MaxAnswers; ++i)
	{
		TSharedPtr<STextBlock> Label;
		TSharedPtr<SButton> Btn;

		AnswersBox->AddSlot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 12.f)
			[
				SAssignNew(Btn, SButton)
					.ButtonStyle(&DefaultButtonStyle)
					.OnClicked_Lambda([this, i]()
						{
							OnAnswerClickedDelegate.ExecuteIfBound(i);
							return FReply::Handled();
						})
					[
						SAssignNew(Label, STextBlock)
							.Font(BodyFontInfo)
							.ColorAndOpacity(FLinearColor(0.96f, 0.96f, 0.96f, 1.f))
							.WrapTextAt(TextWidth - 56.f)
							.ShadowOffset(FVector2D(0.f, 1.5f))
							.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f))
					]
			];

		AnswerButtons.Add(Btn);
		AnswerLabels.Add(Label);
	}

	// --- Pagina 0: Spenta sul leggio ---
	TSharedRef<SWidget> DormantPage = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 40.f, 0.f, 12.f)
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock)
				.Text(NSLOCTEXT("GlassQuiz", "DormantTitle", "PROVA DELLO SKALD"))
				.Font(TitleFontInfo)
				.ColorAndOpacity(FLinearColor(0.84f, 0.80f, 0.72f, 0.72f))
				.ShadowOffset(FVector2D(0.f, 1.5f))
				.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.5f))
		]
	+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(60.f, 4.f, 60.f, 16.f)
		[
			SNew(SBox).HeightOverride(2.f)[SNew(SImage).Image(DividerBrush.Get())]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(20.f, 0.f, 20.f, 40.f)
		.HAlign(HAlign_Center)
		[
			SAssignNew(DormantSubText, STextBlock)
				.Text(NSLOCTEXT("GlassQuiz", "DormantSub", "Esplora la sala per risvegliare la prova"))
				.Font(SmallFontInfo)
				.ColorAndOpacity(FLinearColor(0.78f, 0.78f, 0.80f, 0.58f))
				.WrapTextAt(TextWidth - 40.f)
				.Justification(ETextJustify::Center)
		];

	// --- Pagina 1: Domanda attiva ---
	TSharedRef<SWidget> QuestionPage = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Fill)
				.Padding(0.f, 4.f, 16.f, 4.f)
				[
					SNew(SBox).WidthOverride(6.f)[SNew(SImage).Image(AccentBrush.Get())]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
						.Text(NSLOCTEXT("GlassQuiz", "HeaderTitle", "PROVA DELLO SKALD"))
						.Font(TitleFontInfo)
						.ColorAndOpacity(FLinearColor::White)
						.ShadowOffset(FVector2D(0.f, 2.f))
						.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f))
				]
			+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SAssignNew(CounterText, STextBlock)
						.Font(SmallFontInfo)
						.ColorAndOpacity(GlassQuizColors::GoldAccent)
				]
		]
	+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 16.f, 0.f, 20.f)
		[
			SNew(SBox).HeightOverride(2.f)[SNew(SImage).Image(DividerBrush.Get())]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, 22.f)
		[
			SAssignNew(QuestionText, STextBlock)
				.Font(BodyFontInfo)
				.ColorAndOpacity(FLinearColor(0.97f, 0.97f, 0.97f, 1.f))
				.WrapTextAt(TextWidth)
				.LineHeightPercentage(1.22f)
				.ShadowOffset(FVector2D(0.f, 1.5f))
				.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.55f))
		]
	+ SVerticalBox::Slot()
		.AutoHeight()
		[
			AnswersBox
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 8.f, 0.f, 0.f)
		[
			SAssignNew(FeedbackBorder, SBorder)
				.BorderImage(FeedbackBrush.Get())
				.Padding(FMargin(18.f, 12.f))
				.Visibility(EVisibility::Collapsed)
				[
					SAssignNew(FeedbackText, STextBlock)
						.Font(SmallFontInfo)
						.ColorAndOpacity(FLinearColor(0.95f, 0.95f, 0.95f, 1.f))
						.WrapTextAt(TextWidth - 36.f)
						.LineHeightPercentage(1.2f)
				]
		];

	// --- Pagina 2: Risultato finale ---
	TSharedRef<SWidget> ResultPage = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		.Padding(0.f, 12.f, 0.f, 12.f)
		[
			SNew(STextBlock)
				.Text(NSLOCTEXT("GlassQuiz", "ResultTitle", "ESITO DELLA PROVA"))
				.Font(TitleFontInfo)
				.ColorAndOpacity(GlassQuizColors::GoldAccent)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 4.f, 0.f, 20.f)
		[
			SNew(SBox).HeightOverride(2.f)[SNew(SImage).Image(DividerBrush.Get())]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		.Padding(0.f, 0.f, 0.f, 8.f)
		[
			SAssignNew(FinalScoreText, STextBlock)
				.Font(ScoreFontInfo)
				.ColorAndOpacity(FLinearColor::White)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		.Padding(0.f, 0.f, 0.f, 14.f)
		[
			SAssignNew(FinalRankText, STextBlock)
				.Font(TitleFontInfo)
				.ColorAndOpacity(GlassQuizColors::GoldAccent)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		.Padding(16.f, 0.f, 16.f, 28.f)
		[
			SAssignNew(FinalSummaryText, STextBlock)
				.Font(BodyFontInfo)
				.ColorAndOpacity(FLinearColor(0.90f, 0.90f, 0.90f, 1.f))
				.WrapTextAt(TextWidth - 32.f)
				.Justification(ETextJustify::Center)
		]
	+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		[
			SNew(SButton)
				.ButtonStyle(&DefaultButtonStyle)
				.OnClicked_Lambda([this]()
					{
						OnRetryClickedDelegate.ExecuteIfBound();
						return FReply::Handled();
					})
				[
					SNew(STextBlock)
						.Text(NSLOCTEXT("GlassQuiz", "RetryBtn", "RIPROVA LA PROVA"))
						.Font(BodyFontInfo)
						.ColorAndOpacity(FLinearColor::White)
				]
		];

	ChildSlot
		[
			SNew(SBox)
				.WidthOverride(Width)
				[
					SAssignNew(OuterBorder, SBorder)
						.BorderImage(GlassBrush.Get())
						.Padding(FMargin(PadX, PadY, PadX, PadY + 4.f))
						[
							SAssignNew(PageSwitcher, SWidgetSwitcher)
								.WidgetIndex(0)
								+ SWidgetSwitcher::Slot()[DormantPage]
								+ SWidgetSwitcher::Slot()[QuestionPage]
								+ SWidgetSwitcher::Slot()[ResultPage]
						]
				]
		];
}

void SGlassQuizWidget::SetActivationGlow(float Alpha)
{
	const float T = FMath::Clamp(Alpha, 0.f, 1.f);
	if (!GlassBrush.IsValid()) return;

	const FLinearColor ActiveBg(0.02f, 0.025f, 0.035f, ActiveBgOpacity);
	GlassBrush->TintColor = FSlateColor(FMath::Lerp(GlassQuizColors::DormantBg, ActiveBg, T));
	GlassBrush->OutlineSettings.Color = FSlateColor(FMath::Lerp(GlassQuizColors::DormantBorder, GlassQuizColors::GoldBorder, T));
	GlassBrush->OutlineSettings.Width = FMath::Lerp(1.5f, 3.6f, T);

	if (OuterBorder.IsValid())
	{
		OuterBorder->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SGlassQuizWidget::ShowDormantPage(const FText& DormantHint)
{
	ActivePageIndex = 0;
	if (PageSwitcher.IsValid())
	{
		PageSwitcher->SetActiveWidgetIndex(ActivePageIndex);
	}
	if (DormantSubText.IsValid() && !DormantHint.IsEmpty())
	{
		DormantSubText->SetText(DormantHint);
	}
}

void SGlassQuizWidget::ShowQuestionPage(const FLecternQuizQuestion& Question, int32 Index, int32 Total)
{
	ActivePageIndex = 1;
	if (PageSwitcher.IsValid())
	{
		PageSwitcher->SetActiveWidgetIndex(ActivePageIndex);
	}

	if (CounterText.IsValid())
	{
		CounterText->SetText(FText::Format(
			NSLOCTEXT("GlassQuiz", "Counter", "{0} / {1}"),
			FText::AsNumber(Index + 1),
			FText::AsNumber(Total)));
	}

	if (QuestionText.IsValid())
	{
		QuestionText->SetText(Question.QuestionText);
	}

	if (FeedbackBorder.IsValid())
	{
		FeedbackBorder->SetVisibility(EVisibility::Collapsed);
	}

	for (int32 i = 0; i < MaxAnswers; ++i)
	{
		const bool bHas = Question.Answers.IsValidIndex(i);
		if (AnswerButtons.IsValidIndex(i) && AnswerButtons[i].IsValid())
		{
			AnswerButtons[i]->SetVisibility(bHas ? EVisibility::Visible : EVisibility::Collapsed);
			AnswerButtons[i]->SetButtonStyle(&DefaultButtonStyle);
			AnswerButtons[i]->SetEnabled(bHas);
		}
		if (AnswerLabels.IsValidIndex(i) && AnswerLabels[i].IsValid() && bHas)
		{
			const FString Prefix = FString::Printf(TEXT("%c.  "), TEXT('A') + i);
			AnswerLabels[i]->SetText(FText::FromString(Prefix + Question.Answers[i].ToString()));
		}
	}
}

void SGlassQuizWidget::ShowAnswerFeedback(int32 ChosenIndex, int32 CorrectIndex, const FText& Explanation)
{
	const bool bIsCorrect = (ChosenIndex == CorrectIndex);

	if (AnswerButtons.IsValidIndex(ChosenIndex) && AnswerButtons[ChosenIndex].IsValid()
		&& AnswerButtons[ChosenIndex]->GetVisibility() == EVisibility::Visible)
	{
		AnswerButtons[ChosenIndex]->SetButtonStyle(bIsCorrect ? &CorrectButtonStyle : &WrongButtonStyle);
	}
	if (!bIsCorrect && AnswerButtons.IsValidIndex(CorrectIndex) && AnswerButtons[CorrectIndex].IsValid()
		&& AnswerButtons[CorrectIndex]->GetVisibility() == EVisibility::Visible)
	{
		AnswerButtons[CorrectIndex]->SetButtonStyle(&CorrectButtonStyle);
	}

	if (FeedbackBorder.IsValid() && FeedbackText.IsValid() && FeedbackBrush.IsValid())
	{
		FeedbackBrush->TintColor = FSlateColor(bIsCorrect
			? FLinearColor(0.08f, 0.28f, 0.18f, 0.42f)
			: FLinearColor(0.32f, 0.09f, 0.10f, 0.42f));
		FeedbackBrush->OutlineSettings.Color = FSlateColor(
			bIsCorrect ? GlassQuizColors::CorrectBrd : GlassQuizColors::WrongBrd);

		const FString Label = bIsCorrect ? TEXT("Corretto") : TEXT("Non esattamente");
		const FString FullMsg = Explanation.IsEmpty()
			? Label
			: FString::Printf(TEXT("%s — %s"), *Label, *Explanation.ToString());

		FeedbackText->SetText(FText::FromString(FullMsg));
		FeedbackBorder->SetVisibility(EVisibility::Visible);
		FeedbackBorder->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SGlassQuizWidget::ShowResultPage(int32 Score, int32 Total)
{
	ActivePageIndex = 2;
	if (PageSwitcher.IsValid())
	{
		PageSwitcher->SetActiveWidgetIndex(ActivePageIndex);
	}

	if (FinalScoreText.IsValid())
	{
		FinalScoreText->SetText(FText::Format(
			NSLOCTEXT("GlassQuiz", "ScoreFmt", "{0} / {1}"),
			FText::AsNumber(Score),
			FText::AsNumber(Total)));
	}

	const float Ratio = Total > 0 ? static_cast<float>(Score) / static_cast<float>(Total) : 0.f;

	if (FinalRankText.IsValid())
	{
		const FText Rank = Ratio >= 0.85f ? NSLOCTEXT("GlassQuiz", "R1", "MAESTRO SKALD")
			: Ratio >= 0.55f ? NSLOCTEXT("GlassQuiz", "R2", "VIAGGIATORE DEL NORD")
			: NSLOCTEXT("GlassQuiz", "R3", "INIZIATO DELLA SALA");
		FinalRankText->SetText(Rank);
	}

	if (FinalSummaryText.IsValid())
	{
		const FText Summary = Ratio >= 0.85f
			? NSLOCTEXT("GlassQuiz", "S1", "Hai colto ogni dettaglio dei reperti esposti nella sala.")
			: Ratio >= 0.55f
			? NSLOCTEXT("GlassQuiz", "S2", "Ottimo percorso: qualche reperto merita ancora uno sguardo da vicino.")
			: NSLOCTEXT("GlassQuiz", "S3", "Riguarda le schede dei reperti e torna al leggio per migliorare il punteggio.");
		FinalSummaryText->SetText(Summary);
	}
}
