#include "Game/UspsaGameMode.h"
#include "Game/StageManager.h"
#include "Game/UspsaGameInstance.h"
#include "Audio/UspsaAudioManager.h"
#include "Player/UspsaCharacter.h"
#include "Player/UspsaPlayerController.h"
#include "UI/UspsaHUD.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

AUspsaGameMode::AUspsaGameMode()
{
	DefaultPawnClass = AUspsaCharacter::StaticClass();
	PlayerControllerClass = AUspsaPlayerController::StaticClass();
	HUDClass = AUspsaHUD::StaticClass();
}

void AUspsaGameMode::BeginPlay()
{
	Super::BeginPlay();

	int32 StageNumber = 1;
	if (UUspsaGameInstance* GI = GetGameInstance<UUspsaGameInstance>())
	{
		StageNumber = GI->CurrentStage;
	}
	// Allow -Stage=N on the command line to force a stage (used by -AutoShot QA).
	int32 StageArg = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("Stage="), StageArg) && StageArg > 0)
	{
		StageNumber = StageArg;
	}

	Audio = NewObject<UUspsaAudioManager>(this);
	Audio->Initialize(GetWorld());

	StageManager = GetWorld()->SpawnActor<AStageManager>(AStageManager::StaticClass());
	if (StageManager)
	{
		StageManager->BuildStage(StageNumber);
	}

	// Headless visual QA: capture a frame a couple seconds in, then quit.
	if (FParse::Param(FCommandLine::Get(), TEXT("AutoShot")))
	{
		GetWorldTimerManager().SetTimer(AutoShotTimer, this, &AUspsaGameMode::TakeAutoShot, 2.5f, false);
	}
}

void AUspsaGameMode::TakeAutoShot()
{
	// Optionally force the damage feedback so a screenshot can verify it.
	if (FParse::Param(FCommandLine::Get(), TEXT("FlashTest")))
	{
		if (AUspsaCharacter* C = Cast<AUspsaCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			C->TriggerHitFeedback();
		}
	}

	const FString Path = FPaths::ProjectSavedDir() / TEXT("Screenshots/autoshot.png");
	FScreenshotRequest::RequestScreenshot(Path, /*bShowUI=*/true, /*bAddFilenameSuffix=*/false);

	GetWorldTimerManager().SetTimer(QuitTimer, this, &AUspsaGameMode::QuitAutoShot, 1.5f, false);
}

void AUspsaGameMode::QuitAutoShot()
{
	if (UWorld* W = GetWorld())
	{
		if (APlayerController* PC = W->GetFirstPlayerController())
		{
			PC->ConsoleCommand(TEXT("quit"));
		}
	}
}

void AUspsaGameMode::StartStage()
{
	if (StageManager)
	{
		StageManager->StartStage();
	}
}

void AUspsaGameMode::NotifyShooterDown()
{
	if (StageManager)
	{
		StageManager->NotifyShooterDown();
	}
}

void AUspsaGameMode::RestartCurrentStage()
{
	ReloadLevel();
}

void AUspsaGameMode::AdvanceStage()
{
	if (UUspsaGameInstance* GI = GetGameInstance<UUspsaGameInstance>())
	{
		GI->AdvanceStage();
	}
	ReloadLevel();
}

void AUspsaGameMode::ReloadLevel()
{
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, /*bRemovePrefixString*/ true);
	UGameplayStatics::OpenLevel(this, FName(*LevelName));
}
