#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UspsaPlayerController.generated.h"

/**
 * Handles the match-flow inputs that sit above the pawn: the buzzer (start),
 * advancing to the next stage, and restarting the current one.
 */
UCLASS()
class USPSASHOOTER_API AUspsaPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AUspsaPlayerController();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void OnStartStage();
	void OnNextStage();
	void OnRestartStage();
	void OnShootAgain();
};
