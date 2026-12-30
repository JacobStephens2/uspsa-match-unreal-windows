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

	// White with a red frame = no-shoot (USPSA convention), so it's obvious you must
	// NOT shoot it.
	if (bInNoShoot && DynMat && Zones.Num() == 2 && ZoneMats[0])
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.42f, 0.02f, 0.02f)); // red frame
		ZoneMats[0]->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.70f, 0.70f, 0.68f));
		Zones[0]->SetRelativeLocation(FVector(50.f, 0.f, 0.f));
		Zones[0]->SetRelativeScale3D(FVector(0.2f, 0.86f, 0.92f));
		Zones[1]->SetVisibility(false);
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
	// The printed zones match the ones ClassifyImpact scores.
	ZoneMats.Add(AddZone(Base, 60.f, 10.f, 0.66f, 0.80f));   // C
	ZoneMats.Add(AddZone(Base, 70.f, 8.75f, 0.33f, 0.675f)); // A
	PaintCard(false);
}

UMaterialInstanceDynamic* APaperTarget::AddZone(UMaterialInterface* Base, float Forward, float CenterZ, float Width, float Height)
{
	UStaticMeshComponent* Zone = NewObject<UStaticMeshComponent>(this);
	Zone->SetupAttachment(Mesh);
	Zone->SetStaticMesh(Mesh->GetStaticMesh());
	Zone->SetRelativeLocation(FVector(Forward - 10.f, 0.f, CenterZ));
	Zone->SetRelativeScale3D(FVector(0.2f, Width, Height));
	Zone->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the card takes the shots
	Zone->SetCastShadow(false);
	Zone->RegisterComponent();
	Zones.Add(Zone);
	return Zone->CreateDynamicMaterialInstance(0, Base);
}

void APaperTarget::PaintCard(bool bDone)
{
	const FLinearColor Card[] = { FLinearColor(0.60f, 0.41f, 0.18f), FLinearColor(0.45f, 0.26f, 0.10f), FLinearColor(0.26f, 0.13f, 0.05f) };
	const FLinearColor Done[] = { FLinearColor(0.06f, 0.34f, 0.10f), FLinearColor(0.04f, 0.26f, 0.07f), FLinearColor(0.02f, 0.19f, 0.05f) };
	const FLinearColor* Colors = bDone ? Done : Card;
	if (DynMat)
	{
		DynMat->SetVectorParameterValue(TEXT("Color"), Colors[0]);
	}
	for (int32 i = 0; i < ZoneMats.Num(); ++i)
	{
		if (ZoneMats[i])
		{
			ZoneMats[i]->SetVectorParameterValue(TEXT("Color"), Colors[i + 1]);
		}
	}
}

void APaperTarget::ApplyHitVisual()
{
	if (bNoShoot)
	{
		// Hitting a non-threat: flash it red as a penalty marker.
		if (ZoneMats.Num() > 0 && ZoneMats[0])
		{
			ZoneMats[0]->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.7f, 0.05f, 0.05f));
		}
		return;
	}

	// Green and tipped back once it has its two hits.
	if (ScoringHits >= RequiredHits)
	{
		PaintCard(true);
		SetActorRotation(InitialRot + FRotator(35.f, 0.f, 0.f));
	}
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
