#include "Player/UspsaPlayerController.h"
#include "Game/UspsaGameMode.h"
#include "Game/StageManager.h"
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
	// R reloads during a stage and shoots it again after one, so the pawn has to hear it too.
	InputComponent->BindAction("Reload", IE_Pressed, this, &AUspsaPlayerController::OnShootAgain).bConsumeInput = false;
}

static EStageState StageStateFrom(UObject* WorldContext)
{
	AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(WorldContext));
	return GM && GM->GetStageManager() ? GM->GetStageManager()->GetState() : EStageState::Ready;
}

void AUspsaPlayerController::OnStartStage()
{
	if (StageStateFrom(this) == EStageState::Clear)
	{
		OnNextStage();
	}
	else if (AUspsaGameMode* GM = Cast<AUspsaGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->StartStage();
	}
}

void AUspsaPlayerController::OnShootAgain()
{
	const EStageState State = StageStateFrom(this);
	if (State == EStageState::Clear || State == EStageState::Failed)
	{
		OnRestartStage();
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
