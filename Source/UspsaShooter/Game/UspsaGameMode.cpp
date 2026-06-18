#include "Game/UspsaGameMode.h"
#include "Game/StageManager.h"
#include "Game/UspsaGameInstance.h"
#include "Audio/UspsaAudioManager.h"
#include "Player/UspsaCharacter.h"
#include "Player/UspsaPlayerController.h"
#include "UI/UspsaHUD.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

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

	Audio = NewObject<UUspsaAudioManager>(this);
	Audio->Initialize(GetWorld());

	StageManager = GetWorld()->SpawnActor<AStageManager>(AStageManager::StaticClass());
	if (StageManager)
	{
		StageManager->BuildStage(StageNumber);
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
