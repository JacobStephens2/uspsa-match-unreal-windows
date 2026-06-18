#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "UspsaHUD.generated.h"

/**
 * Code-only Canvas HUD: crosshair, the shot timer, live score breakdown,
 * hit factor, ammo, health, and the stage prompts. No UMG assets required.
 */
UCLASS()
class USPSASHOOTER_API AUspsaHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawCrosshair();
	void DrawLineOfText(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale = 1.f);
};
