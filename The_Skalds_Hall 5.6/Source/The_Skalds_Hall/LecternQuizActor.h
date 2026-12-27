#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LecternQuizTypes.h"
#include "LecternQuizActor.generated.h"

class UWidgetComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class UPointLightComponent;
class UAudioComponent;
class USoundBase;
class USoundAttenuation;
class USphereComponent;
class UFont;
class SGlassQuizWidget;

UCLASS()
class THE_SKALDS_HALL_API ALecternQuizActor : public AActor
{
	GENERATED_BODY()

public:
	ALecternQuizActor();

	// --- Trigger e progressione ---
	/** Attiva la scheda sul leggio, suona il corno vichingo (ovunque nel museo) e accende le candele. */
	UFUNCTION(BlueprintCallable, Category = "Quiz")
	void ActivateQuiz();

	/** Chiama questa funzione dai reperti/schede: al raggiungimento di RequiredExhibits attiva il quiz. */
	UFUNCTION(BlueprintCallable, Category = "Quiz")
	void RegisterExhibitExplored(FName ExhibitId);

	UFUNCTION(BlueprintCallable, Category = "Quiz")
	void RestartQuiz();

	UFUNCTION(BlueprintPure, Category = "Quiz")
	bool IsQuizActive() const { return bIsActive; }

	// --- Contenuti ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Data")
	TArray<FLecternQuizQuestion> Questions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Data", meta = (ClampMin = "0.5"))
	float AdvanceDelaySeconds = 2.4f;

	/** Se > 0, il quiz si attiva da solo dopo aver visitato N reperti distinti. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Activation", meta = (ClampMin = "0"))
	int32 RequiredExhibits = 0;

	/** Se true (e RequiredExhibits == 0), si attiva quando il giocatore si avvicina al leggio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Activation")
	bool bActivateOnProximity = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Activation", meta = (ClampMin = "50.0"))
	float ProximityRadius = 180.f;

	// --- Posa obliqua sul leggio e sollevamento fisso ---
	/** Inclinazione da spenta appoggiata al leggio (gradi, + = rivolta verso l'alto). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|LecternPose", meta = (ClampMin = "0.0", ClampMax = "89.0"))
	float RestPitch = 56.f;

	/** Inclinazione da attiva mentre fluttua sopra il leggio (gradi). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|LecternPose", meta = (ClampMin = "0.0", ClampMax = "89.0"))
	float ActivePitch = 18.f;

	/** Quanto si alza sopra il leggio quando si attiva (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|LecternPose")
	float LiftHeight = 28.f;

	/** Durata animazione di risveglio (secondi). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|LecternPose", meta = (ClampMin = "0.2"))
	float LiftDuration = 1.25f;

	/** Leggero galleggiamento verticale da attiva (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|LecternPose")
	float FloatAmplitude = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|LecternPose")
	float FloatSpeed = 1.35f;

	// --- Stile identico a AGlassCardActor ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Style", meta = (ClampMin = "15.0"))
	float CardWorldWidth = 52.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Style", meta = (ClampMin = "400.0"))
	float CardPixelWidth = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Style")
	float TitleFontSize = 34.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Style")
	float BodyFontSize = 23.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Style", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BackgroundOpacity = 0.76f;

	/** Assegna lo stesso GlassMaterial usato nelle AGlassCardActor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Style")
	TObjectPtr<UMaterialInterface> GlassMaterial;

	/** Opzionali: se lasciati vuoti usa lo stesso font di SGlassCardWidget. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Style")
	TObjectPtr<UFont> TitleFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Style")
	TObjectPtr<UFont> BodyFont;

	/** Intensita' della luce dorata sul leggio quando la scheda e' attiva (0 per disattivarla). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Style", meta = (ClampMin = "0.0"))
	float GoldLightIntensity = 60.f;

	// --- Candele opzionali sul banco ---
	/** Trascina qui eventuali attori candela: partono spenti e si accendono col quiz. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Quiz|Candles")
	TArray<TObjectPtr<AActor>> LinkedCandles;

	// --- Audio ---
	/** Suono del corno vichingo: suona in 2D udibile da qualsiasi stanza del museo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Audio")
	TObjectPtr<USoundBase> VikingHornSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Audio", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float HornVolume = 0.85f;

	/** Assegna ATT_VR_Binaural per i suoni di risposta provenienti dal leggio. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Audio")
	TObjectPtr<USoundAttenuation> BinauralAttenuation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Audio")
	TObjectPtr<USoundBase> CorrectSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Audio")
	TObjectPtr<USoundBase> WrongSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz|Audio")
	TObjectPtr<USoundBase> CompletedSound;

	UFUNCTION(BlueprintImplementableEvent, Category = "Quiz|Events")
	void BP_OnQuizActivated();

	UFUNCTION(BlueprintImplementableEvent, Category = "Quiz|Events")
	void BP_OnQuizCompleted(int32 FinalScore, int32 TotalQuestions);

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	/** Pivot animato che si solleva e fluttua restando fisso sopra il leggio. */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> PanelPivot;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UWidgetComponent> CardWidget;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> GlassPanel;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> GoldGlowLight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UAudioComponent> FeedbackAudio;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> ProximityTrigger;

private:
	TSharedPtr<SGlassQuizWidget> QuizSlate;
	TSet<FName> ExploredExhibits;

	bool bIsActive = false;
	bool bInputLocked = false;
	float ActivateAlpha = 0.f;
	float FloatTime = 0.f;
	int32 CurrentQuestionIndex = 0;
	int32 Score = 0;
	FTimerHandle AdvanceTimerHandle;
	FVector2D LastCollisionDrawSize = FVector2D::ZeroVector;

	void BuildWidget();
	void PopulateFallbackQuestions();
	void UpdatePanelSize();
	void ApplyPose(float Alpha, float BobOffset);
	void SetCandlesLit(bool bLit);
	void LoadCurrentQuestion();
	void HandleAnswerClicked(int32 AnswerIndex);
	void AdvanceQuestion();
	void PlaySpatialSound(USoundBase* Sound);

	UFUNCTION()
	void OnProximityBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
