#include "Targets/SteelPopper.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"

ASteelPopper::ASteelPopper()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CylMesh.Object);
	}
	// A round plate on a stick: narrow and about 1.1m tall.
	Mesh->SetWorldScale3D(FVector(0.35f, 0.35f, 1.1f));
}

void ASteelPopper::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_TargetColor.M_TargetColor"));
	if (UMaterialInstanceDynamic* Paint = Mesh->CreateDynamicMaterialInstance(0, Base))
	{
		Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.13f, 0.17f, 0.22f)); // blued steel
	}
}

EUspsaScoreZone ASteelPopper::ResolveShot(const FHitResult& Hit)
{
	if (bNeutralized)
	{
		return EUspsaScoreZone::Steel;
	}

	// Knock it down and stop it absorbing further shots.
	bFalling = true;
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	MarkNeutralized();
	return EUspsaScoreZone::Steel;
}

void ASteelPopper::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bFalling && FallAngle < 90.f)
	{
		const float Step = 220.f * DeltaSeconds; // degrees/sec
		FallAngle = FMath::Min(90.f, FallAngle + Step);
		// Topple backwards around the base.
		FRotator NewRot = GetActorRotation();
		NewRot.Pitch = -FallAngle;
		SetActorRotation(NewRot);

		if (FallAngle >= 90.f)
		{
			SetActorTickEnabled(false);
		}
	}
}
