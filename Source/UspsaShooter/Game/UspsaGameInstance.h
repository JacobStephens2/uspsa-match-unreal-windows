#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "UspsaTypes.h"
#include "UspsaGameInstance.generated.h"

/**
 * Persists across level reloads so the current stage number (and the last
 * stage's result) survive the OpenLevel used to restart / advance stages.
 */
UCLASS()
class USPSASHOOTER_API UUspsaGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, Category = "USPSA")
	int32 CurrentStage = 1;

	UPROPERTY(BlueprintReadOnly, Category = "USPSA")
	int32 NumStages = 2;

	/** Carried from the just-finished stage so the next level can show it. */
	UPROPERTY(BlueprintReadWrite, Category = "USPSA")
	float LastStageHitFactor = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "USPSA")
	bool bHasLastResult = false;

	void AdvanceStage()
	{
		// Wrap back to Stage 1 after the final stage so the match loops.
		CurrentStage = (CurrentStage >= NumStages) ? 1 : (CurrentStage + 1);
	}
};
