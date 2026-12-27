#include "LecternQuizActor.h"
#include "SGlassQuizWidget.h"
#include "Components/WidgetComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SphereComponent.h"
#include "Components/LightComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "NiagaraComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ALecternQuizActor::ALecternQuizActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	PanelPivot = CreateDefaultSubobject<USceneComponent>(TEXT("PanelPivot"));
	PanelPivot->SetupAttachment(Root);

	CardWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("CardWidget"));
	CardWidget->SetupAttachment(PanelPivot);
	CardWidget->SetWidgetSpace(EWidgetSpace::World);
	CardWidget->SetDrawSize(FVector2D(900.f, 620.f));
	CardWidget->SetDrawAtDesiredSize(true);
	CardWidget->SetPivot(FVector2D(0.5f, 0.5f));
	CardWidget->SetTwoSided(true);
	CardWidget->SetBlendMode(EWidgetBlendMode::Transparent);
	CardWidget->SetBackgroundColor(FLinearColor::Transparent);
	CardWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CardWidget->SetCastShadow(false);
	CardWidget->SetTranslucentSortPriority(10);

	GlassPanel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlassPanel"));
	GlassPanel->SetupAttachment(PanelPivot);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(
		TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneMesh.Succeeded())
	{
		GlassPanel->SetStaticMesh(PlaneMesh.Object);
	}
	GlassPanel->SetRelativeRotation(FRotator(0.f, 90.f, -90.f));
	GlassPanel->SetRelativeLocation(FVector(-0.5f, 0.f, 0.f));
	GlassPanel->SetRelativeScale3D(FVector(0.52f, 0.36f, 1.f));
	GlassPanel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GlassPanel->SetCastShadow(false);
	GlassPanel->SetVisibility(false);

	GoldGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GoldGlowLight"));
	GoldGlowLight->SetupAttachment(PanelPivot);
	GoldGlowLight->SetRelativeLocation(FVector(12.f, 0.f, 0.f));
	GoldGlowLight->SetLightColor(FLinearColor(0.95f, 0.72f, 0.32f));
	GoldGlowLight->SetAttenuationRadius(110.f);
	GoldGlowLight->SetIntensityUnits(ELightUnits::Lumens);
	GoldGlowLight->SetIntensity(0.f);
	GoldGlowLight->SetCastShadows(false);

	FeedbackAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("FeedbackAudio"));
	FeedbackAudio->SetupAttachment(PanelPivot);
	FeedbackAudio->bAutoActivate = false;
	FeedbackAudio->bAllowSpatialization = true;

	ProximityTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("ProximityTrigger"));
	ProximityTrigger->SetupAttachment(Root);
	ProximityTrigger->InitSphereRadius(180.f);
	ProximityTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ProximityTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	ProximityTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void ALecternQuizActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (ProximityTrigger)
	{
		ProximityTrigger->SetSphereRadius(ProximityRadius);
	}
	if (GlassPanel)
	{
		if (GlassMaterial)
		{
			GlassPanel->SetMaterial(0, GlassMaterial);
			GlassPanel->SetVisibility(true);
		}
		else
		{
			GlassPanel->SetVisibility(false);
		}
	}

	ApplyPose(0.f, 0.f);
}

