#include "UI/UspsaHUD.h"
#include "Game/UspsaGameMode.h"
#include "Game/StageManager.h"
#include "Player/UspsaCharacter.h"
#include "Weapons/WeaponComponent.h"
#include "UspsaTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"

void AUspsaHUD::DrawLineOfText(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale)
{
	UFont* Font = GEngine ? GEngine->GetLargeFont() : nullptr;
	if (Font)
	{
		DrawText(Text, Color, X, Y, Font, Scale, false);
	}
}

void AUspsaHUD::DrawCrosshair()
{
	if (!Canvas)
	{
		return;
	}
	const float CX = Canvas->SizeX * 0.5f;
	const float CY = Canvas->SizeY * 0.5f;
	const float Gap = 5.f;
	const float Len = 12.f;
	const FLinearColor C(0.1f, 1.f, 0.2f, 1.f);
	DrawLine(CX - Gap - Len, CY, CX - Gap, CY, C, 1.6f);
	DrawLine(CX + Gap, CY, CX + Gap + Len, CY, C, 1.6f);
	DrawLine(CX, CY - Gap - Len, CX, CY - Gap, C, 1.6f);
	DrawLine(CX, CY + Gap, CX, CY + Gap + Len, C, 1.6f);
}

void AUspsaHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}

	DrawCrosshair();

	const FLinearColor White(1.f, 1.f, 1.f, 1.f);
	const FLinearColor Amber(1.f, 0.78f, 0.1f, 1.f);
	const FLinearColor Green(0.2f, 1.f, 0.3f, 1.f);
	const FLinearColor Red(1.f, 0.25f, 0.2f, 1.f);

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;

	// --- Damage vignette: red screen-edge flash when recently hit. ---
	if (AUspsaCharacter* HitChar = Cast<AUspsaCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		const float A = HitChar->GetHitFlashAlpha();
		if (A > 0.01f)
		{
			const float Th = H * 0.16f; // border thickness
			const FLinearColor Flash(1.f, 0.f, 0.f, A * 0.55f);
			DrawRect(Flash, 0.f, 0.f, W, Th);          // top
			DrawRect(Flash, 0.f, H - Th, W, Th);       // bottom
			DrawRect(Flash, 0.f, 0.f, Th, H);          // left
			DrawRect(Flash, W - Th, 0.f, Th, H);       // right
		}
	}

	AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this));
	AStageManager* Stage = GM ? GM->GetStageManager() : nullptr;
	if (!Stage)
	{
		return;
	}

	// --- Stage banner (top-left) ---
	DrawLineOfText(Stage->GetStageTitle(), 24.f, 24.f, Amber, 1.1f);
	DrawLineOfText(FString::Printf(TEXT("Threats remaining: %d"), Stage->GetThreatsRemaining()), 24.f, 52.f, White, 1.f);

	// --- Big shot timer (top-center) ---
	const float T = Stage->GetElapsedTime();
	DrawLineOfText(FString::Printf(TEXT("%6.2f s"), T), W * 0.5f - 70.f, 24.f, White, 1.6f);

	// --- State prompt (center) ---
	const EStageState State = Stage->GetState();
	FString Prompt;
	FLinearColor PromptColor = White;
	switch (State)
	{
	case EStageState::Ready:
		Prompt = TEXT("MAKE READY  —  press ENTER for the buzzer");
		PromptColor = Green;
		break;
	case EStageState::Running:
		Prompt = TEXT("");
		break;
	case EStageState::Clear:
		Prompt = FString::Printf(TEXT("STAGE CLEAR!   Hit Factor %.2f   —   [N] next stage    [ \\ ] restart"),
			Stage->GetScore().HitFactor());
		PromptColor = Green;
		break;
	case EStageState::Failed:
		Prompt = TEXT("SHOOTER DOWN!   —   [ \\ ] restart stage");
		PromptColor = Red;
		break;
	}
	if (!Prompt.IsEmpty())
	{
		DrawLineOfText(Prompt, W * 0.5f - 260.f, H * 0.5f - 90.f, PromptColor, 1.2f);
	}

	// --- Score breakdown (bottom-left) ---
	const FStageScore& S = Stage->GetScore();
	float Y = H - 150.f;
	DrawLineOfText(TEXT("SCORE"), 24.f, Y, Amber, 1.1f); Y += 24.f;
	DrawLineOfText(FString::Printf(TEXT("A:%d  C:%d  D:%d  Steel:%d"), S.Alphas, S.Charlies, S.Deltas, S.Steels), 24.f, Y, White); Y += 22.f;
	DrawLineOfText(FString::Printf(TEXT("Misses:%d   No-Shoots:%d"), S.Misses, S.NoShoots),
		24.f, Y, (S.Misses + S.NoShoots) > 0 ? Red : White); Y += 22.f;
	DrawLineOfText(FString::Printf(TEXT("Points: %d    Hit Factor: %.2f"), S.RawPoints(), S.HitFactor()), 24.f, Y, Green);

	// --- Ammo + health (bottom-right) ---
	if (AUspsaCharacter* Char = Cast<AUspsaCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		float RY = H - 110.f;
		if (UWeaponComponent* Wpn = Char->GetWeapon())
		{
			const FString AmmoStr = Wpn->IsReloading()
				? TEXT("RELOADING…")
				: FString::Printf(TEXT("AMMO  %d / %d"), Wpn->GetAmmoInMag(), Wpn->GetMagSize());
			DrawLineOfText(AmmoStr, W - 240.f, RY, Wpn->IsReloading() ? Amber : White, 1.2f);
		}
		RY += 28.f;
		const float HP = Char->GetHealth();
		DrawLineOfText(FString::Printf(TEXT("HEALTH  %.0f"), HP), W - 240.f, RY,
			HP > 50.f ? Green : (HP > 20.f ? Amber : Red), 1.2f);
	}

	// --- Controls hint (bottom-center, only before the buzzer) ---
	if (State == EStageState::Ready)
	{
		DrawLineOfText(TEXT("WASD move · Ctrl crouch · Mouse aim · LMB fire · R reload · ENTER buzzer"),
			W * 0.5f - 260.f, H - 40.f, White, 1.f);
	}
}
