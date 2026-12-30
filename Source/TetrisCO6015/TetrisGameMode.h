// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TetrisTypes.h"
#include "TetrisGameMode.generated.h"

class ATetrimino;
class ATetrisBoard;

/** Broadcast whenever Score, LinesCleared, CurrentLevel, or ComboCount changes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
	FOnTetrisStatsUpdated,
	int32, Score,
	int32, LinesCleared,
	int32, CurrentLevel,
	int32, ComboCount);

/** Broadcast whenever the Held piece, Next piece, or hold availability changes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FOnTetrisPiecesUpdated,
	ETetriminoType, HeldPieceType,
	ETetriminoType, NextPieceType,
	bool, bCanHold);

/** Broadcast when a newly spawned piece collides with existing blocks and ends the game. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FOnTetrisGameOver,
	int32, FinalScore,
	int32, TotalLinesCleared,
	int32, FinalLevel);

/**
 * Core Tetris gameplay manager coordinating the 7-bag randomizer, active piece
 * spawning, automatic gravity scaling, lock delay, Hold/Next piece slots,
 * line-clear Guideline scoring, level progression, Game Over, restart, and
 * BlueprintAssignable HUD delegates.
 */
UCLASS()
class TETRISCO6015_API ATetrisGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATetrisGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Moves the active piece left (-1) or right (+1). */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Gameplay")
	void HandleMoveHorizontal(int32 Direction);

	/** Moves the active piece down by 1 row (soft drop), awarding +1 score on success. */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Gameplay")
	void HandleSoftDrop();

	/** Drops the active piece instantly to the bottom (+2 score per row dropped), locks it, and spawns the next piece. */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Gameplay")
	void HandleHardDrop();

	/** Rotates the active piece clockwise (true) or counter-clockwise (false) using SRS wall kicks. */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Gameplay")
	void HandleRotate(bool bClockwise);

	/**
	 * Swaps the active piece with HeldPieceType (or stores it and spawns the next queued piece
	 * if the hold slot is empty). Locked until the newly spawned piece lands.
	 *
	 * @return true if the hold/swap succeeded.
	 */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Gameplay")
	bool HoldCurrentPiece();

	/**
	 * Clears the board and resets Score, LinesCleared, CurrentLevel, ComboCount,
	 * back-to-back state, Hold slot, 7-bag queue, and Game Over, then spawns a fresh piece.
	 */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Gameplay")
	void RestartGame();

	/** Returns the next Tetrimino type at the front of the 7-bag queue without consuming it. */
	UFUNCTION(BlueprintPure, Category = "Tetris|Gameplay")
	ETetriminoType PeekNextPieceType() const;

	UFUNCTION(BlueprintPure, Category = "Tetris|Gameplay")
	bool IsGameOver() const { return bIsGameOver; }

	UFUNCTION(BlueprintPure, Category = "Tetris|Gameplay")
	ATetrisBoard* GetTetrisBoard() const { return TetrisBoard; }

	UFUNCTION(BlueprintPure, Category = "Tetris|Gameplay")
	ATetrimino* GetActivePiece() const { return ActivePiece; }

	/** Current time interval (in seconds) between automatic downward gravity steps. Scales down with CurrentLevel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Gameplay", meta = (ClampMin = "0.05"))
	float GravityInterval = 1.0f;

	/** Grace period (in seconds) while resting on a surface before locking into the board. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Gameplay", meta = (ClampMin = "0.0"))
	float LockDelayDuration = 0.5f;

	/** Maximum number of move/rotation lock-delay resets allowed per piece to prevent infinite stalling. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Gameplay", meta = (ClampMin = "0"))
	int32 MaxLockResetMoves = 15;

	/** Fired whenever Score, LinesCleared, CurrentLevel, or ComboCount updates. */
	UPROPERTY(BlueprintAssignable, Category = "Tetris|Events")
	FOnTetrisStatsUpdated OnStatsUpdated;

	/** Fired whenever HeldPieceType, NextPieceType, or bCanHoldThisTurn updates. */
	UPROPERTY(BlueprintAssignable, Category = "Tetris|Events")
	FOnTetrisPiecesUpdated OnPiecesUpdated;

	/** Fired when the game enters the Game Over state. */
	UPROPERTY(BlueprintAssignable, Category = "Tetris|Events")
	FOnTetrisGameOver OnGameOver;

	/** Total player score following Tetris Guideline point awards. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Stats")
	int32 Score = 0;

	/** Cumulative number of completed rows cleared this game. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Stats")
	int32 LinesCleared = 0;

	/** Current difficulty level (starts at 1, increments every 10 lines cleared). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Stats")
	int32 CurrentLevel = 1;

	/** Count of consecutive piece locks that cleared at least 1 line. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Stats")
	int32 ComboCount = 0;

	/** True if the previous line-clearing lock was a 4-line Tetris (enables 1.5x back-to-back bonus). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Stats")
	bool bLastClearWasTetris = false;

	/** Tetrimino currently stored in the Hold slot (None until first hold). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Pieces")
	ETetriminoType HeldPieceType = ETetriminoType::None;

	/** True when the player is allowed to hold/swap on the current piece; resets to true on piece lock. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Pieces")
	bool bCanHoldThisTurn = true;

protected:
	/** Playfield board actor discovered in the level on BeginPlay. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Gameplay")
	TObjectPtr<ATetrisBoard> TetrisBoard;

	/** Single reusable actor representing the currently falling Tetrimino and its ghost preview. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Gameplay")
	TObjectPtr<ATetrimino> ActivePiece;

	/** Shuffled 7-bag queue containing each of the 7 Tetrimino types once per refill. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Pieces")
	TArray<ETetriminoType> PieceBag;

	/** True once a newly spawned piece collides with existing locked blocks. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Gameplay")
	bool bIsGameOver = false;

private:
	/** Populates PieceBag with all 7 Tetrimino types and shuffles them using Fisher-Yates. */
	void RefillPieceBag();

	/** Draws the next Tetrimino type from the 7-bag, immediately refilling if emptied so PeekNextPieceType stays valid. */
	ETetriminoType DrawNextPieceType();

	/** Spawns the next piece from the 7-bag at the top of the board, or triggers Game Over if blocked. */
	bool SpawnNextPiece();

	/** Spawns a specific Tetrimino type at its top spawn origin, or triggers Game Over if blocked. */
	bool SpawnSpecificPiece(ETetriminoType PieceToSpawn);

	/** Locks the active piece, clears full lines, updates score/level/gravity, and spawns the next piece. */
	void LockActivePieceAndSpawnNext();

	/** Awards Guideline points for ClearedNow lines (0..4) and updates level/gravity progression. */
	void ProcessLineClearScoring(int32 ClearedNow);

	/** Recalculates GravityInterval from CurrentLevel: max(0.08, 0.85^(CurrentLevel - 1)). */
	void UpdateGravityForCurrentLevel();

	/** Syncs ATetrisBoard's 3D Hold/Next preview clusters and broadcasts OnPiecesUpdated. */
	void SyncPiecePreviewsAndNotify();

	/** Broadcasts OnStatsUpdated with the latest Score, LinesCleared, CurrentLevel, and ComboCount. */
	void BroadcastStatsUpdated();

	/** Resets lock delay if the active piece is resting and under the reset limit. */
	void TryResetLockDelay();

	float GravityTimer = 0.0f;
	float LockDelayTimer = 0.0f;
	int32 LockResetCount = 0;
};
