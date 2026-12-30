// Fill out your copyright notice in the Description page of Project Settings.

#include "TetrisPlayerController.h"

#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "TetrisGameMode.h"

ATetrisPlayerController::ATetrisPlayerController()
{
	// Keep the player view locked to TetrisBoardCamera rather than auto-switching to a pawn.
	bAutoManageActiveCameraTarget = false;
}

void ATetrisPlayerController::BeginPlay()
{
	Super::BeginPlay();

	ActivateBoardCamera();

	// Immediately capture keyboard input when Play begins.
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
	SetShowMouseCursor(false);
}

void ATetrisPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputComponent)
	{
		return;
	}

	// Horizontal movement: Left/Right arrows or A/D
	InputComponent->BindKey(EKeys::Left, IE_Pressed, this, &ATetrisPlayerController::OnMoveLeftPressed);
	InputComponent->BindKey(EKeys::A, IE_Pressed, this, &ATetrisPlayerController::OnMoveLeftPressed);
	InputComponent->BindKey(EKeys::Right, IE_Pressed, this, &ATetrisPlayerController::OnMoveRightPressed);
	InputComponent->BindKey(EKeys::D, IE_Pressed, this, &ATetrisPlayerController::OnMoveRightPressed);

	// Soft drop: Down arrow or S
	InputComponent->BindKey(EKeys::Down, IE_Pressed, this, &ATetrisPlayerController::OnSoftDropPressed);
	InputComponent->BindKey(EKeys::S, IE_Pressed, this, &ATetrisPlayerController::OnSoftDropPressed);

	// Instant hard drop: Spacebar
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ATetrisPlayerController::OnHardDropPressed);

	// Rotate clockwise: Up arrow, X, or W
	InputComponent->BindKey(EKeys::Up, IE_Pressed, this, &ATetrisPlayerController::OnRotateClockwisePressed);
	InputComponent->BindKey(EKeys::X, IE_Pressed, this, &ATetrisPlayerController::OnRotateClockwisePressed);
	InputComponent->BindKey(EKeys::W, IE_Pressed, this, &ATetrisPlayerController::OnRotateClockwisePressed);

	// Rotate counter-clockwise: Z or Left/Right Control
	InputComponent->BindKey(EKeys::Z, IE_Pressed, this, &ATetrisPlayerController::OnRotateCounterClockwisePressed);
	InputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &ATetrisPlayerController::OnRotateCounterClockwisePressed);
	InputComponent->BindKey(EKeys::RightControl, IE_Pressed, this, &ATetrisPlayerController::OnRotateCounterClockwisePressed);

	// Hold piece: C, LeftShift, or RightShift
	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ATetrisPlayerController::OnHoldPiecePressed);
	InputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &ATetrisPlayerController::OnHoldPiecePressed);
	InputComponent->BindKey(EKeys::RightShift, IE_Pressed, this, &ATetrisPlayerController::OnHoldPiecePressed);

	// Restart game (active when Game Over): R
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ATetrisPlayerController::OnRestartPressed);
}

void ATetrisPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	ATetrisGameMode* GameMode = GetTetrisGameMode();
	if (!GameMode || GameMode->IsGameOver())
	{
		return;
	}

	// Handle held horizontal auto-shift (DAS/ARR)
	const bool bLeftHeld = IsInputKeyDown(EKeys::Left) || IsInputKeyDown(EKeys::A);
	const bool bRightHeld = IsInputKeyDown(EKeys::Right) || IsInputKeyDown(EKeys::D);

	int32 DesiredDir = 0;
	if (bLeftHeld && !bRightHeld)
	{
		DesiredDir = -1;
	}
	else if (bRightHeld && !bLeftHeld)
	{
		DesiredDir = 1;
	}

	if (DesiredDir != 0)
	{
		if (DesiredDir != HeldHorizontalDir)
		{
			HeldHorizontalDir = DesiredDir;
			HorizontalRepeatTimer = -HorizontalRepeatDelay;
		}
		else
		{
			HorizontalRepeatTimer += DeltaTime;
			while (HorizontalRepeatTimer >= HorizontalRepeatRate)
			{
				HorizontalRepeatTimer -= HorizontalRepeatRate;
				GameMode->HandleMoveHorizontal(HeldHorizontalDir);
			}
		}
	}
	else
	{
		HeldHorizontalDir = 0;
		HorizontalRepeatTimer = 0.0f;
	}

	// Handle held soft drop repeat
	const bool bSoftDropHeld = IsInputKeyDown(EKeys::Down) || IsInputKeyDown(EKeys::S);
	if (bSoftDropHeld)
	{
		SoftDropRepeatTimer += DeltaTime;
		while (SoftDropRepeatTimer >= SoftDropRepeatRate)
		{
			SoftDropRepeatTimer -= SoftDropRepeatRate;
			GameMode->HandleSoftDrop();
		}
	}
	else
	{
		SoftDropRepeatTimer = 0.0f;
	}
}

