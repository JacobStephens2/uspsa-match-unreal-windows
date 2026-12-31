#include "UI/UspsaHUD.h"
#include "Game/UspsaGameMode.h"
#include "Game/StageManager.h"
#include "Player/UspsaCharacter.h"
#include "Weapons/WeaponComponent.h"
#include "UspsaTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "CanvasItem.h"
#include "Fonts/SlateFontInfo.h"
#include "Kismet/GameplayStatics.h"

void AUspsaHUD::DrawLineOfText(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bCentre)
{
	const FSlateFontInfo Font(GEngine->GetLargeFont(), FMath::RoundToInt(13.f * Scale * Unit));
	FCanvasTextItem Item(FVector2D(X, Y) * Unit, FText::FromString(Text), Font, Color);
	Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.7f), FVector2D(1.f, 1.f) * Unit);
	Item.bCentreX = bCentre;
	Canvas->DrawItem(Item);
}

void AUspsaHUD::DrawCrosshair()
{
	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;
	const float Gap = 5.f * Unit;
	const float Len = 12.f * Unit;
	const float Thick = 2.f * Unit;
	const FLinearColor C(0.1f, 1.f, 0.2f, 1.f);
	DrawLine(CX - Gap - Len, CY, CX - Gap, CY, C, Thick);
	DrawLine(CX + Gap, CY, CX + Gap + Len, CY, C, Thick);
	DrawLine(CX, CY - Gap - Len, CX, CY - Gap, C, Thick);
	DrawLine(CX, CY + Gap, CX, CY + Gap + Len, C, Thick);
}

void AUspsaHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}

	Unit = FMath::Max(0.5f, FMath::Min(Canvas->SizeX / 1280.f, Canvas->SizeY / 720.f));
	AUspsaCharacter* Shooter = Cast<AUspsaCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Shooter || Shooter->GetSights() < 0.5f) // the revolver's own sights take over from it
	{
		DrawCrosshair();
	}

	const FLinearColor White(1.f, 1.f, 1.f, 1.f);
	const FLinearColor Amber(1.f, 0.78f, 0.1f, 1.f);
	const FLinearColor Green(0.2f, 1.f, 0.3f, 1.f);
	const FLinearColor Red(1.f, 0.25f, 0.2f, 1.f);

	float W = Canvas->SizeX;
	float H = Canvas->SizeY;

	// --- Damage vignette: red screen-edge flash when recently hit. ---
	if (Shooter)
	{
		const float A = Shooter->GetHitFlashAlpha();
		if (A > 0.01f)
		{
			// Frames inside one another, so the red fades out toward the middle.
			const int32 Steps = 14;
			const float Th = H * 0.20f / Steps;
			for (int32 i = 0; i < Steps; ++i)
			{
				const float In = i * Th;
				const FLinearColor Flash(0.75f, 0.02f, 0.02f, A * 0.6f * FMath::Square(1.f - (float)i / Steps));
				DrawRect(Flash, In, In, W - 2.f * In, Th);                        // top
				DrawRect(Flash, In, H - In - Th, W - 2.f * In, Th);               // bottom
				DrawRect(Flash, In, In + Th, Th, H - 2.f * (In + Th));            // left
				DrawRect(Flash, W - In - Th, In + Th, Th, H - 2.f * (In + Th));   // right
			}
		}
	}

	AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this));
	AStageManager* Stage = GM ? GM->GetStageManager() : nullptr;
	if (!Stage)
	{
		return;
	}

	W /= Unit; // text is placed in 720-pixel-high units
	H /= Unit;

	// --- Stage banner (top-left) ---
	DrawLineOfText(Stage->GetStageTitle(), 24.f, 24.f, Amber, 1.1f);
	DrawLineOfText(FString::Printf(TEXT("To go: %d"), Stage->GetThreatsRemaining()), 24.f, 52.f, White, 1.f);

	// --- Big shot timer (top-center) ---
	const float T = Stage->GetElapsedTime();
	DrawLineOfText(FString::Printf(TEXT("%6.2f s"), T), W * 0.5f, 20.f, White, 2.f, true);

	// --- State prompt (center) ---
	const EStageState State = Stage->GetState();
	FString Prompt, NextStep;
	FLinearColor PromptColor = White;
	switch (State)
	{
	case EStageState::Ready:
		Prompt = TEXT("Click to start");
		if (Stage->GetStageNumber() <= 1)
		{
			NextStep = TEXT("N: go straight to stage 2, where a gunman shoots back");
		}
		PromptColor = Amber;
		break;
	case EStageState::Standby:
		Prompt = TEXT("Stand by");
		PromptColor = Amber;
		break;
	case EStageState::Running:
		Prompt = T < 0.8f ? TEXT("GO!") : TEXT("");
		break;
	case EStageState::Clear:
		Prompt = FString::Printf(TEXT("Stage clear. Hit factor %.2f"), Stage->GetScore().HitFactor());
		NextStep = Stage->GetStageNumber() <= 1
			? TEXT("Click: stage 2, where a gunman shoots back     R: shoot it again")
			: TEXT("Click: back to stage 1     R: shoot it again");
		PromptColor = Green;
		break;
	case EStageState::Failed:
		Prompt = TEXT("You were hit too many times");
		NextStep = TEXT("Click: try again     N: back to stage 1");
		PromptColor = Red;
		break;
	}
	if (!Prompt.IsEmpty())
	{
		DrawLineOfText(Prompt, W * 0.5f, H * 0.5f - 150.f, PromptColor, 2.6f, true);
		DrawLineOfText(NextStep, W * 0.5f, H * 0.5f - 95.f, White, 1.4f, true);
	}

	// --- Score breakdown (bottom-left) ---
	const FStageScore& S = Stage->GetScore();
	float Y = H - 150.f;
	DrawLineOfText(TEXT("Score"), 24.f, Y, Amber, 1.1f); Y += 24.f;
	DrawLineOfText(FString::Printf(TEXT("A:%d  C:%d  D:%d  Steel:%d"), S.Alphas, S.Charlies, S.Deltas, S.Steels), 24.f, Y, White); Y += 22.f;
	DrawLineOfText(FString::Printf(TEXT("Misses:%d   No-Shoots:%d"), S.Misses, S.NoShoots),
		24.f, Y, (S.Misses + S.NoShoots) > 0 ? Red : White); Y += 22.f;
	DrawLineOfText(FString::Printf(TEXT("Points: %d    Hit Factor: %.2f"), S.RawPoints(), S.HitFactor()), 24.f, Y, Green);

	// --- Ammo + health (bottom-right) ---
	if (Shooter)
	{
		float RY = H - 110.f;
		if (UWeaponComponent* Wpn = Shooter->GetWeapon())
		{
			const FString AmmoStr = Wpn->IsReloading()
				? TEXT("Reloading")
				: FString::Printf(TEXT("Ammo  %d / %d"), Wpn->GetAmmoInMag(), Wpn->GetMagSize());
			DrawLineOfText(AmmoStr, W - 240.f, RY, Wpn->IsReloading() ? Amber : White, 1.2f);
		}
		RY += 28.f;
		const float HP = Shooter->GetHealth();
		DrawLineOfText(FString::Printf(TEXT("Health  %.0f"), HP), W - 240.f, RY,
			HP > 50.f ? Green : (HP > 20.f ? Amber : Red), 1.2f);
	}

	// --- Controls hint (bottom-center, only before the buzzer) ---
	if (State == EStageState::Ready || State == EStageState::Standby)
	{
		DrawLineOfText(TEXT("WASD move     Mouse look     Click fire     Right click aim     R reload     Space jump     C crouch     Esc frees the mouse"),
			W * 0.5f, H - 34.f, White, 1.f, true);
	}
}