void ALecternQuizActor::BeginPlay()
{
	Super::BeginPlay();

	PopulateFallbackQuestions();
	BuildWidget();

	if (GlassPanel)
	{
		if (GlassMaterial)
		{
			GlassPanel->SetMaterial(0, GlassMaterial);
			GlassPanel->SetVisibility(true);
		}
		else
		{
			GlassPanel->SetVisibility(false);
		}
	}

	if (FeedbackAudio && BinauralAttenuation)
	{
		FeedbackAudio->AttenuationSettings = BinauralAttenuation;
	}

	if (ProximityTrigger)
	{
		ProximityTrigger->SetSphereRadius(ProximityRadius);
		ProximityTrigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &ALecternQuizActor::OnProximityBegin);
	}

	bIsActive = false;
	ActivateAlpha = 0.f;
	ApplyPose(0.f, 0.f);
	SetCandlesLit(false);

	if (QuizSlate.IsValid())
	{
		QuizSlate->SetActivationGlow(0.f);
		const FText Hint = RequiredExhibits > 0
			? FText::Format(
				NSLOCTEXT("GlassQuiz", "ReqHint", "Esplora {0} reperti nella sala per risvegliare la prova"),
				FText::AsNumber(RequiredExhibits))
			: NSLOCTEXT("GlassQuiz", "NearHint", "Avvicinati al leggio per iniziare la prova");
		QuizSlate->ShowDormantPage(Hint);
	}

	CardWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CardWidget->SetRedrawTime(0.5f);
	CardWidget->RequestRenderUpdate();

	if (UWorld* World = GetWorld())
	{
		FTimerHandle InitSizeHandle;
		World->GetTimerManager().SetTimer(
			InitSizeHandle,
			FTimerDelegate::CreateWeakLambda(this, [this]() { UpdatePanelSize(); }),
			0.1f,
			false);
	}
}

void ALecternQuizActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AdvanceTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ALecternQuizActor::BuildWidget()
{
	const float PixelWidth = FMath::Max(CardPixelWidth, 400.f);

	QuizSlate = SNew(SGlassQuizWidget)
		.Width(PixelWidth)
		.TitleSize(TitleFontSize)
		.BodySize(BodyFontSize)
		.BackgroundOpacity(BackgroundOpacity)
		.TitleFont(TitleFont)
		.BodyFont(BodyFont)
		.OnAnswerClicked(FOnGlassQuizAnswerClicked::CreateUObject(this, &ALecternQuizActor::HandleAnswerClicked))
		.OnRetryClicked(FOnGlassQuizRetryClicked::CreateUObject(this, &ALecternQuizActor::RestartQuiz));

	CardWidget->SetSlateWidget(QuizSlate.ToSharedRef());
	CardWidget->SetRelativeScale3D(FVector(CardWorldWidth / PixelWidth));
	CardWidget->RequestRenderUpdate();
}

void ALecternQuizActor::PopulateFallbackQuestions()
{
	if (Questions.Num() > 0) return;

	FLecternQuizQuestion Q1;
	Q1.QuestionText = NSLOCTEXT("GlassQuiz", "Q1", "Quale alfabeto runico veniva usato nell'Epoca Vichinga per scrivere l'Antico Norreno?");
	Q1.Answers = {
		NSLOCTEXT("GlassQuiz", "Q1A", "Elder Futhark"),
		NSLOCTEXT("GlassQuiz", "Q1B", "Younger Futhark"),
		NSLOCTEXT("GlassQuiz", "Q1C", "Alfabeto Gotico")
	};
	Q1.CorrectIndex = 1;
	Q1.Explanation = NSLOCTEXT("GlassQuiz", "Q1E", "Il Younger Futhark a 16 rune era la scrittura effettiva dell'epoca vichinga.");
	Questions.Add(Q1);

	FLecternQuizQuestion Q2;
	Q2.QuestionText = NSLOCTEXT("GlassQuiz", "Q2", "Qual era il ruolo dello Skald nelle sale norrene?");
	Q2.Answers = {
		NSLOCTEXT("GlassQuiz", "Q2A", "Custodire e tramandare gesta e miti in versi"),
		NSLOCTEXT("GlassQuiz", "Q2B", "Forgiare gli scudi in frassino"),
		NSLOCTEXT("GlassQuiz", "Q2C", "Tracciare le rotte con la pietra solare")
	};
	Q2.CorrectIndex = 0;
	Q2.Explanation = NSLOCTEXT("GlassQuiz", "Q2E", "Gli scaldi erano i poeti di corte che tramandavano la memoria storica.");
	Questions.Add(Q2);
}

