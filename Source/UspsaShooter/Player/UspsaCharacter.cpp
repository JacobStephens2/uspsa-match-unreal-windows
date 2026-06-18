#include "Player/UspsaCharacter.h"
#include "Weapons/WeaponComponent.h"
#include "Game/UspsaGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"

AUspsaCharacter::AUspsaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 90.f);

	// First-person camera at eye height, driven by the controller's rotation.
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	Camera->bUsePawnControlRotation = true;

	// A simple visible "pistol" block so there is something on screen.
	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(Camera);
	WeaponMesh->SetRelativeLocation(FVector(30.f, 12.f, -12.f));
	WeaponMesh->SetRelativeScale3D(FVector(0.18f, 0.06f, 0.12f));
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->CastShadow = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		WeaponMesh->SetStaticMesh(CubeMesh.Object);
	}

	Weapon = CreateDefaultSubobject<UWeaponComponent>(TEXT("Weapon"));
	// Tack-driving competition pistol: no spread, scores on targets.
	// (Defaults in UWeaponComponent already suit the player.)

	// Let the controller rotation drive yaw; movement faces input direction off.
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = 600.f;
}

void AUspsaCharacter::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;

	// Remember the gun's rest pose so the reload/recoil animation can return to it.
	if (WeaponMesh)
	{
		BaseWeaponLoc = WeaponMesh->GetRelativeLocation();
		BaseWeaponRot = WeaponMesh->GetRelativeRotation();
	}
}

void AUspsaCharacter::GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	if (Camera)
	{
		OutLocation = Camera->GetComponentLocation();
	}
	else
	{
		OutLocation = GetActorLocation();
	}
	OutRotation = GetControlRotation();
}

void AUspsaCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bWantsToFire && Weapon && !bDead)
	{
		if (Weapon->Fire()) // component enforces the fire-rate cooldown
		{
			RecoilAlpha = 1.f;
		}
	}

	RecoilAlpha = FMath::FInterpTo(RecoilAlpha, 0.f, DeltaSeconds, 12.f);
	UpdateWeaponPose(DeltaSeconds);
}

void AUspsaCharacter::UpdateWeaponPose(float /*DeltaSeconds*/)
{
	if (!WeaponMesh || !Weapon)
	{
		return;
	}

	// Reload: dip the muzzle and roll the gun as if swinging the cylinder out,
	// peaking at the midpoint of the reload and returning to rest by the end.
	const float P = Weapon->GetReloadProgress();
	const float Swing = FMath::Sin(P * PI); // 0 -> 1 -> 0 across the reload

	const FVector ReloadLoc(-4.f * Swing, 2.f * Swing, -9.f * Swing);
	const FRotator ReloadRot(-22.f * Swing, 0.f, 60.f * Swing); // Pitch dips, Roll swings cylinder

	// Recoil: a quick kick back and up that decays.
	const FVector RecoilLoc(-3.5f * RecoilAlpha, 0.f, 0.f);
	const FRotator RecoilRot(-7.f * RecoilAlpha, 0.f, 0.f);

	WeaponMesh->SetRelativeLocation(BaseWeaponLoc + ReloadLoc + RecoilLoc);
	WeaponMesh->SetRelativeRotation(BaseWeaponRot + ReloadRot + RecoilRot);
}

void AUspsaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis("MoveForward", this, &AUspsaCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &AUspsaCharacter::MoveRight);
	PlayerInputComponent->BindAxis("Turn", this, &AUspsaCharacter::Turn);
	PlayerInputComponent->BindAxis("LookUp", this, &AUspsaCharacter::LookUp);

	PlayerInputComponent->BindAction("Fire", IE_Pressed, this, &AUspsaCharacter::OnFirePressed);
	PlayerInputComponent->BindAction("Fire", IE_Released, this, &AUspsaCharacter::OnFireReleased);
	PlayerInputComponent->BindAction("Reload", IE_Pressed, this, &AUspsaCharacter::OnReload);
	PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
	PlayerInputComponent->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
}

void AUspsaCharacter::MoveForward(float Value)
{
	if (!bDead && Value != 0.f)
	{
		AddMovementInput(GetActorForwardVector(), Value);
	}
}

void AUspsaCharacter::MoveRight(float Value)
{
	if (!bDead && Value != 0.f)
	{
		AddMovementInput(GetActorRightVector(), Value);
	}
}

void AUspsaCharacter::Turn(float Value)
{
	AddControllerYawInput(Value);
}

void AUspsaCharacter::LookUp(float Value)
{
	AddControllerPitchInput(Value);
}

void AUspsaCharacter::OnFirePressed()
{
	bWantsToFire = true;
	if (Weapon && !bDead && Weapon->Fire())
	{
		RecoilAlpha = 1.f;
	}
}

void AUspsaCharacter::OnFireReleased()
{
	bWantsToFire = false;
}

void AUspsaCharacter::OnReload()
{
	if (Weapon && !bDead)
	{
		Weapon->StartReload();
	}
}

float AUspsaCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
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

void AUspsaCharacter::Die()
{
	if (bDead)
	{
		return;
	}
	bDead = true;
	bWantsToFire = false;

	GetCharacterMovement()->DisableMovement();

	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->NotifyShooterDown();
	}
}
