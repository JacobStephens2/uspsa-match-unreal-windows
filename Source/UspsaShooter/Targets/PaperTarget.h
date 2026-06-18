#pragma once

#include "CoreMinimal.h"
#include "Targets/ShootableTarget.h"
#include "PaperTarget.generated.h"

/**
 * A USPSA cardboard target. Scores Alpha / Charlie / Delta by where the round
 * lands on the face, and requires two scoring hits to be neutralized
 * ("two to the body"). If flagged as a no-shoot, every hit is a penalty.
 */
UCLASS()
class USPSASHOOTER_API APaperTarget : public AShootableTarget
{
	GENERATED_BODY()

public:
	APaperTarget();

	virtual EUspsaScoreZone ResolveShot(const FHitResult& Hit) override;
	virtual void SetNoShoot(bool bInNoShoot) override;

	/** Scoring hits needed before the target is considered down. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "USPSA")
	int32 RequiredHits = 2;

protected:
	virtual void BeginPlay() override;

	int32 ScoringHits = 0;

	/** Classify an impact (in world space) into A/C/D using the target face. */
	EUspsaScoreZone ClassifyImpact(const FVector& WorldImpact) const;

	/** Update color + lean so the player can see how many hits have landed. */
	void ApplyHitVisual();

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DynMat;
	FRotator InitialRot = FRotator::ZeroRotator;
};