void ALecternQuizActor::RegisterExhibitExplored(FName ExhibitId)
{
	if (bIsActive || ExhibitId.IsNone()) return;

	ExploredExhibits.Add(ExhibitId);

	const int32 Remaining = FMath::Max(0, RequiredExhibits - ExploredExhibits.Num());
	if (RequiredExhibits > 0 && Remaining == 0)
	{
		ActivateQuiz();
	}
	else if (QuizSlate.IsValid() && RequiredExhibits > 0)
	{
		QuizSlate->ShowDormantPage(FText::Format(
			NSLOCTEXT("GlassQuiz", "RemHint", "Reperti rimasti per risvegliare la prova: {0}"),
			FText::AsNumber(Remaining)));
		CardWidget->RequestRenderUpdate();
	}
}

void ALecternQuizActor::ActivateQuiz()
{
	if (bIsActive) return;

	bIsActive = true;
	FloatTime = 0.f;

	if (VikingHornSound)
	{
		UGameplayStatics::PlaySound2D(this, VikingHornSound, HornVolume);
	}

	SetCandlesLit(true);

	CardWidget->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CardWidget->SetCollisionResponseToAllChannels(ECR_Ignore);
	CardWidget->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	CardWidget->SetRedrawTime(0.f);

	RestartQuiz();
	CardWidget->RecreatePhysicsState();
	LastCollisionDrawSize = FVector2D::ZeroVector;

	SetActorTickEnabled(true);
	BP_OnQuizActivated();
}

void ALecternQuizActor::RestartQuiz()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AdvanceTimerHandle);
	}
	CurrentQuestionIndex = 0;
	Score = 0;
	bInputLocked = false;
	LoadCurrentQuestion();
}

void ALecternQuizActor::LoadCurrentQuestion()
{
	if (!QuizSlate.IsValid()) return;

	if (Questions.IsValidIndex(CurrentQuestionIndex))
	{
		bInputLocked = false;
		QuizSlate->ShowQuestionPage(Questions[CurrentQuestionIndex], CurrentQuestionIndex, Questions.Num());
	}
	else
	{
		QuizSlate->ShowResultPage(Score, Questions.Num());
		PlaySpatialSound(CompletedSound);
		BP_OnQuizCompleted(Score, Questions.Num());
	}
	CardWidget->RequestRenderUpdate();
}

void ALecternQuizActor::HandleAnswerClicked(int32 AnswerIndex)
{
	if (!bIsActive || bInputLocked || !Questions.IsValidIndex(CurrentQuestionIndex)) return;

	bInputLocked = true;
	const FLecternQuizQuestion& Q = Questions[CurrentQuestionIndex];
	const int32 SafeCorrect = FMath::Clamp(Q.CorrectIndex, 0, FMath::Max(0, Q.Answers.Num() - 1));
	const bool bIsCorrect = (AnswerIndex == SafeCorrect);

	if (bIsCorrect)
	{
		++Score;
	}

	if (QuizSlate.IsValid())
	{
		QuizSlate->ShowAnswerFeedback(AnswerIndex, SafeCorrect, Q.Explanation);
		CardWidget->RequestRenderUpdate();
	}

	PlaySpatialSound(bIsCorrect ? CorrectSound : WrongSound);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			AdvanceTimerHandle,
			this,
			&ALecternQuizActor::AdvanceQuestion,
			AdvanceDelaySeconds,
			false);
	}
}

void ALecternQuizActor::AdvanceQuestion()
{
	++CurrentQuestionIndex;
	LoadCurrentQuestion();
}

