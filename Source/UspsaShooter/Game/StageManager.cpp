#include "Game/StageManager.h"
#include "Game/UspsaGameInstance.h"
#include "Game/UspsaGameMode.h"
#include "Audio/UspsaAudioManager.h"
#include "Targets/PaperTarget.h"
#include "Targets/SteelPopper.h"
#include "Enemy/GunmanEnemy.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	// True if the level already contains an actor of the given type, so we don't
	// spawn a duplicate (e.g. a second directional light, which makes the
	// renderer flip between "primary" lights and flicker the scene).
	template <typename TActor>
	bool WorldAlreadyHas(UWorld* World)
	{
		for (TActorIterator<TActor> It(World); It; ++It)
		{
			return true;
		}
		return false;
	}
}

AStageManager::AStageManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AStageManager::BuildStage(int32 InStageNumber)
{
	StageNumber = InStageNumber;
	Score = FStageScore();
	State = EStageState::Ready;
	ThreatsRemaining = 0;

	SpawnEnvironment();

	if (StageNumber <= 1)
	{
		StageTitle = TEXT("Stage 1: field course");
		SpawnStageOne();
	}
	else
	{
		StageTitle = TEXT("Stage 2: this one shoots back");
		SpawnStageTwo();
	}
}

// ---------------------------------------------------------------- environment

void AStageManager::SpawnEnvironment()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Ground: a big flat slab. Its top sits 2cm BELOW Z=0 on purpose — if the
	// level already has its own floor plane at Z=0, two coplanar surfaces would
	// Z-fight and shimmer ("flashing ground"). The small offset lets a level
	// floor win cleanly while ours still fills any area beyond it.
	SpawnProp(TEXT("/Engine/BasicShapes/Cube.Cube"),
		FVector(700.f, 0.f, -27.f), FVector(45.f, 45.f, 0.5f), /*bBlocking*/ true,
		FLinearColor(0.32f, 0.21f, 0.115f)); // packed dirt

	// Earth berms on all four sides, so the bay has an end the player can see.
	const FLinearColor Earth(0.13f, 0.07f, 0.032f);
	const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	SpawnProp(Cube, FVector(1900.f, 0.f, 130.f), FVector(1.f, 24.f, 3.2f), true, Earth);
	SpawnProp(Cube, FVector(-500.f, 0.f, 130.f), FVector(1.f, 24.f, 3.2f), true, Earth);
	SpawnProp(Cube, FVector(700.f, -1150.f, 130.f), FVector(25.f, 1.f, 3.2f), true, Earth);
	SpawnProp(Cube, FVector(700.f, 1150.f, 130.f), FVector(25.f, 1.f, 3.2f), true, Earth);

	// Sun, which also drives the sky atmosphere. Only if the level lacks one —
	// two directional lights "compete to be the single light" and flicker.
	if (!WorldAlreadyHas<ADirectionalLight>(World))
	{
		if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(
				ADirectionalLight::StaticClass(), FTransform::Identity))
		{
			if (UDirectionalLightComponent* LC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
			{
				LC->SetMobility(EComponentMobility::Movable);
				// Turned here and not when spawned, because the light comes with a tilt of its own.
				LC->SetWorldRotation(FRotator(-42.f, -35.f, 0.f));
				LC->SetIntensity(3.4f);
				LC->SetAtmosphereSunLight(true);
			}
			Props.Add(Sun);
		}
	}

	// A physical sky so the background isn't a black void; gives the scene a blue
	// sky and feeds the sky light below for ambient fill.
	if (!WorldAlreadyHas<ASkyAtmosphere>(World))
	{
		if (AActor* Atmo = World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass()))
		{
			Props.Add(Atmo);
		}

		// The renderer used in browsers and on phones only draws that sky on a dome.
		UStaticMesh* DomeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/EngineSky/SM_SkySphere.SM_SkySphere"));
		UMaterialInterface* DomeSky = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/M_SimpleSkyDome.M_SimpleSkyDome"));
		if (DomeMesh && DomeSky)
		{
			if (AStaticMeshActor* Dome = World->SpawnActor<AStaticMeshActor>())
			{
				UStaticMeshComponent* MeshComp = Dome->GetStaticMeshComponent();
				MeshComp->SetMobility(EComponentMobility::Movable);
				MeshComp->SetStaticMesh(DomeMesh);
				MeshComp->SetMaterial(0, DomeSky);
				MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				MeshComp->SetCastShadow(false);
				MeshComp->SetWorldScale3D(FVector(200000.f / DomeMesh->GetBounds().SphereRadius));
				Props.Add(Dome);
			}
		}
	}

	// Sky light with real-time capture → ambient from the sky, so shadows on the
	// cover/targets are lifted instead of near-black.
	if (!WorldAlreadyHas<ASkyLight>(World))
	{
		if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(ASkyLight::StaticClass()))
		{
			if (USkyLightComponent* SLC = Sky->GetLightComponent())
			{
				SLC->SetMobility(EComponentMobility::Movable);
				SLC->SourceType = SLS_CapturedScene;
				SLC->SetRealTimeCaptureEnabled(true);
				SLC->SetIntensity(1.9f);
				// Light bounced off the dirt, which warms the shaded side of everything.
				SLC->bLowerHemisphereIsBlack = true;
				SLC->SetLowerHemisphereColor(FLinearColor(0.55f, 0.42f, 0.28f));
			}
			Props.Add(Sky);
		}
	}
}

