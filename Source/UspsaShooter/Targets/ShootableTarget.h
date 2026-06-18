#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UspsaTypes.h"
#include "ShootableTarget.generated.h"

class UStaticMeshComponent;
class AShootableTarget;

/** Broadcast when a target becomes fully neutralized (no more scoring hits required). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTargetNeutralized, AShootableTarget*, Target);

/**
 * Base class for anything the shooter can engage for score: USPSA paper
 * targets and steel poppers. The weapon does a line trace; if it hits one of
 * these it calls ResolveShot(), which returns the zone scored.
 */
UCLASS(Abstract)
class USPSASHOOTER_API AShootableTarget : public AActor
{
	GENERATED_BODY()

public:
	AShootableTarget();

	/**
	 * Resolve an incoming hit. Returns the zone scored for this single round.
	 * Subclasses decide zone from the impact location and manage neutralization.
	 */
	virtual EUspsaScoreZone ResolveShot(const FHitResult& Hit);

	/** True once this target needs no further hits to be considered done. */
	UFUNCTION(BlueprintPure, Category = "USPSA")
	bool IsNeutralized() const { return bNeutralized; }

	/** A no-shoot must NOT be neutralized; hitting it is a penalty. */
	UFUNCTION(BlueprintPure, Category = "USPSA")
	bool IsNoShoot() const { return bNoShoot; }

	/** Configure as a no-shoot / non-threat (set by the stage builder at spawn). */
	virtual void SetNoShoot(bool bInNoShoot) { bNoShoot = bInNoShoot; }

	/** Fired once when the target transitions to neutralized. */
	UPROPERTY(BlueprintAssignable, Category = "USPSA")
	FOnTargetNeutralized OnNeutralized;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "USPSA")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** A non-threat / hostage. Hitting it costs points and never counts as cleared. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "USPSA")
	bool bNoShoot = false;

	bool bNeutralized = false;

	void MarkNeutralized();
};
