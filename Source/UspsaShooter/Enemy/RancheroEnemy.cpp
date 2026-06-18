#include "Enemy/RancheroEnemy.h"
#include "Enemy/RancheroAIController.h"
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

UStaticMeshComponent* ARancheroEnemy::MakeShape(FName Name, const TCHAR* MeshPath)
{
	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Comp->SetupAttachment(GetCapsuleComponent());
	ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Finder(MeshPath);
	if (Finder.Succeeded())
	{
		Comp->SetStaticMesh(Finder.Get());
	}
	// Visual only; the capsule handles weapon-trace collision.
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Comp;
}

ARancheroEnemy::ARancheroEnemy()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 90.f);
	// The capsule is what the player's hitscan strikes.
	GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Block);

	// Torso.
	Body = MakeShape(TEXT("Body"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Body->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
	Body->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.2f));

	// Head.
	Head = MakeShape(TEXT("Head"), TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Head->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	Head->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.35f));

	// Wide-brim ranchero hat: a flat disc plus a short crown.
	HatBrim = MakeShape(TEXT("HatBrim"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	HatBrim->SetRelativeLocation(FVector(0.f, 0.f, 86.f));
	HatBrim->SetRelativeScale3D(FVector(0.7f, 0.7f, 0.03f));

	HatCrown = MakeShape(TEXT("HatCrown"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	HatCrown->SetRelativeLocation(FVector(0.f, 0.f, 94.f));
	HatCrown->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.18f));

	// His sidearm: a real threat now — accurate, fast, and hits hard.
	// It still does NOT score for the player.
	Weapon = CreateDefaultSubobject<UWeaponComponent>(TEXT("Weapon"));
	Weapon->bScoringWeapon = false;
	Weapon->Damage = 20.f;
	Weapon->SpreadDegrees = 2.0f;
	Weapon->TimeBetweenShots = 0.30f;
	Weapon->MagSize = 12;
	Weapon->ReloadTime = 1.4f;
	Weapon->bDrawTracer = true;

	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = 320.f;

	AIControllerClass = ARancheroAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void ARancheroEnemy::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;

	// Give the ranchero a readable palette: red serape, skin-tone head, brown hat.
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(
		nullptr, TEXT("/Game/Materials/M_TargetColor.M_TargetColor"));
	auto Paint = [&](UStaticMeshComponent* C, const FLinearColor& Col)
	{
		if (C)
		{
			if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0, Base))
			{
				M->SetVectorParameterValue(TEXT("Color"), Col);
			}
		}
	};
	Paint(Body,     FLinearColor(0.50f, 0.14f, 0.12f)); // red serape
	Paint(Head,     FLinearColor(0.72f, 0.52f, 0.38f)); // skin
	Paint(HatBrim,  FLinearColor(0.22f, 0.13f, 0.05f)); // brown hat
	Paint(HatCrown, FLinearColor(0.22f, 0.13f, 0.05f));
}

void ARancheroEnemy::GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	OutLocation = Head ? Head->GetComponentLocation() : GetActorLocation();
	OutRotation = GetControlRotation();
}

void ARancheroEnemy::FireWeapon()
{
	if (!bDead && Weapon)
	{
		Weapon->Fire();
	}
}

float ARancheroEnemy::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead)
	{
		return 0.f;
	}

	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	Health = FMath::Max(0.f, Health - DamageAmount);

	if (Health <= 0.f)
	{
		Die();
	}
	return Applied;
}

void ARancheroEnemy::Die()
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
	AddActorWorldRotation(FRotator(80.f, 0.f, 0.f));

	// Killing the ranchero neutralizes the Stage 2 threat and scores like steel.
	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		if (AStageManager* Stage = GM->GetStageManager())
		{
			Stage->RegisterScore(EUspsaScoreZone::Neutralized);
			Stage->NotifyThreatDown();
		}
	}
}
