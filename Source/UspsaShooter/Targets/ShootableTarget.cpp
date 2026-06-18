#include "Targets/ShootableTarget.h"
#include "Components/StaticMeshComponent.h"

AShootableTarget::AShootableTarget()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	// Block both visibility and the dedicated "Weapon" trace channel so the
	// hitscan line trace reliably reports an impact on this actor.
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Mesh->SetCollisionResponseToAllChannels(ECR_Block);
}

EUspsaScoreZone AShootableTarget::ResolveShot(const FHitResult& Hit)
{
	// Base implementation simply registers a neutralizing Alpha. Subclasses
	// override to score by zone and to require multiple hits.
	MarkNeutralized();
	return EUspsaScoreZone::Alpha;
}

void AShootableTarget::MarkNeutralized()
{
	if (bNeutralized)
	{
		return;
	}
	bNeutralized = true;
	OnNeutralized.Broadcast(this);
}
