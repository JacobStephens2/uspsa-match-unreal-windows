#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "UspsaCharacter.generated.h"

class UCameraComponent;
class UWeaponComponent;
class UStaticMeshComponent;

/**
 * First-person competitor pawn. Carries a hitscan pistol, takes damage (which
 * only matters once Stage 2's ranchero is shooting back), and aims exactly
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

private:
	float Health = 100.f;
	bool bDead = false;
	bool bWantsToFire = false;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void OnFirePressed();
	void OnFireReleased();
	void OnReload();

	void Die();

	// Build one piece of the revolver, parented to WeaponRoot.
	UStaticMeshComponent* AddGunPart(FName Name, class UStaticMesh* PartMesh,
		const FVector& Loc, const FRotator& Rot, const FVector& Scale);

	// Procedural weapon animation (the primitive gun has no skeleton).
	void UpdateWeaponPose(float DeltaSeconds);
	FVector BaseWeaponLoc = FVector::ZeroVector;
	FRotator BaseWeaponRot = FRotator::ZeroRotator;
	float RecoilAlpha = 0.f;
};
