#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "UspsaCharacter.generated.h"

class UCameraComponent;
class UWeaponComponent;
class UStaticMeshComponent;

/**
 * First-person competitor pawn. Carries a hitscan pistol, takes damage (which
 * only matters once Stage 2's gunman is shooting back), and aims exactly
 * where the camera looks.
 */
UCLASS()
class USPSASHOOTER_API AUspsaCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AUspsaCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// Trace from the camera along the control rotation, so shots go where you look.
	virtual void GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const override;

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "USPSA") float GetHealth() const { return Health; }
	UFUNCTION(BlueprintPure, Category = "USPSA") float GetMaxHealth() const { return MaxHealth; }
	UFUNCTION(BlueprintPure, Category = "USPSA") bool IsDead() const { return bDead; }
	UFUNCTION(BlueprintPure, Category = "USPSA") UWeaponComponent* GetWeapon() const { return Weapon; }

	/** 0..1 strength of the on-hit red screen flash (read by the HUD). */
	UFUNCTION(BlueprintPure, Category = "USPSA") float GetHitFlashAlpha() const { return HitFlashAlpha; }

	/** How far the revolver's sights are up: 0 at the hip, 1 at the eye. */
	UFUNCTION(BlueprintPure, Category = "USPSA") float GetSights() const { return FMath::SmoothStep(0.f, 1.f, SightsAlpha); }

	/** Kick off the damage feedback (red flash + camera shake). */
	void TriggerHitFeedback();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "USPSA")
	TObjectPtr<UCameraComponent> Camera;

	// First-person revolver, assembled from primitives under one root that the
	// reload/recoil animation drives.
	UPROPERTY(VisibleAnywhere, Category = "USPSA")
	TObjectPtr<USceneComponent> WeaponRoot;

	UPROPERTY(VisibleAnywhere, Category = "USPSA") TObjectPtr<UStaticMeshComponent> GunFrame;
	UPROPERTY(VisibleAnywhere, Category = "USPSA") TObjectPtr<UStaticMeshComponent> GunBarrel;
	UPROPERTY(VisibleAnywhere, Category = "USPSA") TObjectPtr<UStaticMeshComponent> GunChamber;
	UPROPERTY(VisibleAnywhere, Category = "USPSA") TObjectPtr<UStaticMeshComponent> GunGrip;
	UPROPERTY(VisibleAnywhere, Category = "USPSA") TObjectPtr<UStaticMeshComponent> GunHammer;

	UPROPERTY(VisibleAnywhere, Category = "USPSA")
	TObjectPtr<UWeaponComponent> Weapon;

	UPROPERTY(EditAnywhere, Category = "USPSA")
	float MaxHealth = 100.f;

	/** Degrees a shot can stray without the sights; none with them. */
	UPROPERTY(EditAnywhere, Category = "USPSA|Sights")
	float HipSpread = 0.4f;

	/** How much closer things look through the sights. */
	UPROPERTY(EditAnywhere, Category = "USPSA|Sights")
	float AimZoom = 1.35f;

	/** Walking speed while aiming, as a share of the usual one. */
	UPROPERTY(EditAnywhere, Category = "USPSA|Sights")
	float AimPace = 0.55f;

private:
	float Health = 100.f;
	bool bDead = false;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void OnFirePressed();
	void OnReload();
	void OnAimPressed();
	void OnAimReleased();
	void OnCrouchPressed();
	void OnCrouchReleased();

	void Die();

	// Build one piece of the revolver, parented to WeaponRoot.
	UStaticMeshComponent* AddGunPart(FName Name, class UStaticMesh* PartMesh,
		const FVector& Loc, const FRotator& Rot, const FVector& Scale);

	// Aiming down the sights. Hold the right button, or click it to switch aiming
	// on and off (a trackpad can't hold the right button and click the left one).
	void UpdateSights(float DeltaSeconds);
	bool bAiming = false;
	bool bWasAiming = false;
	float AimPressedAt = 0.f;
	float SightsAlpha = 0.f;
	float HipFieldOfView = 90.f;
	float HipWalkSpeed = 600.f;

	/** Mouse counts for each one the browser sent, which is 2 on a Retina screen. */
	float MouseScale = 1.f;

	// Procedural weapon animation (the primitive gun has no skeleton).
	void UpdateWeaponPose(float DeltaSeconds);
	FVector BaseWeaponLoc = FVector::ZeroVector;
	FRotator BaseWeaponRot = FRotator::ZeroRotator;
	float RecoilAlpha = 0.f;

	float HitFlashAlpha = 0.f; // red screen-edge flash, drawn by the HUD
	float ShakeAlpha = 0.f;    // camera-shake impulse on taking a hit
};
