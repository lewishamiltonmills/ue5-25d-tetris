// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TetrisPlayerController.generated.h"

class ATetrisGameMode;

/**
 * Player controller for 2.5D Tetris.
 *
 * Automatically attaches the viewport to TetrisBoardCamera on BeginPlay and
 * binds all keyboard gameplay controls (move left/right with DAS/ARR repeat,
 * soft drop, instant hard drop, CW/CCW SRS rotation, Hold piece swap, and
 * Game Over restart) directly in C++.
 */
UCLASS()
class TETRISCO6015_API ATetrisPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ATetrisPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Delay (in seconds) before holding Left/Right begins auto-repeating (DAS). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Input", meta = (ClampMin = "0.05"))
	float HorizontalRepeatDelay = 0.18f;

	/** Interval (in seconds) between repeated horizontal steps while held (ARR). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Input", meta = (ClampMin = "0.01"))
	float HorizontalRepeatRate = 0.05f;

	/** Interval (in seconds) between repeated downward steps while holding Soft Drop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Input", meta = (ClampMin = "0.01"))
	float SoftDropRepeatRate = 0.06f;

private:
	/** Finds and activates TetrisBoardCamera as the player's fixed view target. */
	void ActivateBoardCamera();

	/** Helper returning the active ATetrisGameMode in the current world. */
	ATetrisGameMode* GetTetrisGameMode() const;

	// Keyboard press handlers
	void OnMoveLeftPressed();
	void OnMoveRightPressed();
	void OnSoftDropPressed();
	void OnHardDropPressed();
	void OnRotateClockwisePressed();
	void OnRotateCounterClockwisePressed();
	void OnHoldPiecePressed();
	void OnRestartPressed();

	// Held-key auto-repeat state
	int32 HeldHorizontalDir = 0;
	float HorizontalRepeatTimer = 0.0f;
	float SoftDropRepeatTimer = 0.0f;
};
