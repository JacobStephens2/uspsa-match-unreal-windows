#pragma once

#include "CoreMinimal.h"
#include "UspsaTypes.generated.h"

/**
 * Scoring zones, modelled on USPSA paper/steel scoring under Major power factor.
 * Paper: Alpha = 5, Charlie = 4, Delta = 2. Steel = 5. A miss or a hit on a
 * "no-shoot" (hostage/non-threat) costs points.
 */
UENUM(BlueprintType)
enum class EUspsaScoreZone : uint8
{
	Alpha     UMETA(DisplayName = "Alpha (A)"),
	Charlie   UMETA(DisplayName = "Charlie (C)"),
	Delta     UMETA(DisplayName = "Delta (D)"),
	Steel     UMETA(DisplayName = "Steel"),
	Miss      UMETA(DisplayName = "Miss"),
	NoShoot   UMETA(DisplayName = "No-Shoot"),
	Neutralized UMETA(DisplayName = "Threat Neutralized")
};

/** Current state of a single stage / course of fire. */
UENUM(BlueprintType)
enum class EStageState : uint8
{
	Ready    UMETA(DisplayName = "Ready (Make Ready)"),
	Standby  UMETA(DisplayName = "Standby (waiting for the buzzer)"),
	Running  UMETA(DisplayName = "Running"),
	Clear    UMETA(DisplayName = "Stage Clear"),
	Failed   UMETA(DisplayName = "Stage Failed (Shooter Down)")
};

/** Point values per zone (Major power factor). */
namespace UspsaScoring
{
	FORCEINLINE int32 PointsForZone(EUspsaScoreZone Zone)
	{
		switch (Zone)
		{
		case EUspsaScoreZone::Alpha:       return 5;
		case EUspsaScoreZone::Charlie:     return 4;
		case EUspsaScoreZone::Delta:       return 2;
		case EUspsaScoreZone::Steel:       return 5;
		case EUspsaScoreZone::Neutralized: return 5;
		case EUspsaScoreZone::Miss:        return -10; // mike
		case EUspsaScoreZone::NoShoot:     return -10; // hit on a non-threat
		default:                           return 0;
		}
	}

	FORCEINLINE FString ZoneToString(EUspsaScoreZone Zone)
	{
		switch (Zone)
		{
		case EUspsaScoreZone::Alpha:       return TEXT("A");
		case EUspsaScoreZone::Charlie:     return TEXT("C");
		case EUspsaScoreZone::Delta:       return TEXT("D");
		case EUspsaScoreZone::Steel:       return TEXT("STEEL");
		case EUspsaScoreZone::Neutralized: return TEXT("THREAT DOWN");
		case EUspsaScoreZone::Miss:        return TEXT("MISS");
		case EUspsaScoreZone::NoShoot:     return TEXT("NO-SHOOT");
		default:                           return TEXT("?");
		}
	}
}

/** Running tally for a stage, used to compute the hit factor. */
USTRUCT(BlueprintType)
struct FStageScore
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int32 Alphas = 0;
	UPROPERTY(BlueprintReadOnly) int32 Charlies = 0;
	UPROPERTY(BlueprintReadOnly) int32 Deltas = 0;
	UPROPERTY(BlueprintReadOnly) int32 Steels = 0;
	UPROPERTY(BlueprintReadOnly) int32 Misses = 0;
	UPROPERTY(BlueprintReadOnly) int32 NoShoots = 0;
	UPROPERTY(BlueprintReadOnly) int32 Procedurals = 0;
	UPROPERTY(BlueprintReadOnly) float TimeSeconds = 0.f;

	void AddZone(EUspsaScoreZone Zone)
	{
		switch (Zone)
		{
		case EUspsaScoreZone::Alpha:   ++Alphas;   break;
		case EUspsaScoreZone::Charlie: ++Charlies; break;
		case EUspsaScoreZone::Delta:   ++Deltas;   break;
		case EUspsaScoreZone::Steel:
		case EUspsaScoreZone::Neutralized: ++Steels; break;
		case EUspsaScoreZone::Miss:    ++Misses;   break;
		case EUspsaScoreZone::NoShoot: ++NoShoots; break;
		default: break;
		}
	}

	int32 RawPoints() const
	{
		return Alphas   * UspsaScoring::PointsForZone(EUspsaScoreZone::Alpha)
		     + Charlies * UspsaScoring::PointsForZone(EUspsaScoreZone::Charlie)
		     + Deltas   * UspsaScoring::PointsForZone(EUspsaScoreZone::Delta)
		     + Steels   * UspsaScoring::PointsForZone(EUspsaScoreZone::Steel)
		     + Misses   * UspsaScoring::PointsForZone(EUspsaScoreZone::Miss)
		     + NoShoots * UspsaScoring::PointsForZone(EUspsaScoreZone::NoShoot)
		     + Procedurals * (-10);
	}

	/** Hit factor = points / time, the core USPSA performance metric. */
	float HitFactor() const
	{
		const int32 Pts = FMath::Max(0, RawPoints());
		return (TimeSeconds > KINDA_SMALL_NUMBER) ? (Pts / TimeSeconds) : 0.f;
	}
};