// ---------------------------------------------------------------- stage one

void AStageManager::SpawnStageOne()
{
	const FRotator Face(0.f, 180.f, 0.f); // broad face toward the shooter

	const FVector Papers[] = {
		FVector(650.f,  -300.f, 130.f),
		FVector(800.f,   300.f, 130.f),
		FVector(1000.f, -150.f, 130.f),
		FVector(1100.f,  200.f, 130.f),
		FVector(1300.f, -350.f, 130.f),
		FVector(1300.f,  350.f, 130.f),
	};
	for (const FVector& P : Papers)
	{
		SpawnTarget(APaperTarget::StaticClass(), P, Face, /*bNoShoot*/ false);
	}

	// A hostage / no-shoot crowding one of the paper targets.
	SpawnTarget(APaperTarget::StaticClass(), FVector(920.f, -60.f, 130.f), Face, /*bNoShoot*/ true);

	const FVector Steels[] = {
		FVector(900.f,    0.f, 55.f),
		FVector(1150.f, -128.f, 55.f), // seen between the no-shoot and the paper beside it
		FVector(1400.f, 100.f, 55.f),
	};
	for (const FVector& S : Steels)
	{
		SpawnTarget(ASteelPopper::StaticClass(), S, FRotator::ZeroRotator, /*bNoShoot*/ false);
	}
}

// ---------------------------------------------------------------- stage two

void AStageManager::SpawnStageTwo()
{
	const FRotator Face(0.f, 180.f, 0.f);

	// Cover blocks placed OFF the enemy's line to the start position, so the
	// gunman can engage as soon as the buzzer sounds while the player still
	// has cover to move to. (A block straight down the centerline used to mask
	// the player from the enemy, so he never got a shot.)
	const FLinearColor Plywood(0.32f, 0.18f, 0.074f);
	SpawnProp(TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(450.f, -380.f, 70.f), FVector(0.6f, 3.f, 1.4f), true, Plywood);
	SpawnProp(TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(700.f,  380.f, 70.f), FVector(0.6f, 3.f, 1.4f), true, Plywood);
	SpawnProp(TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(1000.f, -300.f, 70.f), FVector(0.6f, 3.f, 1.4f), true, Plywood);

	// A couple of paper targets and one popper still count as part of the stage.
	SpawnTarget(APaperTarget::StaticClass(), FVector(700.f, -320.f, 130.f), Face, false);
	SpawnTarget(APaperTarget::StaticClass(), FVector(720.f,  330.f, 130.f), Face, false);
	SpawnTarget(ASteelPopper::StaticClass(), FVector(880.f, -200.f, 55.f), FRotator::ZeroRotator, false);

	// The main event: an armed gunman who fights back.
	SpawnGunman(FVector(1150.f, 40.f, 92.f));
}

// ---------------------------------------------------------------- spawn helpers

AShootableTarget* AStageManager::SpawnTarget(TSubclassOf<AShootableTarget> Class, const FVector& Loc, const FRotator& Rot, bool bNoShoot)
{
	UWorld* World = GetWorld();
	if (!World || !Class)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AShootableTarget* Target = World->SpawnActor<AShootableTarget>(Class, Loc, Rot, Params);
	if (!Target)
	{
		return nullptr;
	}

	Target->SetNoShoot(bNoShoot);
	Targets.Add(Target);

	// A wooden post to hold up each paper target.
	if (Target->IsA<APaperTarget>())
	{
		SpawnProp(TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(Loc.X + 5.f, Loc.Y, Loc.Z / 2.f),
			FVector(0.05f, 0.05f, Loc.Z / 100.f), false, FLinearColor(0.07f, 0.04f, 0.02f));
	}

	// Only live threats count toward clearing the stage.
	if (!bNoShoot)
	{
		++ThreatsRemaining;
		Target->OnNeutralized.AddDynamic(this, &AStageManager::HandleTargetNeutralized);
	}
	return Target;
}

