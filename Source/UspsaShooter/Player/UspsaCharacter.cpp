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
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

namespace
{
	// Where the revolver sits while aiming: the tops of its sights level with the eye.
	const FVector AimedLoc(22.f, 0.f, -3.034f);
	constexpr float AimTime = 0.14f; // seconds to bring the sights up
	constexpr float TapTime = 0.25f; // a shorter right click switches aiming on or off
}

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
	GunHammer  = AddGunPart(TEXT("GunHammer"),  Cube, FVector(-4.3f, 0.f, 1.8f),  FRotator(0.f, 0.f, 0.f),  FVector(0.022f, 0.016f, 0.022f));

	// The notch at the back that the front sight lines up in.
	AddGunPart(TEXT("GunRearSightL"),  Cube, FVector(-2.5f, -0.95f, 3.1f), FRotator(0.f, 0.f, 0.f), FVector(0.008f, 0.007f, 0.012f));
	AddGunPart(TEXT("GunRearSightR"),  Cube, FVector(-2.5f, 0.95f, 3.1f),  FRotator(0.f, 0.f, 0.f), FVector(0.008f, 0.007f, 0.012f));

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
	HipFieldOfView = Camera->FieldOfView;
	HipWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;

#ifdef __EMSCRIPTEN__
	// Unreal counts mouse movement in the canvas's own pixels, so a Retina screen would turn twice as fast.
	MouseScale = FMath::Max(1.f, (float)MAIN_THREAD_EM_ASM_DOUBLE({ return Number(Module["canvasScale"]) || 1; }));
#endif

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
		if (SM == GunGrip)         Col = FLinearColor(0.075f, 0.034f, 0.013f); // walnut grip
		else if (SM->GetFName() == TEXT("GunFrontSight")) Col = FLinearColor(1.f, 0.2f, 0.02f); // easy to see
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
	UpdateSights(DeltaSeconds);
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

void AUspsaCharacter::UpdateSights(float DeltaSeconds)
{
	const bool bUp = bAiming && !bDead && !(Weapon && Weapon->IsReloading());
	SightsAlpha = FMath::FInterpConstantTo(SightsAlpha, bUp ? 1.f : 0.f, DeltaSeconds, 1.f / AimTime);

	const float Sights = GetSights();
	const float HalfView = FMath::Tan(FMath::DegreesToRadians(HipFieldOfView * 0.5f)) / FMath::Lerp(1.f, AimZoom, Sights);
	// The engine slows the mouse to match the narrower view (bEnableFOVScaling).
	Camera->SetFieldOfView(2.f * FMath::RadiansToDegrees(FMath::Atan(HalfView)));
	GetCharacterMovement()->MaxWalkSpeed = HipWalkSpeed * FMath::Lerp(1.f, AimPace, Sights);
	if (Weapon)
	{
		Weapon->SpreadDegrees = HipSpread * (1.f - Sights);
	}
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

	// Recoil: a quick kick back and up that decays, less of it with a steady aim.
	const float Sights = GetSights();
	const FVector RecoilLoc(-3.5f * RecoilAlpha, 0.f, 0.f);
	const FRotator RecoilRot(FMath::Lerp(7.f, 3.f, Sights) * RecoilAlpha, 0.f, 0.f);

	WeaponRoot->SetRelativeLocation(FMath::Lerp(BaseWeaponLoc, AimedLoc, Sights) + ReloadLoc + RecoilLoc);
	WeaponRoot->SetRelativeRotation(BaseWeaponRot * (1.f - Sights) + ReloadRot + RecoilRot);
}

void AUspsaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis("MoveForward", this, &AUspsaCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &AUspsaCharacter::MoveRight);
	PlayerInputComponent->BindAxis("Turn", this, &AUspsaCharacter::Turn);
	PlayerInputComponent->BindAxis("LookUp", this, &AUspsaCharacter::LookUp);

	PlayerInputComponent->BindAction("Fire", IE_Pressed, this, &AUspsaCharacter::OnFirePressed);
	PlayerInputComponent->BindAction("Aim", IE_Pressed, this, &AUspsaCharacter::OnAimPressed);
	PlayerInputComponent->BindAction("Aim", IE_Released, this, &AUspsaCharacter::OnAimReleased);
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
	AddControllerYawInput(Value / MouseScale);
}

void AUspsaCharacter::LookUp(float Value)
{
	AddControllerPitchInput(Value / MouseScale);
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
	else if (Stage->IsReadyToMoveOn())
	{
		if (Stage->GetState() == EStageState::Clear)
		{
			GM->AdvanceStage();
		}
		else
		{
			GM->RestartCurrentStage();
		}
	}
}

void AUspsaCharacter::OnAimPressed()
{
	bWasAiming = bAiming;
	bAiming = true;
	AimPressedAt = GetWorld()->GetRealTimeSeconds();
}

void AUspsaCharacter::OnAimReleased()
{
	if (bWasAiming || GetWorld()->GetRealTimeSeconds() - AimPressedAt > TapTime)
	{
		bAiming = false;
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
