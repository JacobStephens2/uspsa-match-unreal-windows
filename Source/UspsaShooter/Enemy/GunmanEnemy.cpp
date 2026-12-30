#include "Enemy/GunmanEnemy.h"
#include "Enemy/GunmanAIController.h"
#include "Weapons/WeaponComponent.h"
#include "Game/UspsaGameMode.h"
#include "Game/StageManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

UStaticMeshComponent* AGunmanEnemy::AddPart(const TCHAR* Name, UStaticMesh* Shape, const FVector& Loc, const FVector& SizeCm, const FLinearColor& Color)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(GetCapsuleComponent());
	Part->SetStaticMesh(Shape);
	Part->SetRelativeLocation(Loc);
	Part->SetRelativeScale3D(SizeCm / 100.f); // the basic shapes are 100 cm across
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the capsule handles weapon traces
	Parts.Add(Part);
	PartColors.Add(Color);
	return Part;
}

AGunmanEnemy::AGunmanEnemy()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 90.f);
	// The capsule is what the player's hitscan strikes.
	GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Block);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cube = CubeMesh.Object;
	UStaticMesh* Sphere = SphereMesh.Object;

	const FLinearColor Jacket(0.024f, 0.030f, 0.040f), Trousers(0.074f, 0.064f, 0.051f), Navy(0.010f, 0.020f, 0.064f);
	const FLinearColor Dark(0.007f, 0.007f, 0.008f), Skin(0.51f, 0.27f, 0.155f), Zip(0.32f, 0.32f, 0.34f);

	AddPart(TEXT("Torso"), Cube, FVector(0.f, 0.f, 12.f), FVector(32.f, 52.f, 72.f), Jacket);
	Head = AddPart(TEXT("Head"), Sphere, FVector(0.f, 0.f, 66.f), FVector(32.f, 32.f, 34.f), Skin);
	AddPart(TEXT("Cap"), Sphere, FVector(-1.f, 0.f, 74.f), FVector(35.f, 35.f, 26.f), Navy);
	AddPart(TEXT("CapBill"), Cube, FVector(22.f, 0.f, 73.f), FVector(18.f, 24.f, 2.f), Navy);
	AddPart(TEXT("Collar"), Cube, FVector(-1.f, 0.f, 51.f), FVector(28.f, 32.f, 10.f), Jacket);
	AddPart(TEXT("Zip"), Cube, FVector(16.5f, 0.f, 15.f), FVector(1.f, 2.f, 62.f), Zip);
	AddPart(TEXT("Belt"), Cube, FVector(0.f, 0.f, -24.f), FVector(33.f, 53.f, 7.f), Dark);
	AddPart(TEXT("LegL"), Cube, FVector(0.f, -13.f, -57.f), FVector(22.f, 18.f, 66.f), Trousers);
	AddPart(TEXT("LegR"), Cube, FVector(0.f, 13.f, -57.f), FVector(22.f, 18.f, 66.f), Trousers);
	AddPart(TEXT("BootL"), Cube, FVector(3.f, -13.f, -84.f), FVector(30.f, 20.f, 12.f), Dark);
	AddPart(TEXT("BootR"), Cube, FVector(3.f, 13.f, -84.f), FVector(30.f, 20.f, 12.f), Dark);
	AddPart(TEXT("ArmL"), Cube, FVector(0.f, -33.f, 16.f), FVector(18.f, 14.f, 56.f), Jacket);
	AddPart(TEXT("ArmR"), Cube, FVector(16.f, 31.f, 26.f), FVector(46.f, 14.f, 18.f), Jacket);
	AddPart(TEXT("Hand"), Cube, FVector(42.f, 31.f, 26.f), FVector(10.f, 10.f, 12.f), Skin);
	AddPart(TEXT("Pistol"), Cube, FVector(47.f, 31.f, 31.f), FVector(24.f, 5.f, 6.f), Dark);

	// His sidearm: a real threat now — accurate, fast, and hits hard.
	// It still does NOT score for the player.
	Weapon = CreateDefaultSubobject<UWeaponComponent>(TEXT("Weapon"));
	Weapon->bScoringWeapon = false;
	Weapon->Damage = 16.f;
	Weapon->SpreadDegrees = 5.0f;
	Weapon->TimeBetweenShots = 0.80f;
	Weapon->MagSize = 12;
	Weapon->ReloadTime = 1.4f;
	Weapon->bDrawTracer = true;
	Weapon->MuzzleOffset = FVector(60.f, 31.f, 31.f);

	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = 320.f;

	AIControllerClass = AGunmanAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AGunmanEnemy::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;

	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		PaintPart(i, PartColors[i]);
	}
}

void AGunmanEnemy::PaintPart(int32 Index, const FLinearColor& Color)
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_TargetColor.M_TargetColor"));
	UMaterialInstanceDynamic* Paint = Cast<UMaterialInstanceDynamic>(Parts[Index]->GetMaterial(0));
	if (!Paint)
	{
		Paint = Parts[Index]->CreateDynamicMaterialInstance(0, Base);
	}
	if (Paint)
	{
		Paint->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void AGunmanEnemy::EndFlinch()
{
	PaintPart(0, PartColors[0]);
}

void AGunmanEnemy::GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	OutLocation = Head ? Head->GetComponentLocation() : GetActorLocation();
	OutRotation = GetControlRotation();
}

void AGunmanEnemy::FireWeapon()
{
	if (!bDead && Weapon)
	{
		Weapon->Fire();
	}
}

float AGunmanEnemy::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead)
	{
		return 0.f;
	}

	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	Health = FMath::Max(0.f, Health - DamageAmount);

	// Show the hit: his jacket flashes red.
	PaintPart(0, FLinearColor(0.85f, 0.03f, 0.02f));
	GetWorldTimerManager().SetTimer(FlinchTimer, this, &AGunmanEnemy::EndFlinch, 0.1f, false);

	if (Health <= 0.f)
	{
		Die();
	}
	return Applied;
}

void AGunmanEnemy::Die()
{
	if (bDead)
	{
		return;
	}
	bDead = true;

	// Stop fighting and fall over.
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (AController* C = GetController())
	{
		C->UnPossess();
	}
	AddActorLocalRotation(FRotator(86.f, 0.f, 0.f)); // onto his back
	AddActorWorldOffset(FVector(0.f, 0.f, -72.f));   // which is 16 cm behind his middle

	// Killing the gunman neutralizes the Stage 2 threat and scores like steel.
	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		if (AStageManager* Stage = GM->GetStageManager())
		{
			Stage->RegisterScore(EUspsaScoreZone::Neutralized);
			Stage->NotifyThreatDown();
		}
	}
}
