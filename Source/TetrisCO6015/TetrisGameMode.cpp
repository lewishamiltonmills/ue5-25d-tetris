// Fill out your copyright notice in the Description page of Project Settings.

#include "TetrisGameMode.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Tetrimino.h"
#include "TetrisBoard.h"
#include "TetrisPlayerController.h"

ATetrisGameMode::ATetrisGameMode()
{
	PrimaryActorTick.bCanEverTick = true;

	// Use our fixed-camera TetrisPlayerController and disable spawning a default pawn inside the board.
	DefaultPawnClass = nullptr;
	PlayerControllerClass = ATetrisPlayerController::StaticClass();
}

void ATetrisGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Locate the ATetrisBoard actor placed in the level.
	for (TActorIterator<ATetrisBoard> It(GetWorld()); It; ++It)
	{
		TetrisBoard = *It;
		break;
	}

	if (!TetrisBoard)
	{
		UE_LOG(LogTemp, Error, TEXT("ATetrisGameMode: No ATetrisBoard found in the level!"));
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ActivePiece = GetWorld()->SpawnActor<ATetrimino>(
		ATetrimino::StaticClass(),
		TetrisBoard->GetActorLocation(),
		TetrisBoard->GetActorRotation(),
		SpawnParams);

	RestartGame();
}

void ATetrisGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bIsGameOver || !TetrisBoard || !ActivePiece)
	{
		return;
	}

	if (ActivePiece->IsRestingOnSurface())
	{
		// Piece is resting on the floor or another block: count down lock delay before locking.
		LockDelayTimer += DeltaSeconds;
		if (LockDelayTimer >= LockDelayDuration)
		{
			LockActivePieceAndSpawnNext();
		}
	}
	else
	{
		// Piece is still falling: reset lock timer and step downward on GravityInterval.
		LockDelayTimer = 0.0f;
		GravityTimer += DeltaSeconds;

		if (GravityTimer >= GravityInterval)
		{
			GravityTimer -= GravityInterval;
			ActivePiece->TryMove(0, -1);
		}
	}
}

void ATetrisGameMode::HandleMoveHorizontal(int32 Direction)
{
	if (bIsGameOver || !ActivePiece || Direction == 0)
	{
		return;
	}

	const int32 ClampedDir = (Direction > 0) ? 1 : -1;
	if (ActivePiece->TryMove(ClampedDir, 0))
	{
		TryResetLockDelay();
	}
}

void ATetrisGameMode::HandleSoftDrop()
{
	if (bIsGameOver || !ActivePiece)
	{
		return;
	}

	if (ActivePiece->TryMove(0, -1))
	{
		// Guideline scoring: +1 point per cell soft-dropped.
		Score += 1;
		GravityTimer = 0.0f;
		BroadcastStatsUpdated();
	}
}

void ATetrisGameMode::HandleHardDrop()
{
	if (bIsGameOver || !ActivePiece)
	{
		return;
	}

	const int32 DroppedCells = ActivePiece->HardDrop();
	if (DroppedCells > 0)
	{
		// Guideline scoring: +2 points per cell hard-dropped.
		Score += DroppedCells * 2;
	}

	LockActivePieceAndSpawnNext();
}

void ATetrisGameMode::HandleRotate(bool bClockwise)
{
	if (bIsGameOver || !ActivePiece)
	{
		return;
	}

	if (ActivePiece->TryRotate(bClockwise))
	{
		TryResetLockDelay();
	}
}

bool ATetrisGameMode::HoldCurrentPiece()
{
	if (bIsGameOver || !bCanHoldThisTurn || !TetrisBoard || !ActivePiece)
	{
		return false;
	}

	const ETetriminoType CurrentType = ActivePiece->GetPieceType();
	if (CurrentType == ETetriminoType::None)
	{
		return false;
	}

	bCanHoldThisTurn = false;

	if (HeldPieceType == ETetriminoType::None)
	{
		HeldPieceType = CurrentType;
		SpawnSpecificPiece(DrawNextPieceType());
	}
	else
	{
		const ETetriminoType SwappedType = HeldPieceType;
		HeldPieceType = CurrentType;
		SpawnSpecificPiece(SwappedType);
	}

	SyncPiecePreviewsAndNotify();
	return true;
}

void ATetrisGameMode::RestartGame()
{
	if (!TetrisBoard || !ActivePiece)
	{
		return;
	}

	TetrisBoard->ClearBoard();
	PieceBag.Reset();

	Score = 0;
	LinesCleared = 0;
	CurrentLevel = 1;
	ComboCount = 0;
	bLastClearWasTetris = false;

	HeldPieceType = ETetriminoType::None;
	bCanHoldThisTurn = true;
	bIsGameOver = false;

	GravityTimer = 0.0f;
	LockDelayTimer = 0.0f;
	LockResetCount = 0;
	UpdateGravityForCurrentLevel();

	SpawnNextPiece();
	BroadcastStatsUpdated();
	SyncPiecePreviewsAndNotify();
}

ETetriminoType ATetrisGameMode::PeekNextPieceType() const
{
	return PieceBag.IsEmpty() ? ETetriminoType::None : PieceBag.Last();
}

