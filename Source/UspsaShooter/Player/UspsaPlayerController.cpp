#include "Player/UspsaPlayerController.h"
#include "Game/UspsaGameMode.h"
#include "Kismet/GameplayStatics.h"

AUspsaPlayerController::AUspsaPlayerController()
{
}

void AUspsaPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// First-person mouselook: capture the cursor, no on-screen pointer.
	bShowMouseCursor = false;
	SetInputMode(FInputModeGameOnly());
}

void AUspsaPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputComponent->BindAction("StartStage", IE_Pressed, this, &AUspsaPlayerController::OnStartStage);
	InputComponent->BindAction("NextStage", IE_Pressed, this, &AUspsaPlayerController::OnNextStage);
	InputComponent->BindAction("RestartStage", IE_Pressed, this, &AUspsaPlayerController::OnRestartStage);
}

void AUspsaPlayerController::OnStartStage()
{
	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->StartStage();
	}
}

void AUspsaPlayerController::OnNextStage()
{
	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->AdvanceStage();
	}
}

void AUspsaPlayerController::OnRestartStage()
{
	if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->RestartCurrentStage();
	}
}
