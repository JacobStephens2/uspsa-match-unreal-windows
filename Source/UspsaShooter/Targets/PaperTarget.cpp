#include "Targets/PaperTarget.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

APaperTarget::APaperTarget()
{
	// A thin, person-sized cardboard slab. The engine cube is 100uu; scale it
	// to roughly 0.45m wide x 0.75m tall x 0.04m thick.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
	Mesh->SetWorldScale3D(FVector(0.04f, 0.45f, 0.75f));
}

void APaperTarget::SetNoShoot(bool bInNoShoot)
{
	Super::SetNoShoot(bInNoShoot);

	// White = no-shoot / non-threat (USPSA convention), so it's obvious you must
	// NOT shoot it. Uses the M_TargetColor "Color" param set up in BeginPlay.
	if (bInNoShoot && DynMat)
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.95f, 0.95f));
	}
}

void APaperTarget::BeginPlay()
{
	Super::BeginPlay();
	InitialRot = GetActorRotation();

	// Tint via a dynamic instance of M_TargetColor (a material with a "Color"
	// vector parameter, authored once via Python). Tan cardboard to start.
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(
		nullptr, TEXT("/Game/Materials/M_TargetColor.M_TargetColor"));
	if (Mesh)
	{
		DynMat = Mesh->CreateDynamicMaterialInstance(0, Base);
	}
	if (DynMat)
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.78f, 0.62f, 0.38f));
	}
}

void APaperTarget::ApplyHitVisual()
{
	if (bNoShoot)
	{
		// Hitting a non-threat: flash it red as a penalty marker.
		if (DynMat)
		{
			DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.9f, 0.05f, 0.05f));
		}
		return;
	}

	// Amber after the first hit, green once neutralized (two hits).
	if (DynMat)
	{
		const bool bDown = (ScoringHits >= RequiredHits);
		DynMat->SetVectorParameterValue(TEXT("Color"),
			bDown ? FLinearColor(0.1f, 0.85f, 0.2f) : FLinearColor(1.f, 0.72f, 0.08f));
	}

	// Lean the target progressively — half-lean after one hit, laid back when
	// neutralized — so it reads clearly even if the material has no color param.
	const float Frac = FMath::Clamp((float)ScoringHits / FMath::Max(1, RequiredHits), 0.f, 1.f);
	SetActorRotation(InitialRot + FRotator(Frac * 80.f, 0.f, 0.f));
}

EUspsaScoreZone APaperTarget::ClassifyImpact(const FVector& WorldImpact) const
{
	// Bring the impact into the target's local frame (engine cube spans +/-50uu
	// per axis before scaling). Y is the face width, Z is the face height.
	const FVector Local = GetActorTransform().InverseTransformPosition(WorldImpact);
	const float NY = FMath::Abs(Local.Y) / 50.f; // 0 at center, 1 at edge
	const float NZ = Local.Z / 50.f;             // -1 bottom, +1 top

	// A-zone: central column, upper body + head region.
	if (NY <= 0.33f && NZ >= -0.5f && NZ <= 0.85f)
	{
		return EUspsaScoreZone::Alpha;
	}
	// C-zone: the wider thoracic band.
	if (NY <= 0.66f && NZ >= -0.6f)
	{
		return EUspsaScoreZone::Charlie;
	}
	// Anything else still on the cardboard is a Delta.
	return EUspsaScoreZone::Delta;
}

EUspsaScoreZone APaperTarget::ResolveShot(const FHitResult& Hit)
{
	if (bNoShoot)
	{
		// A round into a non-threat is always a penalty; it is never cleared.
		ApplyHitVisual();
		return EUspsaScoreZone::NoShoot;
	}

	const EUspsaScoreZone Zone = ClassifyImpact(Hit.ImpactPoint);

	++ScoringHits;
	if (ScoringHits >= RequiredHits)
	{
		MarkNeutralized();
	}
	ApplyHitVisual();

	return Zone;
}
