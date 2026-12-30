#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GunmanEnemy.generated.h"

class UWeaponComponent;
class UStaticMeshComponent;

/**
 * The Stage 2 antagonist: a gunman who returns fire, assembled from engine
 * basic shapes. Putting him down neutralizes the threat and scores like steel.
 */
UCLASS()
class USPSASHOOTER_API AGunmanEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	AGunmanEnemy();

	// Aim from the head along the controller rotation (set by the AI to face the player).
	virtual void GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const override;

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	/** Pull the trigger once (called by the AI controller on its firing cadence). */
	void FireWeapon();

	UFUNCTION(BlueprintPure, Category = "USPSA") bool IsDead() const { return bDead; }

protected:
	virtual void BeginPlay() override;

	/** Everything he is made of; the torso comes first. */
	UPROPERTY(VisibleAnywhere, Category = "Gunman") TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY(VisibleAnywhere, Category = "Gunman") TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category = "Gunman") TObjectPtr<UWeaponComponent> Weapon;

	UPROPERTY(EditAnywhere, Category = "Gunman") float MaxHealth = 100.f; // three hits

private:
	float Health = 140.f;
	bool bDead = false;

	TArray<FLinearColor> PartColors;
	FTimerHandle FlinchTimer;

	void Die();
	void PaintPart(int32 Index, const FLinearColor& Color);
	void EndFlinch();

	/** Add one shape. Size is in cm; Loc is from the middle of the capsule, 90 cm up, facing +X. */
	UStaticMeshComponent* AddPart(const TCHAR* Name, UStaticMesh* Shape, const FVector& Loc, const FVector& SizeCm, const FLinearColor& Color);
};
