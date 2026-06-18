#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "RancheroAIController.generated.h"

/**
 * Lightweight, navmesh-free AI for the ranchero. Each tick it faces the player,
 * checks line of sight, strafes to make itself a moving target while trying to
 * hold a preferred engagement range, and fires whenever it has a clear shot.
 */
UCLASS()
class USPSASHOOTER_API ARancheroAIController : public AAIController
{
	GENERATED_BODY()

public:
	ARancheroAIController();

	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(EditAnywhere, Category = "Ranchero AI") float PreferredRange = 750.f;
	UPROPERTY(EditAnywhere, Category = "Ranchero AI") float RangeTolerance = 200.f;
	UPROPERTY(EditAnywhere, Category = "Ranchero AI") float StrafeSpeed = 1.35f;  // input scale
	UPROPERTY(EditAnywhere, Category = "Ranchero AI") float AimInterpSpeed = 11.f;
	UPROPERTY(EditAnywhere, Category = "Ranchero AI") float AimToleranceDeg = 9.f;

private:
	bool HasLineOfSight(class APawn* Self, class APawn* Target) const;
};
