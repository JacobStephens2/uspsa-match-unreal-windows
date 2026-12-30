#pragma once

#include "CoreMinimal.h"
#include "Targets/ShootableTarget.h"
#include "SteelPopper.generated.h"

/**
 * A steel popper / plate. A single hit anywhere scores Steel and knocks it
 * down (the mesh falls over and stops blocking shots).
 */
UCLASS()
class USPSASHOOTER_API ASteelPopper : public AShootableTarget
{
	GENERATED_BODY()

public:
	ASteelPopper();

	virtual EUspsaScoreZone ResolveShot(const FHitResult& Hit) override;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	bool bFalling = false;
	float FallAngle = 0.f;
};
