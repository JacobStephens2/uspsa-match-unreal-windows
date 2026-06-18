#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "UspsaGameMode.generated.h"

class AStageManager;
class UUspsaAudioManager;

/**
 * Owns the procedural stage. On BeginPlay it spawns a StageManager and builds
 * whichever stage the game instance currently points at, so the whole game runs
 * from a single empty level.
 */
UCLASS()
class USPSASHOOTER_API AUspsaGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AUspsaGameMode();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintPure, Category = "USPSA")
	AStageManager* GetStageManager() const { return StageManager; }

	UUspsaAudioManager* GetAudio() const { return Audio; }

	/** Buzzer — starts the shot timer for the current stage. */
	UFUNCTION(BlueprintCallable, Category = "USPSA")
	void StartStage();

	/** Called by the player pawn when it dies. */
	void NotifyShooterDown();

	/** Reload the level to re-run the current stage. */
	UFUNCTION(BlueprintCallable, Category = "USPSA")
	void RestartCurrentStage();

	/** Advance to the next stage (if any) and reload. */
	UFUNCTION(BlueprintCallable, Category = "USPSA")
	void AdvanceStage();

private:
	UPROPERTY() TObjectPtr<AStageManager> StageManager;
	UPROPERTY() TObjectPtr<UUspsaAudioManager> Audio;

	void ReloadLevel();

	// Headless screenshot mode (-AutoShot [-FlashTest] [-Stage=N]) for visual QA.
	void TakeAutoShot();
	void QuitAutoShot();
	FTimerHandle AutoShotTimer;
	FTimerHandle QuitTimer;
};
