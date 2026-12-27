#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/SlateTypes.h"
#include "LecternQuizTypes.h"

class UFont;
class SButton;
class SBorder;
class STextBlock;
class SWidgetSwitcher;

DECLARE_DELEGATE_OneParam(FOnGlassQuizAnswerClicked, int32);
DECLARE_DELEGATE(FOnGlassQuizRetryClicked);

class SGlassQuizWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGlassQuizWidget)
		: _Width(900.f)
		, _TitleSize(34.f)
		, _BodySize(23.f)
		, _BackgroundOpacity(0.72f)
		, _TitleFont(nullptr)
		, _BodyFont(nullptr)
		{
		}
		SLATE_ARGUMENT(float, Width)
		SLATE_ARGUMENT(float, TitleSize)
		SLATE_ARGUMENT(float, BodySize)
		SLATE_ARGUMENT(float, BackgroundOpacity)
		SLATE_ARGUMENT(UFont*, TitleFont)
		SLATE_ARGUMENT(UFont*, BodyFont)
		SLATE_EVENT(FOnGlassQuizAnswerClicked, OnAnswerClicked)
		SLATE_EVENT(FOnGlassQuizRetryClicked, OnRetryClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 0 = spenta sul leggio, 1 = attiva con bordi dorati. */
	void SetActivationGlow(float Alpha);

	void ShowDormantPage(const FText& DormantHint);
	void ShowQuestionPage(const FLecternQuizQuestion& Question, int32 Index, int32 Total);
	void ShowAnswerFeedback(int32 ChosenIndex, int32 CorrectIndex, const FText& Explanation);
	void ShowResultPage(int32 Score, int32 Total);

private:
	static constexpr int32 MaxAnswers = 4;
	TSharedPtr<SBorder> OuterBorder;

	float ActiveBgOpacity = 0.72f;
	int32 ActivePageIndex = 0;

	FOnGlassQuizAnswerClicked OnAnswerClickedDelegate;
	FOnGlassQuizRetryClicked OnRetryClickedDelegate;

	// Brush Slate (stesso linguaggio visivo di SGlassCardWidget)
	TSharedPtr<FSlateRoundedBoxBrush> GlassBrush;
	TSharedPtr<FSlateRoundedBoxBrush> AccentBrush;
	TSharedPtr<FSlateRoundedBoxBrush> DividerBrush;
	TSharedPtr<FSlateRoundedBoxBrush> FeedbackBrush;

	// Stili dei bottoni (membri persistenti: SButton conserva un puntatore)
	FButtonStyle DefaultButtonStyle;
	FButtonStyle CorrectButtonStyle;
	FButtonStyle WrongButtonStyle;

	// Widget aggiornati a runtime
	TSharedPtr<SWidgetSwitcher> PageSwitcher;
	TSharedPtr<STextBlock> DormantSubText;

	TSharedPtr<STextBlock> CounterText;
	TSharedPtr<STextBlock> QuestionText;
	TArray<TSharedPtr<SButton>> AnswerButtons;
	TArray<TSharedPtr<STextBlock>> AnswerLabels;
	TSharedPtr<SBorder> FeedbackBorder;
	TSharedPtr<STextBlock> FeedbackText;

	TSharedPtr<STextBlock> FinalScoreText;
	TSharedPtr<STextBlock> FinalRankText;
	TSharedPtr<STextBlock> FinalSummaryText;

	FSlateFontInfo MakeFont(UFont* CustomFont, const FName FallbackStyle, float Size) const;
	FButtonStyle MakeButtonStyle(
		const FLinearColor& NormalBg, const FLinearColor& NormalBorder,
		const FLinearColor& HoverBg, const FLinearColor& HoverBorder,
		const FLinearColor& PressedBg) const;
};
