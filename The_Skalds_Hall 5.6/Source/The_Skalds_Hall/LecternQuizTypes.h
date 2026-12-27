#pragma once

#include "CoreMinimal.h"
#include "LecternQuizTypes.generated.h"

USTRUCT(BlueprintType)
struct FLecternQuizQuestion
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz")
	FText QuestionText;

	/** Supporta da 2 a 4 risposte. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz")
	TArray<FText> Answers;

	/** Indice 0-based della risposta esatta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz", meta = (ClampMin = "0", ClampMax = "3"))
	int32 CorrectIndex = 0;

	/** Breve nota storica mostrata dopo la scelta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiz", meta = (MultiLine = true))
	FText Explanation;
};
