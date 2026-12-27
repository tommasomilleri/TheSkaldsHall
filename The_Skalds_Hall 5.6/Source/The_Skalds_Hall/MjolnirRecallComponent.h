#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MjolnirRecallComponent.generated.h"

class UMotionControllerComponent;
class UPrimitiveComponent;
class UAudioComponent;
class USoundBase;
class USoundAttenuation;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMjolnirArrived, UMotionControllerComponent*, TargetController);

UCLASS(ClassGroup = (VR), meta = (BlueprintSpawnableComponent))
class THE_SKALDS_HALL_API UMjolnirRecallComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMjolnirRecallComponent();

	/** Avvia il volo di ritorno verso la mano specificata. */
	UFUNCTION(BlueprintCallable, Category = "Mjolnir")
	void StartRecall(UMotionControllerComponent* TargetController);

	/** Interrompe il richiamo a mezz'aria riattivando la gravita'. */
	UFUNCTION(BlueprintCallable, Category = "Mjolnir")
	void CancelRecall();

	UFUNCTION(BlueprintPure, Category = "Mjolnir")
	bool IsRecalling() const { return bIsRecalling; }

	/** Evento sparato quando il martello arriva nel palmo: collegalo a TryGrab nel Blueprint. */
	UPROPERTY(BlueprintAssignable, Category = "Mjolnir|Events")
	FOnMjolnirArrived OnHammerArrived;

	/** Velocita' media di volo (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Flight", meta = (ClampMin = "100.0"))
	float RecallSpeed = 950.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Flight", meta = (ClampMin = "0.1"))
	float MinFlightDuration = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Flight", meta = (ClampMin = "0.2"))
	float MaxFlightDuration = 1.15f;

	/** Leggero arco verso l'alto durante il volo (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Flight")
	float ArcHeight = 25.f;

	/** Velocita' di rotazione su se stesso in volo (gradi/sec). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Flight")
	float SpinSpeedDegPerSec = 720.f;

	/** Distanza dal palmo a cui scatta la presa automatica (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Flight", meta = (ClampMin = "2.0"))
	float CatchDistance = 12.f;

	/** Offset di rotazione finale per farlo atterrare dritto nella mano. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Flight")
	FRotator FinalHandRotationOffset = FRotator::ZeroRotator;

	/** Suono continuo (whoosh/vento) durante il volo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Audio")
	TObjectPtr<USoundBase> FlightLoopSound;

	/** Suono secco dell'impatto quando atterra in mano. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Audio")
	TObjectPtr<USoundBase> CatchImpactSound;

	/** Assegna il tuo ATT_VR_Binaural. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mjolnir|Audio")
	TObjectPtr<USoundAttenuation> BinauralAttenuation;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY()
	TObjectPtr<UPrimitiveComponent> HammerPrimitive;

	UPROPERTY()
	TObjectPtr<UMotionControllerComponent> TargetHand;

	UPROPERTY()
	TObjectPtr<UAudioComponent> FlightAudio;

	bool bIsRecalling = false;
	float ElapsedTime = 0.f;
	float FlightDuration = 0.5f;
	FVector StartLocation = FVector::ZeroVector;
	FVector LastLocation = FVector::ZeroVector;
	FVector CurrentVelocity = FVector::ZeroVector;
	ECollisionEnabled::Type SavedCollisionEnabled = ECollisionEnabled::QueryAndPhysics;

	bool IsAlreadyHeld() const;
	void FinishCatch();
};