void ATetrisPlayerController::ActivateBoardCamera()
{
	ACameraActor* TargetCamera = nullptr;
	ACameraActor* FallbackCamera = nullptr;

	for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
	{
		ACameraActor* Camera = *It;
		if (!Camera)
		{
			continue;
		}

		if (!FallbackCamera)
		{
			FallbackCamera = Camera;
		}

#if WITH_EDITOR
		if (Camera->GetActorLabel() == TEXT("TetrisBoardCamera"))
		{
			TargetCamera = Camera;
			break;
		}
#endif
		if (Camera->GetName().Contains(TEXT("TetrisBoardCamera")))
		{
			TargetCamera = Camera;
			break;
		}
	}

	if (!TargetCamera)
	{
		TargetCamera = FallbackCamera;
	}

	if (TargetCamera)
	{
		SetViewTargetWithBlend(TargetCamera, 0.0f);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ATetrisPlayerController: No ACameraActor found in the level to use as view target."));
	}
}

ATetrisGameMode* ATetrisPlayerController::GetTetrisGameMode() const
{
	return GetWorld() ? Cast<ATetrisGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
}

void ATetrisPlayerController::OnMoveLeftPressed()
{
	HeldHorizontalDir = -1;
	HorizontalRepeatTimer = -HorizontalRepeatDelay;

	if (ATetrisGameMode* GameMode = GetTetrisGameMode())
	{
		GameMode->HandleMoveHorizontal(-1);
	}
}

void ATetrisPlayerController::OnMoveRightPressed()
{
	HeldHorizontalDir = 1;
	HorizontalRepeatTimer = -HorizontalRepeatDelay;

	if (ATetrisGameMode* GameMode = GetTetrisGameMode())
	{
		GameMode->HandleMoveHorizontal(1);
	}
}

void ATetrisPlayerController::OnSoftDropPressed()
{
	SoftDropRepeatTimer = 0.0f;

	if (ATetrisGameMode* GameMode = GetTetrisGameMode())
	{
		GameMode->HandleSoftDrop();
	}
}

void ATetrisPlayerController::OnHardDropPressed()
{
	if (ATetrisGameMode* GameMode = GetTetrisGameMode())
	{
		GameMode->HandleHardDrop();
	}
}

void ATetrisPlayerController::OnRotateClockwisePressed()
{
	if (ATetrisGameMode* GameMode = GetTetrisGameMode())
	{
		GameMode->HandleRotate(true);
	}
}

void ATetrisPlayerController::OnRotateCounterClockwisePressed()
{
	if (ATetrisGameMode* GameMode = GetTetrisGameMode())
	{
		GameMode->HandleRotate(false);
	}
}

void ATetrisPlayerController::OnHoldPiecePressed()
{
	if (ATetrisGameMode* GameMode = GetTetrisGameMode())
	{
		GameMode->HoldCurrentPiece();
	}
}

void ATetrisPlayerController::OnRestartPressed()
{
	if (ATetrisGameMode* GameMode = GetTetrisGameMode())
	{
		if (GameMode->IsGameOver())
		{
			GameMode->RestartGame();
		}
	}
}
