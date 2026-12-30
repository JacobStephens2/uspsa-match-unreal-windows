#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UspsaTypes.h"
#include "WeaponComponent.generated.h"

/**
 * A simple hitscan pistol expressed as a component so it can be bolted onto
 * both the player pawn and the gunman. It traces from the owning pawn's eyes
 * along its control rotation, applies point damage to pawns, and reports
 * USPSA score to the stage manager when it strikes a scoring target.
 */
UCLASS(ClassGroup = (USPSA), meta = (BlueprintSpawnableComponent))
class USPSASHOOTER_API UWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponComponent();

	/** Attempt to fire one round. Honors fire-rate cooldown, ammo, and reload. */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool Fire();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StartReload();

	UFUNCTION(BlueprintPure, Category = "Weapon")
	int32 GetAmmoInMag() const { return AmmoInMag; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	int32 GetMagSize() const { return MagSize; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool IsReloading() const { return bReloading; }

	/** 0..1 progress through the current reload (0 when not reloading). */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	float GetReloadProgress() const;

	/** Player weapon reports score to the stage manager; enemy weapon does not. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	bool bScoringWeapon = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Ballistics")
	float Range = 12000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Ballistics")
	float Damage = 34.f;

	/** Cone half-angle in degrees added to each shot. 0 for the tack-driver player pistol. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Ballistics")
	float SpreadDegrees = 0.f;

	// --- Defaults model an 8-shot revolver (USPSA Revolver division). The enemy
	//     overrides these in AGunmanEnemy for his own semi-auto pistol. ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Handling")
	float TimeBetweenShots = 0.18f; // brisk double-action

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Handling")
	int32 MagSize = 8;              // eight rounds in the cylinder

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Handling")
	float ReloadTime = 2.2f;        // speedloader / moon-clip reload

	/** Draw a streak along the shot, so the player can see where it came from. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Effects")
	bool bDrawTracer = false;

	/** Where the streak starts, from the middle of the owner. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Effects")
	FVector MuzzleOffset = FVector::ZeroVector;

protected:
	virtual void BeginPlay() override;

private:
	int32 AmmoInMag = 0;
	bool bReloading = false;
	float LastFireTime = -100.f;
	float ReloadStartTime = 0.f;
	FTimerHandle ReloadTimer;

	void FinishReload();
	AActor* SpawnShape(const TCHAR* MeshPath, const FTransform& Where, const FLinearColor& Color, float Seconds);
	void ReportScoreToStage(EUspsaScoreZone Zone);
};
