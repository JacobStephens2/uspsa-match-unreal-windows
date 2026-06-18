#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UspsaTypes.h"
#include "StageManager.generated.h"

class AShootableTarget;
class ARancheroEnemy;

/**
 * Builds and runs a single USPSA course of fire entirely in code: spawns the
 * floor, lighting, targets (and, on Stage 2, the ranchero), runs the buzzer /
 * shot timer, tallies score, and decides when the stage is clear or failed.
 */
UCLASS()
class USPSASHOOTER_API AStageManager : public AActor
{
	GENERATED_BODY()

public:
	AStageManager();

	virtual void Tick(float DeltaSeconds) override;

	/** Build the course for the given stage number. Called by the game mode. */
	void BuildStage(int32 InStageNumber);

	/** The buzzer: begins the shot timer. No-op unless we are in Ready. */
	UFUNCTION(BlueprintCallable, Category = "USPSA")
	void StartStage();

	/** Player weapon reports each scoring round here (ignored unless Running). */
	void RegisterScore(EUspsaScoreZone Zone);

	/** A threat (target or ranchero) has been neutralized. */
	void NotifyThreatDown();

	/** The competitor has been killed (Stage 2). */
	void NotifyShooterDown();

	// ---- HUD accessors ----
	UFUNCTION(BlueprintPure, Category = "USPSA") EStageState GetState() const { return State; }
	UFUNCTION(BlueprintPure, Category = "USPSA") int32 GetStageNumber() const { return StageNumber; }
	UFUNCTION(BlueprintPure, Category = "USPSA") int32 GetThreatsRemaining() const { return ThreatsRemaining; }
	UFUNCTION(BlueprintPure, Category = "USPSA") float GetElapsedTime() const { return Score.TimeSeconds; }
	UFUNCTION(BlueprintPure, Category = "USPSA") const FStageScore& GetScore() const { return Score; }
	UFUNCTION(BlueprintPure, Category = "USPSA") FString GetStageTitle() const { return StageTitle; }

private:
	UPROPERTY() EStageState State = EStageState::Ready;
	int32 StageNumber = 1;
	FString StageTitle;
	int32 ThreatsRemaining = 0;

	FStageScore Score;

	UPROPERTY() TArray<TObjectPtr<AShootableTarget>> Targets;
	UPROPERTY() TArray<TObjectPtr<AActor>> Props;

	// --- procedural build helpers ---
	void SpawnEnvironment();
	void SpawnStageOne();
	void SpawnStageTwo();

	AShootableTarget* SpawnTarget(TSubclassOf<AShootableTarget> Class, const FVector& Loc, const FRotator& Rot, bool bNoShoot);
	ARancheroEnemy* SpawnRanchero(const FVector& Loc);
	AActor* SpawnProp(const TCHAR* MeshPath, const FVector& Loc, const FVector& Scale, bool bBlocking,
		const FLinearColor& Color = FLinearColor(0.5f, 0.5f, 0.5f));

	UFUNCTION()
	void HandleTargetNeutralized(AShootableTarget* Target);

	void EndStage(EStageState EndState);
};
