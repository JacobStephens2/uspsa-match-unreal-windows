#include "Weapons/WeaponComponent.h"
#include "Targets/ShootableTarget.h"
#include "Game/UspsaGameMode.h"
#include "Game/StageManager.h"
#include "Audio/UspsaAudioManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

UWeaponComponent::UWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWeaponComponent::BeginPlay()
{
	Super::BeginPlay();
	AmmoInMag = MagSize;
}

bool UWeaponComponent::Fire()
{
	UWorld* World = GetWorld();
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!World || !OwnerPawn)
	{
		return false;
	}

	const float Now = World->GetTimeSeconds();
	if (bReloading || Now - LastFireTime < TimeBetweenShots)
	{
		return false;
	}

	if (AmmoInMag <= 0)
	{
		StartReload();
		return false;
	}

	LastFireTime = Now;
	--AmmoInMag;

	// Muzzle report.
	AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this));
	UUspsaAudioManager* AudioMgr = GM ? GM->GetAudio() : nullptr;
	if (AudioMgr)
	{
		AudioMgr->PlaySfx(bScoringWeapon ? EUspsaSfx::PlayerShot : EUspsaSfx::EnemyShot);
	}

	// Aim from the pawn's eyes along its view/control rotation.
	FVector ViewLoc;
	FRotator ViewRot;
	OwnerPawn->GetActorEyesViewPoint(ViewLoc, ViewRot);

	FVector ShotDir = ViewRot.Vector();
	if (SpreadDegrees > 0.f)
	{
		const float Cone = FMath::DegreesToRadians(SpreadDegrees);
		ShotDir = FMath::VRandCone(ShotDir, Cone);
	}

	const FVector Start = ViewLoc;
	const FVector End = Start + ShotDir * Range;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponTrace), true, OwnerPawn);
	Params.bReturnPhysicalMaterial = false;

	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

	if (bDrawTracer)
	{
		const FVector Muzzle = OwnerPawn->GetActorTransform().TransformPositionNoScale(MuzzleOffset);
		const FVector Streak = (bHit ? Hit.ImpactPoint : End) - Muzzle;
		SpawnShape(TEXT("/Engine/BasicShapes/Cube.Cube"),
			FTransform(Streak.Rotation(), Muzzle + Streak * 0.5f, FVector(Streak.Size() / 100.f, 0.02f, 0.02f)),
			FLinearColor(1.f, 0.7f, 0.15f), 0.07f);
	}
	if (bHit && bScoringWeapon && !Cast<APawn>(Hit.GetActor()))
	{
		// A bullet hole that stays with whatever it hit.
		if (AActor* Hole = SpawnShape(TEXT("/Engine/BasicShapes/Sphere.Sphere"),
				FTransform(FRotator::ZeroRotator, Hit.ImpactPoint, FVector(0.035f)), FLinearColor(0.004f, 0.004f, 0.004f), 20.f))
		{
			Hole->AttachToComponent(Hit.GetComponent(), FAttachmentTransformRules::KeepWorldTransform);
		}
	}

	if (bHit && Hit.GetActor())
	{
		AActor* HitActor = Hit.GetActor();

		if (AShootableTarget* Target = Cast<AShootableTarget>(HitActor))
		{
			// Only the competitor's scoring weapon can score/neutralize targets;
			// the gunman's rounds just stop in the cardboard.
			if (bScoringWeapon)
			{
				const EUspsaScoreZone Zone = Target->ResolveShot(Hit);
				ReportScoreToStage(Zone);
				if (AudioMgr)
				{
					const bool bSteel = (Zone == EUspsaScoreZone::Steel || Zone == EUspsaScoreZone::Neutralized);
					AudioMgr->PlaySfx(bSteel ? EUspsaSfx::SteelHit : EUspsaSfx::PaperHit);
				}
			}
		}
		else if (Cast<APawn>(HitActor))
		{
			// A live combatant (the gunman, or the player taking return fire).
			// Damage is scored via the victim's death, not here.
			AController* InstigatorController = OwnerPawn->GetController();
			UGameplayStatics::ApplyPointDamage(
				HitActor, Damage, ShotDir, Hit,
				InstigatorController, OwnerPawn, UDamageType::StaticClass());
		}
		else if (bScoringWeapon)
		{
			// Round struck scenery / berm: a mike (miss) for the shooter.
			ReportScoreToStage(EUspsaScoreZone::Miss);
		}
	}
	else if (bScoringWeapon)
	{
		// Round went downrange into nothing: also a mike.
		ReportScoreToStage(EUspsaScoreZone::Miss);
	}

	return true;
}

AActor* UWeaponComponent::SpawnShape(const TCHAR* MeshPath, const FTransform& Where, const FLinearColor& Color, float Seconds)
{
	AActor* Shape = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), Where);
	if (!Shape)
	{
		return nullptr;
	}
	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Shape);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, MeshPath));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Shape->SetRootComponent(Mesh);
	Mesh->RegisterComponent();
	Shape->SetActorTransform(Where);
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_TargetColor.M_TargetColor"));
	if (UMaterialInstanceDynamic* Paint = Mesh->CreateDynamicMaterialInstance(0, Base))
	{
		Paint->SetVectorParameterValue(TEXT("Color"), Color);
	}
	Shape->SetLifeSpan(Seconds);
	return Shape;
}

void UWeaponComponent::StartReload()
{
	if (bReloading || AmmoInMag == MagSize)
	{
		return;
	}
	bReloading = true;
	ReloadStartTime = GetWorld()->GetTimeSeconds();
	GetWorld()->GetTimerManager().SetTimer(
		ReloadTimer, this, &UWeaponComponent::FinishReload, ReloadTime, false);
}

float UWeaponComponent::GetReloadProgress() const
{
	if (!bReloading || ReloadTime <= 0.f || !GetWorld())
	{
		return 0.f;
	}
	const float Elapsed = GetWorld()->GetTimeSeconds() - ReloadStartTime;
	return FMath::Clamp(Elapsed / ReloadTime, 0.f, 1.f);
}

void UWeaponComponent::FinishReload()
{
	AmmoInMag = MagSize;
	bReloading = false;
}

void UWeaponComponent::ReportScoreToStage(EUspsaScoreZone Zone)
{
	if (!bScoringWeapon)
	{
		return;
	}
	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		if (AStageManager* Stage = GM->GetStageManager())
		{
			Stage->RegisterScore(Zone);
		}
	}
}