void ALecternQuizActor::ApplyPose(float Alpha, float BobOffset)
{
	const float Eased = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(Alpha, 0.f, 1.f), 2.5f);

	const float CurrentZ = FMath::Lerp(0.f, LiftHeight, Eased) + BobOffset * Eased;
	const float CurrentPitch = FMath::Lerp(RestPitch, ActivePitch, Eased);

	if (PanelPivot)
	{
		PanelPivot->SetRelativeLocation(FVector(0.f, 0.f, CurrentZ));
		PanelPivot->SetRelativeRotation(FRotator(CurrentPitch, 0.f, 0.f));
	}

	if (GoldGlowLight)
	{
		GoldGlowLight->SetIntensity(GoldLightIntensity * Eased);
	}

	if (QuizSlate.IsValid())
	{
		QuizSlate->SetActivationGlow(Eased);
	}
}

void ALecternQuizActor::UpdatePanelSize()
{
	if (!GlassPanel || !GlassPanel->IsVisible() || !CardWidget) return;

	const FVector2D DrawSize = CardWidget->GetCurrentDrawSize();
	const float Scale = CardWidget->GetRelativeScale3D().X;
	const float WidthCm = static_cast<float>(DrawSize.X) * Scale;
	const float HeightCm = static_cast<float>(DrawSize.Y) * Scale;
	if (WidthCm <= 0.f || HeightCm <= 0.f) return;

	GlassPanel->SetRelativeScale3D(FVector(WidthCm / 100.f * 1.02f, HeightCm / 100.f * 1.04f, 1.f));
	GlassPanel->SetRelativeLocation(FVector(-0.5f, 0.f, 0.f));
}

void ALecternQuizActor::SetCandlesLit(bool bLit)
{
	for (AActor* Candle : LinkedCandles)
	{
		if (!IsValid(Candle)) continue;

		TArray<ULightComponent*> Lights;
		Candle->GetComponents<ULightComponent>(Lights);
		for (ULightComponent* L : Lights)
		{
			L->SetVisibility(bLit, true);
		}

		TArray<UNiagaraComponent*> NiagaraFX;
		Candle->GetComponents<UNiagaraComponent>(NiagaraFX);
		for (UNiagaraComponent* FX : NiagaraFX)
		{
			if (bLit) FX->Activate(true);
			else FX->Deactivate();
		}

		TArray<UParticleSystemComponent*> CascadeFX;
		Candle->GetComponents<UParticleSystemComponent>(CascadeFX);
		for (UParticleSystemComponent* FX : CascadeFX)
		{
			if (bLit) FX->Activate(true);
			else FX->Deactivate();
		}
	}
}

void ALecternQuizActor::PlaySpatialSound(USoundBase* Sound)
{
	if (!FeedbackAudio || !Sound) return;
	FeedbackAudio->SetSound(Sound);
	FeedbackAudio->Play();
}

void ALecternQuizActor::OnProximityBegin(UPrimitiveComponent*, AActor* OtherActor,
	UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (bIsActive || !bActivateOnProximity || RequiredExhibits > 0) return;

	if (OtherActor && OtherActor == UGameplayStatics::GetPlayerPawn(this, 0))
	{
		ActivateQuiz();
	}
}

void ALecternQuizActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (ActivateAlpha < 1.f)
	{
		const float Speed = LiftDuration > KINDA_SMALL_NUMBER ? (1.f / LiftDuration) : 4.f;
		ActivateAlpha = FMath::Min(1.f, ActivateAlpha + DeltaTime * Speed);
		CardWidget->RequestRenderUpdate();
	}

	FloatTime += DeltaTime * FloatSpeed;
	const float Bob = FloatAmplitude * FMath::Sin(FloatTime);

	ApplyPose(ActivateAlpha, Bob);
	UpdatePanelSize();
	if (CardWidget && CardWidget->GetCollisionEnabled() != ECollisionEnabled::NoCollision)
	{
		const FVector2D CurrentSize = CardWidget->GetCurrentDrawSize();
		if (!CurrentSize.IsNearlyZero() && !CurrentSize.Equals(LastCollisionDrawSize, 1.f))
		{
			LastCollisionDrawSize = CurrentSize;
			CardWidget->RecreatePhysicsState();
		}
	}

}