AGunmanEnemy* AStageManager::SpawnGunman(const FVector& Loc)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AGunmanEnemy* Enemy = World->SpawnActor<AGunmanEnemy>(
		AGunmanEnemy::StaticClass(), Loc, FRotator(0.f, 180.f, 0.f), Params);
	if (Enemy)
	{
		++ThreatsRemaining; // the gunman reports its own death via NotifyThreatDown()
		Props.Add(Enemy);
	}
	return Enemy;
}

AActor* AStageManager::SpawnProp(const TCHAR* MeshPath, const FVector& Loc, const FVector& Scale, bool bBlocking,
	const FLinearColor& Color)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AActor* Prop = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Loc));
	if (!Prop)
	{
		return nullptr;
	}

	UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(Prop, UStaticMeshComponent::StaticClass(), TEXT("Mesh"));
	MeshComp->SetMobility(EComponentMobility::Movable);
	Prop->SetRootComponent(MeshComp);
	MeshComp->RegisterComponent();

	if (UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, MeshPath))
	{
		MeshComp->SetStaticMesh(SM);
	}
	MeshComp->SetWorldScale3D(Scale);
	MeshComp->SetWorldLocation(Loc);

	// Tint via M_TargetColor so props read as a defined colour (lighter concrete /
	// floor) instead of dark default gray under ambient-only faces.
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_TargetColor.M_TargetColor")))
	{
		if (UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(0, Base))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}

	if (bBlocking)
	{
		MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComp->SetCollisionResponseToAllChannels(ECR_Block);
	}
	else
	{
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	Props.Add(Prop);
	return Prop;
}

// ---------------------------------------------------------------- run / score

static UUspsaAudioManager* GetAudioFrom(UObject* WorldContext)
{
	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(WorldContext)))
	{
		return GM->GetAudio();
	}
	return nullptr;
}

void AStageManager::StartStage()
{
	if (State == EStageState::Ready)
	{
		State = EStageState::Standby;
		GetWorldTimerManager().SetTimer(BuzzerTimer, this, &AStageManager::SoundBuzzer, FMath::FRandRange(1.2f, 2.8f), false);
	}
}

void AStageManager::SoundBuzzer()
{
	if (State == EStageState::Standby)
	{
		State = EStageState::Running;
		Score.TimeSeconds = 0.f;

		if (UUspsaAudioManager* Audio = GetAudioFrom(this))
		{
			Audio->PlaySfx(EUspsaSfx::Buzzer); // the beep that starts the timer
			Audio->StartMusic();
		}
	}
}

void AStageManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (State == EStageState::Running)
	{
		Score.TimeSeconds += DeltaSeconds;
	}
}

void AStageManager::RegisterScore(EUspsaScoreZone Zone)
{
	if (State == EStageState::Running)
	{
		Score.AddZone(Zone);
	}
}

void AStageManager::HandleTargetNeutralized(AShootableTarget* /*Target*/)
{
	NotifyThreatDown();
}

void AStageManager::NotifyThreatDown()
{
	if (UUspsaAudioManager* Audio = GetAudioFrom(this))
	{
		Audio->PlaySfx(EUspsaSfx::ThreatDown);
	}

	ThreatsRemaining = FMath::Max(0, ThreatsRemaining - 1);
	if (ThreatsRemaining == 0 && State == EStageState::Running)
	{
		EndStage(EStageState::Clear);
	}
}

void AStageManager::NotifyShooterDown()
{
	if (State == EStageState::Running)
	{
		EndStage(EStageState::Failed);
	}
}

bool AStageManager::IsReadyToMoveOn() const
{
	return (State == EStageState::Clear || State == EStageState::Failed) && GetWorld()->GetTimeSeconds() - EndedAt > 1.5f;
}

void AStageManager::EndStage(EStageState EndState)
{
	State = EndState;
	EndedAt = GetWorld()->GetTimeSeconds();

	if (UUspsaAudioManager* Audio = GetAudioFrom(this))
	{
		Audio->StopMusic();
		Audio->PlaySfx(EndState == EStageState::Clear ? EUspsaSfx::StageClear : EUspsaSfx::ShooterDown);
	}

	if (UUspsaGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance<UUspsaGameInstance>() : nullptr)
	{
		GI->bHasLastResult = true;
		GI->LastStageHitFactor = (EndState == EStageState::Clear) ? Score.HitFactor() : 0.f;
	}
}