void ATetrisGameMode::RefillPieceBag()
{
	PieceBag = {
		ETetriminoType::I,
		ETetriminoType::O,
		ETetriminoType::T,
		ETetriminoType::S,
		ETetriminoType::Z,
		ETetriminoType::J,
		ETetriminoType::L
	};

	// Fisher-Yates shuffle ensures every 7-piece sequence is a uniform permutation.
	for (int32 Index = PieceBag.Num() - 1; Index > 0; --Index)
	{
		const int32 SwapIndex = FMath::RandRange(0, Index);
		if (SwapIndex != Index)
		{
			PieceBag.Swap(Index, SwapIndex);
		}
	}
}

ETetriminoType ATetrisGameMode::DrawNextPieceType()
{
	if (PieceBag.IsEmpty())
	{
		RefillPieceBag();
	}

	const ETetriminoType DrawnPiece = PieceBag.Pop(EAllowShrinking::No);

	// Keep the bag populated after popping so PeekNextPieceType() is always valid.
	if (PieceBag.IsEmpty())
	{
		RefillPieceBag();
	}

	return DrawnPiece;
}

bool ATetrisGameMode::SpawnNextPiece()
{
	return SpawnSpecificPiece(DrawNextPieceType());
}

bool ATetrisGameMode::SpawnSpecificPiece(ETetriminoType PieceToSpawn)
{
	if (bIsGameOver || !TetrisBoard || !ActivePiece)
	{
		return false;
	}

	const FIntPoint SpawnOrigin = FTetrisPieceData::GetSpawnOrigin(PieceToSpawn);

	GravityTimer = 0.0f;
	LockDelayTimer = 0.0f;
	LockResetCount = 0;

	const bool bSpawnedCleanly = ActivePiece->InitializePiece(TetrisBoard, PieceToSpawn, SpawnOrigin);
	if (!bSpawnedCleanly)
	{
		bIsGameOver = true;
		ActivePiece->SetPieceVisible(false);
		UE_LOG(LogTemp, Warning, TEXT("ATetrisGameMode: GAME OVER — Score: %d, Lines: %d, Level: %d."), Score, LinesCleared, CurrentLevel);
		OnGameOver.Broadcast(Score, LinesCleared, CurrentLevel);
		return false;
	}

	return true;
}

void ATetrisGameMode::LockActivePieceAndSpawnNext()
{
	if (!ActivePiece || !TetrisBoard)
	{
		return;
	}

	ActivePiece->LockToBoard();

	const int32 ClearedNow = TetrisBoard->ClearFullLines();
	ProcessLineClearScoring(ClearedNow);

	// Allow holding again once the next piece enters play.
	bCanHoldThisTurn = true;

	SpawnNextPiece();
	BroadcastStatsUpdated();
	SyncPiecePreviewsAndNotify();
}

void ATetrisGameMode::ProcessLineClearScoring(int32 ClearedNow)
{
	if (ClearedNow <= 0)
	{
		ComboCount = 0;
		return;
	}

	++ComboCount;

	int32 LinePoints = 0;
	switch (ClearedNow)
	{
	case 1:
		LinePoints = 100 * CurrentLevel;
		bLastClearWasTetris = false;
		break;
	case 2:
		LinePoints = 300 * CurrentLevel;
		bLastClearWasTetris = false;
		break;
	case 3:
		LinePoints = 500 * CurrentLevel;
		bLastClearWasTetris = false;
		break;
	default: // 4 lines (Tetris)
		LinePoints = 800 * CurrentLevel;
		if (bLastClearWasTetris)
		{
			// 1.5x Back-to-Back Tetris bonus (1200 * Level)
			LinePoints = FMath::RoundToInt(static_cast<float>(LinePoints) * 1.5f);
		}
		bLastClearWasTetris = true;
		break;
	}

	Score += LinePoints;
	LinesCleared += ClearedNow;

	// Level starts at 1 and increases every 10 lines cleared.
	const int32 NewLevel = 1 + (LinesCleared / 10);
	if (NewLevel != CurrentLevel)
	{
		CurrentLevel = NewLevel;
		UpdateGravityForCurrentLevel();
	}
}

void ATetrisGameMode::UpdateGravityForCurrentLevel()
{
	GravityInterval = FMath::Max(0.08f, FMath::Pow(0.85f, static_cast<float>(CurrentLevel - 1)));
}

void ATetrisGameMode::SyncPiecePreviewsAndNotify()
{
	const ETetriminoType NextPiece = PeekNextPieceType();

	if (TetrisBoard)
	{
		TetrisBoard->UpdateHoldPreview(HeldPieceType, !bCanHoldThisTurn);
		TetrisBoard->UpdateNextPreview(NextPiece);
	}

	OnPiecesUpdated.Broadcast(HeldPieceType, NextPiece, bCanHoldThisTurn);
}

void ATetrisGameMode::BroadcastStatsUpdated()
{
	OnStatsUpdated.Broadcast(Score, LinesCleared, CurrentLevel, ComboCount);
}

void ATetrisGameMode::TryResetLockDelay()
{
	if (ActivePiece && ActivePiece->IsRestingOnSurface() && LockResetCount < MaxLockResetMoves)
	{
		LockDelayTimer = 0.0f;
		++LockResetCount;
	}
}
