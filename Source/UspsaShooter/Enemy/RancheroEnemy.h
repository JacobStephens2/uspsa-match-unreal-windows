#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RancheroEnemy.generated.h"

class UWeaponComponent;
class UStaticMeshComponent;

/**
 * The Stage 2 antagonist: a hostile ranchero who returns fire. Assembled from
 * engine basic shapes (body, head, and a wide-brim hat) so it reads as a
 * rancher without any imported art. Killing it neutralizes the threat and
 * scores like steel.
 */
UCLASS()
class USPSASHOOTER_API ARancheroEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	ARancheroEnemy();

	// Aim from the head along the controller rotation (set by the AI to face the player).
	virtual void GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const override;

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	/** Pull the trigger once (called by the AI controller on its firing cadence). */
	void FireWeapon();

	UFUNCTION(BlueprintPure, Category = "USPSA") bool IsDead() const { return bDead; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Ranchero") TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Ranchero") TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(VisibleAnywhere, Category = "Ranchero") TObjectPtr<UStaticMeshComponent> HatBrim;
	UPROPERTY(VisibleAnywhere, Category = "Ranchero") TObjectPtr<UStaticMeshComponent> HatCrown;

	UPROPERTY(VisibleAnywhere, Category = "Ranchero") TObjectPtr<UWeaponComponent> Weapon;

	UPROPERTY(EditAnywhere, Category = "Ranchero") float MaxHealth = 140.f;

private:
	float Health = 140.f;
	bool bDead = false;

	void Die();
	UStaticMeshComponent* MakeShape(FName Name, const TCHAR* MeshPath);
};
