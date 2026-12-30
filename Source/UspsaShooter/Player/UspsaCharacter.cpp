#include "Player/UspsaCharacter.h"
#include "Weapons/WeaponComponent.h"
#include "Game/UspsaGameMode.h"
#include "Game/StageManager.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"

AUspsaCharacter::AUspsaCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 90.f);
	// Shots are traced on this channel, which a pawn's capsule lets through by default.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	// First-person camera at eye height, driven by the controller's rotation.
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	Camera->bUsePawnControlRotation = true;

	// The player capsule must block the weapon trace channel (ECC_Visibility) so
	// the gunman's hitscan actually connects (otherwise it passes through us).
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	// First-person revolver assembled from primitives. WeaponRoot is the unit-
	// scaled pivot the reload/recoil animation drives; parts hang off it (so a
	// non-uniform part scale never shears its siblings). Units below are cm.
	WeaponRoot = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponRoot"));
	WeaponRoot->SetupAttachment(Camera);
	// Lower-right hold, angled inward and tipped up so the cylinder + grip read
	// as a revolver (not just a barrel receding downrange). Uniform scale = no shear.
	WeaponRoot->SetRelativeLocation(FVector(17.f, 7.f, -6.5f));
	WeaponRoot->SetRelativeRotation(FRotator(5.f, -13.f, 0.f));
	WeaponRoot->SetRelativeScale3D(FVector(0.82f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Cube = CubeMesh.Succeeded() ? CubeMesh.Object : nullptr;
	UStaticMesh* Cyl = CylMesh.Succeeded() ? CylMesh.Object : nullptr;

	// Frame, then barrel + chamber (cylinders laid along the forward axis),
	// an angled grip, and a small hammer at the rear.
	GunFrame   = AddGunPart(TEXT("GunFrame"),   Cube, FVector(0.f, 0.f, 0.f),     FRotator(0.f, 0.f, 0.f),  FVector(0.10f, 0.028f, 0.05f));
	GunBarrel  = AddGunPart(TEXT("GunBarrel"),  Cyl,  FVector(7.0f, 0.f, 1.2f),   FRotator(90.f, 0.f, 0.f), FVector(0.016f, 0.016f, 0.09f));
	// Beefier, more forward cylinder so the revolver "bulge" reads clearly.
	GunChamber = AddGunPart(TEXT("GunChamber"), Cyl,  FVector(1.9f, 0.f, 0.4f),   FRotator(90.f, 0.f, 0.f), FVector(0.046f, 0.046f, 0.042f));
	GunGrip    = AddGunPart(TEXT("GunGrip"),    Cube, FVector(-3.2f, 0.f, -4.6f), FRotator(24.f, 0.f, 0.f), FVector(0.034f, 0.024f, 0.075f));
	GunHammer  = AddGunPart(TEXT("GunHammer"),  Cube, FVector(-4.3f, 0.f, 2.2f),  FRotator(0.f, 0.f, 0.f),  FVector(0.022f, 0.016f, 0.022f));

	// Detail: front sight, ejector rod under the barrel, trigger + trigger guard.
	AddGunPart(TEXT("GunFrontSight"),  Cube, FVector(11.0f, 0.f, 2.7f),  FRotator(0.f, 0.f, 0.f),  FVector(0.008f, 0.006f, 0.020f));
	AddGunPart(TEXT("GunEjector"),     Cyl,  FVector(5.5f, 0.f, -0.9f),  FRotator(90.f, 0.f, 0.f), FVector(0.010f, 0.010f, 0.070f));
	AddGunPart(TEXT("GunGuardFront"),  Cube, FVector(0.9f, 0.f, -2.4f),  FRotator(0.f, 0.f, 0.f),  FVector(0.006f, 0.010f, 0.032f));
	AddGunPart(TEXT("GunGuardBottom"), Cube, FVector(-0.3f, 0.f, -3.1f), FRotator(0.f, 0.f, 0.f),  FVector(0.026f, 0.010f, 0.006f));
	AddGunPart(TEXT("GunTrigger"),     Cube, FVector(0.3f, 0.f, -1.9f),  FRotator(0.f, 0.f, 0.f),  FVector(0.005f, 0.006f, 0.013f));

	Weapon = CreateDefaultSubobject<UWeaponComponent>(TEXT("Weapon"));
	// (UWeaponComponent defaults model the 8-shot revolver.)

	// Let the controller rotation drive yaw; movement faces input direction off.
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = 600.f;

	// Crouching.
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(50.f);
	GetCharacterMovement()->MaxWalkSpeedCrouched = 260.f;
}

UStaticMeshComponent* AUspsaCharacter::AddGunPart(FName Name, UStaticMesh* PartMesh,
	const FVector& Loc, const FRotator& Rot, const FVector& Scale)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	C->SetupAttachment(WeaponRoot);
	if (PartMesh)
	{
		C->SetStaticMesh(PartMesh);
	}
	C->SetRelativeLocationAndRotation(Loc, Rot);
	C->SetRelativeScale3D(Scale);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	return C;
}

