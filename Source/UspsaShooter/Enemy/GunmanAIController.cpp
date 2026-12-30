#include "Enemy/GunmanAIController.h"
#include "Enemy/GunmanEnemy.h"
#include "Game/UspsaGameMode.h"
#include "Game/StageManager.h"
#include "UspsaTypes.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

AGunmanAIController::AGunmanAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	bSetControlRotationFromPawnOrientation = false; // Tick aims him; this would undo it every frame
}

bool AGunmanAIController::HasLineOfSight(APawn* Self, APawn* Target) const
{
	if (!Self || !Target)
	{
		return false;
	}

	FVector EyeLoc;
	FRotator EyeRot;
	Self->GetActorEyesViewPoint(EyeLoc, EyeRot);

	const FVector TargetLoc = Target->GetActorLocation() + FVector(0.f, 0.f, 40.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GunmanLOS), false, Self);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(
		Hit, EyeLoc, TargetLoc, ECC_Visibility, Params);

	// Clear if nothing blocked, or if the only thing we hit was the player.
	return !bBlocked || Hit.GetActor() == Target;
}

void AGunmanAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AGunmanEnemy* Enemy = Cast<AGunmanEnemy>(GetPawn());
	if (!Enemy || Enemy->IsDead())
	{
		return;
	}

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}

	// Is the stage live yet? He tracks the player even at "make ready", but only
	// maneuvers and opens fire once the buzzer has sounded (stage Running).
	bool bStageRunning = true;
	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		if (AStageManager* Stage = GM->GetStageManager())
		{
			bStageRunning = (Stage->GetState() == EStageState::Running);
		}
	}

	const FVector EnemyLoc = Enemy->GetActorLocation();
	const FVector PlayerLoc = Player->GetActorLocation();

	// --- Aim ALWAYS: smoothly rotate toward the player so he reads as alive. ---
	FVector EyeLoc;
	FRotator EyeRot;
	Enemy->GetActorEyesViewPoint(EyeLoc, EyeRot);
	const FRotator DesiredAim = (PlayerLoc + FVector(0.f, 0.f, 40.f) - EyeLoc).Rotation();
	Aim = FMath::RInterpTo(Aim, DesiredAim, DeltaSeconds, AimInterpSpeed);
	SetControlRotation(Aim);

	// Hold position and fire until the buzzer.
	if (!bStageRunning)
	{
		return;
	}

	// --- Movement: hold preferred range and strafe to be a moving target. ---
	const FVector ToPlayer = (PlayerLoc - EnemyLoc).GetSafeNormal2D();
	const float Dist = FVector::Dist2D(PlayerLoc, EnemyLoc);

	if (Dist > PreferredRange + RangeTolerance)
	{
		Enemy->AddMovementInput(ToPlayer, 1.f);            // close the gap
	}
	else if (Dist < PreferredRange - RangeTolerance)
	{
		Enemy->AddMovementInput(-ToPlayer, 1.f);           // back off
	}

	// Sinusoidal strafe (time-based so it needs no RNG).
	const float Time = GetWorld()->GetTimeSeconds();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, ToPlayer);
	const float StrafeDir = FMath::Sin(Time * 1.7f);
	Enemy->AddMovementInput(Right, StrafeDir * StrafeSpeed);

	// --- Fire: only with a clear shot and a roughly-on-target aim. ---
	const float AimError = FMath::Abs(FRotator::NormalizeAxis(DesiredAim.Yaw - Aim.Yaw));
	if (!HasLineOfSight(Enemy, Player))
	{
		SightTime = FMath::Min(SightTime, ReactionTime * 0.5f); // cover buys the player a moment
		return;
	}
	SightTime += DeltaSeconds;
	if (SightTime >= ReactionTime && AimError <= AimToleranceDeg)
	{
		Enemy->FireWeapon(); // weapon component gates the actual fire rate
	}
}
