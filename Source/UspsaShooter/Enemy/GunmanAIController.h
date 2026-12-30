#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "GunmanAIController.generated.h"

/**
 * Lightweight, navmesh-free AI for the gunman. Each tick it faces the player,
 * checks line of sight, strafes to make itself a moving target while trying to
 * hold a preferred engagement range, and fires whenever it has a clear shot.
 */
UCLASS()
class USPSASHOOTER_API AGunmanAIController : public AAIController
{
	GENERATED_BODY()

public:
	AGunmanAIController();

	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(EditAnywhere, Category = "Gunman AI") float PreferredRange = 750.f;
	UPROPERTY(EditAnywhere, Category = "Gunman AI") float RangeTolerance = 200.f;
	UPROPERTY(EditAnywhere, Category = "Gunman AI") float StrafeSpeed = 1.35f;  // input scale
	UPROPERTY(EditAnywhere, Category = "Gunman AI") float AimInterpSpeed = 11.f;
	UPROPERTY(EditAnywhere, Category = "Gunman AI") float AimToleranceDeg = 9.f;

	/** Seconds of clear sight he needs before his first shot, so the player can act on the buzzer. */
	UPROPERTY(EditAnywhere, Category = "Gunman") float ReactionTime = 1.4f;

private:
	float SightTime = 0.f;
	FRotator Aim = FRotator(0.f, 180.f, 0.f); // he starts out facing the shooter

	bool HasLineOfSight(class APawn* Self, class APawn* Target) const;
};
