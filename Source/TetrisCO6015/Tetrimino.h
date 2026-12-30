// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TetrisTypes.h"
#include "Tetrimino.generated.h"

class ATetrisBoard;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Represents the active falling Tetrimino piece on an ATetrisBoard along with
 * its 4 translucent ghost landing preview cubes.
 *
 * Uses static-mesh cube components (/Engine/BasicShapes/Cube) positioned via
 * ATetrisBoard::GridToWorld() with no physics simulation or collision enabled.
 * Supports grid-validated translation, standard 4-state SRS rotation with wall
 * kicks, hard drop calculation, ghost landing preview, and locking into ATetrisBoard.
 */
UCLASS()
class TETRISCO6015_API ATetrimino : public AActor
{
	GENERATED_BODY()

public:
	ATetrimino();

	/** Number of constituent cube blocks (minos) in every Tetrimino. */
	static constexpr int32 NumBlocks = 4;

	/**
	 * Initializes this actor as a newly spawned piece on InBoard at SpawnOrigin
	 * in SRS rotation state 0. Updates all 4 block visuals, ghost preview, and materials.
	 *
	 * @return true if all 4 spawn cells are valid and unobstructed; false if blocked (Game Over).
	 */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Piece")
	bool InitializePiece(ATetrisBoard* InBoard, ETetriminoType InType, FIntPoint SpawnOrigin);

	/**
	 * Attempts to translate the piece by (DeltaCol, DeltaRow) and updates the ghost preview.
	 * @return true if the move succeeded; false if blocked by walls, floor, or locked cells.
	 */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Piece")
	bool TryMove(int32 DeltaCol, int32 DeltaRow);

	/**
	 * Attempts a standard 4-state Super Rotation System (SRS) rotation,
	 * testing official wall-kick offsets against ATetrisBoard::IsCellInsideBoard()
	 * and ATetrisBoard::IsCellOccupied(), and updates the ghost preview.
	 *
	 * @param bClockwise true for clockwise (+1 state), false for counter-clockwise (-1 state).
	 * @return true if a valid rotation (with or without wall kick) succeeded.
	 */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Piece")
	bool TryRotate(bool bClockwise);

	/**
	 * Drops the piece straight down to the lowest valid row immediately.
	 * @return Number of rows dropped.
	 */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Piece")
	int32 HardDrop();

	/** Returns true if the piece cannot move 1 cell further downward (resting on floor or locked blocks). */
	UFUNCTION(BlueprintPure, Category = "Tetris|Piece")
	bool IsRestingOnSurface() const;

	/** Writes the piece's 4 occupied cells into ATetrisBoard via ATetrisBoard::SetCell(). */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Piece")
	void LockToBoard();

	/** Computes the 4 board-space (Col, Row) coordinates currently occupied by this piece. */
	UFUNCTION(BlueprintPure, Category = "Tetris|Piece")
	TArray<FIntPoint> GetOccupiedCells() const;

	/** Computes the grid origin (Col, Row) where HardDrop() will land this piece. */
	UFUNCTION(BlueprintPure, Category = "Tetris|Piece")
	FIntPoint CalculateGhostOrigin() const;

	/** Shows or hides both the active piece meshes and the ghost landing preview meshes. */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Piece")
	void SetPieceVisible(bool bVisible);

	/** Enables or disables rendering of the translucent ghost landing preview. */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Piece")
	void SetGhostVisible(bool bVisible);

	UFUNCTION(BlueprintPure, Category = "Tetris|Piece")
	ETetriminoType GetPieceType() const { return PieceType; }

	UFUNCTION(BlueprintPure, Category = "Tetris|Piece")
	FIntPoint GetGridOrigin() const { return GridOrigin; }

	UFUNCTION(BlueprintPure, Category = "Tetris|Piece")
	FIntPoint GetGhostOrigin() const { return GhostGridOrigin; }

	UFUNCTION(BlueprintPure, Category = "Tetris|Piece")
	int32 GetRotationState() const { return RotationState; }

protected:
	/** Root scene component anchoring the piece actor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TObjectPtr<USceneComponent> PieceRoot;

	/** The 4 opaque cube mesh components forming the active Tetrimino. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> BlockMeshes;

	/** The 4 translucent cube mesh components previewing where HardDrop() will land. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> GhostBlockMeshes;

	/** Cached /Engine/BasicShapes/Cube mesh assigned to active and ghost block components. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> BlockCubeMesh;

	/** Reference to the owning playfield board. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Piece")
	TWeakObjectPtr<ATetrisBoard> Board;

	/** Current Tetrimino shape type (I, O, T, S, Z, J, L). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Piece")
	ETetriminoType PieceType = ETetriminoType::None;

	/** Current pivot cell coordinate (X = Col, Y = Row) on the board grid. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Piece")
	FIntPoint GridOrigin = FIntPoint::ZeroValue;

	/** Cached ghost landing pivot coordinate (X = Col, Y = Row) updated on every move/rotate/spawn. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Piece")
	FIntPoint GhostGridOrigin = FIntPoint::ZeroValue;

	/** Current SRS rotation state (0 = Spawn, 1 = R, 2 = 2, 3 = L). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Piece")
	int32 RotationState = 0;

private:
	/** Returns true if placing PieceType at TestOrigin with TestRotation stays inside the board and avoids occupied cells. */
	bool CanPlaceAt(FIntPoint TestOrigin, int32 TestRotation) const;

	/** Updates the world positions, scale, and visibility of all 4 active cubes and the ghost preview. */
	void UpdateBlockVisuals();

	/** Recomputes GhostGridOrigin and updates the 4 translucent ghost preview meshes. */
	void UpdateGhostVisuals();

	/** Applies opaque and translucent dynamic materials matching PieceType to active and ghost cubes. */
	void ApplyPieceMaterial();

	/** Tracks whether the active piece should currently be rendered. */
	bool bIsPieceVisible = true;

	/** Tracks whether the ghost landing preview is enabled. */
	bool bShowGhost = true;
};