void AUspsaCharacter::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;

	// Remember the gun's rest pose so the reload/recoil animation can return to it.
	if (WeaponRoot)
	{
		BaseWeaponLoc = WeaponRoot->GetRelativeLocation();
		BaseWeaponRot = WeaponRoot->GetRelativeRotation();
	}

	// Paint the revolver: gunmetal frame/barrel, brighter steel chamber/hammer,
	// brown grip. Uses M_TargetColor's "Color" parameter via dynamic instances.
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(
		nullptr, TEXT("/Game/Materials/M_TargetColor.M_TargetColor"));

	// Paint every revolver part: brown grip, brighter steel cylinder, gunmetal
	// for the rest (so the detail pieces added later are coloured too).
	TArray<USceneComponent*> Parts;
	if (WeaponRoot)
	{
		WeaponRoot->GetChildrenComponents(true, Parts);
	}
	for (USceneComponent* P : Parts)
	{
		UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(P);
		if (!SM)
		{
			continue;
		}
		FLinearColor Col(0.05f, 0.05f, 0.06f); // gunmetal
		if (SM == GunGrip)         Col = FLinearColor(0.22f, 0.11f, 0.04f); // walnut grip
		else if (SM == GunChamber) Col = FLinearColor(0.17f, 0.17f, 0.21f); // bright steel
		if (UMaterialInstanceDynamic* M = SM->CreateDynamicMaterialInstance(0, Base))
		{
			M->SetVectorParameterValue(TEXT("Color"), Col);
		}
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

	RecoilAlpha = FMath::FInterpTo(RecoilAlpha, 0.f, DeltaSeconds, 12.f);
	UpdateWeaponPose(DeltaSeconds);

	// Damage feedback decay + camera shake (positional jitter, which survives
	// bUsePawnControlRotation unlike a relative-rotation shake).
	HitFlashAlpha = FMath::FInterpTo(HitFlashAlpha, 0.f, DeltaSeconds, 2.5f);
	ShakeAlpha = FMath::FInterpTo(ShakeAlpha, 0.f, DeltaSeconds, 8.f);
	if (Camera)
	{
		FVector Off = FVector::ZeroVector;
		if (ShakeAlpha > 0.001f && GetWorld())
		{
			const float T = GetWorld()->GetTimeSeconds();
			const float Amp = 7.f * ShakeAlpha;
			Off = FVector(0.f, FMath::Sin(T * 90.f) * Amp, FMath::Cos(T * 73.f) * Amp);
		}
		Camera->SetRelativeLocation(FVector(0.f, 0.f, 70.f) + Off);
	}
}

void AUspsaCharacter::TriggerHitFeedback()
{
	HitFlashAlpha = 1.f;
	ShakeAlpha = 1.f;
}

void AUspsaCharacter::UpdateWeaponPose(float /*DeltaSeconds*/)
{
	if (!WeaponRoot || !Weapon)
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

	WeaponRoot->SetRelativeLocation(BaseWeaponLoc + ReloadLoc + RecoilLoc);
	WeaponRoot->SetRelativeRotation(BaseWeaponRot + ReloadRot + RecoilRot);
}

void AUspsaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis("MoveForward", this, &AUspsaCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &AUspsaCharacter::MoveRight);
	PlayerInputComponent->BindAxis("Turn", this, &AUspsaCharacter::Turn);
	PlayerInputComponent->BindAxis("LookUp", this, &AUspsaCharacter::LookUp);

	PlayerInputComponent->BindAction("Fire", IE_Pressed, this, &AUspsaCharacter::OnFirePressed);
	PlayerInputComponent->BindAction("Reload", IE_Pressed, this, &AUspsaCharacter::OnReload);
	PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
	PlayerInputComponent->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
	PlayerInputComponent->BindAction("Crouch", IE_Pressed, this, &AUspsaCharacter::OnCrouchPressed);
	PlayerInputComponent->BindAction("Crouch", IE_Released, this, &AUspsaCharacter::OnCrouchReleased);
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
	AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this));
	AStageManager* Stage = GM ? GM->GetStageManager() : nullptr;
	if (!Stage)
	{
		return;
	}
	if (Stage->GetState() == EStageState::Ready)
	{
		GM->StartStage(); // the first click makes ready
	}
	else if (Stage->GetState() == EStageState::Running && Weapon && !bDead && Weapon->Fire())
	{
		RecoilAlpha = 1.f;
	}
}

void AUspsaCharacter::OnReload()
{
	if (Weapon && !bDead)
	{
		Weapon->StartReload();
	}
}

void AUspsaCharacter::OnCrouchPressed()
{
	if (!bDead)
	{
		Crouch();
	}
}

void AUspsaCharacter::OnCrouchReleased()
{
	UnCrouch();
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

	// Visceral feedback: red screen-edge flash + camera shake.
	TriggerHitFeedback();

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

	GetCharacterMovement()->DisableMovement();

	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->NotifyShooterDown();
	}
}
