// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TetrisTypes.h"
#include "TetrisBoard.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Represents the 2.5D Tetris playfield board.
 *
 * Manages a 10-column by 22-row logical grid (20 visible rows plus 2 hidden
 * spawn rows at the top), builds a 3D static-mesh border enclosure around the
 * visible 10x20 playfield, spawns/manages colored 3D cube visuals for all
 * locked blocks, collapses full rows, and displays 3D Hold and Next piece
 * previews beside the outer walls (without enabling physics simulation).
 *
 * Coordinate convention (local space):
 *  - Columns (0..9) run left-to-right along +Y, centered around Y = 0.
 *  - Rows (0..21) run bottom-to-top along +Z, starting at Z = 0.
 *  - Playfield depth is centered at X = 0 (intended to be viewed along +X).
 */
UCLASS()
class TETRISCO6015_API ATetrisBoard : public AActor
{
	GENERATED_BODY()

public:
	ATetrisBoard();

	/** Number of columns across the Tetris playfield. */
	static constexpr int32 BoardColumns = 10;

	/** Number of visible gameplay rows inside the 3D enclosure. */
	static constexpr int32 VisibleRows = 20;

	/** Number of hidden spawn rows above the visible playfield. */
	static constexpr int32 HiddenSpawnRows = 2;

	/** Total number of logical grid rows (20 visible + 2 hidden spawn rows). */
	static constexpr int32 TotalRows = VisibleRows + HiddenSpawnRows;

	/** Number of cubes in each Hold/Next world-space preview cluster. */
	static constexpr int32 PreviewBlockCount = 4;

	/**
	 * Converts a logical grid coordinate (Col, Row) into the world-space center
	 * position of that cell.
	 */
	UFUNCTION(BlueprintPure, Category = "Tetris|Board")
	FVector GridToWorld(int32 Col, int32 Row) const;

	/**
	 * Returns true if (Col, Row) lies within the valid 10x22 logical board bounds
	 * (including the 2 hidden spawn rows at the top).
	 */
	UFUNCTION(BlueprintPure, Category = "Tetris|Board")
	bool IsCellInsideBoard(int32 Col, int32 Row) const;

	/**
	 * Returns true if the cell at (Col, Row) is currently occupied.
	 * Out-of-bounds coordinates are treated as occupied so pieces cannot move
	 * outside the board walls or floor.
	 */
	UFUNCTION(BlueprintPure, Category = "Tetris|Board")
	bool IsCellOccupied(int32 Col, int32 Row) const;

	/**
	 * Sets the logical PieceTypeID (0 = empty, 1..7 = Tetrimino types) at (Col, Row)
	 * and spawns, updates, or removes its corresponding 3D locked block mesh component.
	 */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Board")
	void SetCell(int32 Col, int32 Row, int32 PieceTypeID);

	/** Returns the stored PieceTypeID (0..7) at (Col, Row), or 0 if out of bounds. */
	UFUNCTION(BlueprintPure, Category = "Tetris|Board")
	int32 GetCell(int32 Col, int32 Row) const;

	/**
	 * Scans rows from bottom (0) to top (TotalRows - 1). Every row whose 10 columns
	 * are all non-zero is cleared, all rows above it shift down in GridCells, and
	 * LockedBlockMeshes are repositioned to match their new coordinates.
	 *
	 * @return Number of full lines cleared (0..4).
	 */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Board")
	int32 ClearFullLines();

	/** Clears all logical grid cells back to 0 and destroys all locked block visual components. */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Board")
	void ClearBoard();

	/** Legacy alias for ClearBoard(). */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Board")
	void ClearGrid();

	/** Updates the 3D Hold piece preview cluster displayed beside the left outer wall. */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Board")
	void UpdateHoldPreview(ETetriminoType HeldType, bool bLockedOut = false);

	/** Updates the 3D Next piece preview cluster displayed beside the right outer wall. */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Board")
	void UpdateNextPreview(ETetriminoType NextType);

	/** Returns (or lazily creates) the colored opaque dynamic material instance for PieceTypeID (1..7). */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Board")
	UMaterialInstanceDynamic* GetOrCreatePieceMaterial(int32 PieceTypeID);

	/** Returns (or lazily creates) the translucent ghost dynamic material instance for PieceTypeID (1..7). */
	UFUNCTION(BlueprintCallable, Category = "Tetris|Board")
	UMaterialInstanceDynamic* GetOrCreateGhostMaterial(int32 PieceTypeID);

	/** Returns the cached /Engine/BasicShapes/Cube mesh used by board and piece blocks. */
	UStaticMesh* GetCubeMesh() const { return BlockCubeMesh; }

	/** Width and height (in Unreal units) of a single square grid cell. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Board", meta = (ClampMin = "1.0"))
	float CellSize = 100.0f;

	/** Thickness (in Unreal units) of the 3D border walls framing the 10x20 playfield. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Board", meta = (ClampMin = "1.0"))
	float BorderThickness = 50.0f;

	/** Depth (along local X, in Unreal units) of the 2.5D border enclosure walls. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Board", meta = (ClampMin = "1.0"))
	float BorderDepth = 120.0f;

	/** Visual scale factor applied to individual block cubes (slightly < 1.0 leaves clean seams). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Board", meta = (ClampMin = "0.5", ClampMax = "1.0"))
	float BlockVisualScale = 0.94f;

	/** Opacity applied to translucent ghost landing preview cubes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Board", meta = (ClampMin = "0.05", ClampMax = "0.9"))
	float GhostOpacity = 0.30f;

	/** Horizontal offset (in Unreal units) from the outer board walls to the Hold/Next 3D previews. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Board", meta = (ClampMin = "100.0"))
	float PreviewSideOffset = 360.0f;

	/** Cell size scale factor for the 3D Hold/Next preview clusters relative to CellSize. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tetris|Board", meta = (ClampMin = "0.3", ClampMax = "1.0"))
	float PreviewCellScale = 0.72f;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Root scene component anchoring the board origin. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TObjectPtr<USceneComponent> BoardRoot;

	/** Left vertical border wall of the 10x20 playfield enclosure. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TObjectPtr<UStaticMeshComponent> LeftWallMesh;

	/** Right vertical border wall of the 10x20 playfield enclosure. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TObjectPtr<UStaticMeshComponent> RightWallMesh;

	/** Bottom floor border of the 10x20 playfield enclosure. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TObjectPtr<UStaticMeshComponent> BottomWallMesh;

	/** Top trim border of the 10x20 visible playfield enclosure. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TObjectPtr<UStaticMeshComponent> TopWallMesh;

	/** Recessed 2.5D backboard panel behind the playfield cells. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TObjectPtr<UStaticMeshComponent> BackWallMesh;

	/** Lightweight 4-cube cluster beside the left wall showing the Held Tetrimino. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> HoldPreviewMeshes;

	/** Lightweight 4-cube cluster beside the right wall showing the Next Tetrimino. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tetris|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> NextPreviewMeshes;

	/** Cached cube static mesh (/Engine/BasicShapes/Cube) used for walls and blocks. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> BlockCubeMesh;

	/** Cached opaque base material (/Engine/BasicShapes/BasicShapeMaterial) for dynamic piece colors. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> BlockBaseMaterial;

	/** Cached translucent base material (/Game/Materials/M_TetrisGhost) for ghost landing previews. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> GhostBaseMaterial;

	/** Cached opaque dynamic material instances keyed by PieceTypeID (1..7). */
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> PieceMaterials;

	/** Cached translucent ghost dynamic material instances keyed by PieceTypeID (1..7). */
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> GhostPieceMaterials;

	/**
	 * Row-major flat grid of size BoardColumns * TotalRows (10 x 22 = 220).
	 * 0 = empty cell; 1..7 = Tetrimino type ID (I, O, T, S, Z, J, L).
	 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Tetris|Board")
	TArray<int32> GridCells;

	/** Parallel array of runtime 3D cube components for each occupied cell in GridCells. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> LockedBlockMeshes;

private:
	/** Helper to create and configure a non-simulating static mesh component attached to BoardRoot. */
	UStaticMeshComponent* CreateStaticCubeComponent(const FName& ComponentName, UStaticMesh* CubeMesh);

	/** Updates relative locations and scales of all 3D border meshes from CellSize/BorderThickness/BorderDepth. */
	void UpdateBorderEnclosureGeometry();

	/** Positions and colors a 4-cube preview cluster centered at LocalCenter. */
	void UpdatePreviewCluster(
		TArray<TObjectPtr<UStaticMeshComponent>>& ClusterMeshes,
		ETetriminoType PreviewType,
		const FVector& LocalCenter,
		bool bUseGhostMaterial);

	/** Ensures GridCells and LockedBlockMeshes are sized to BoardColumns * TotalRows. */
	void EnsureGridStorageInitialized();

	/** Converts a valid (Col, Row) coordinate into a flat index into GridCells. */
	FORCEINLINE int32 GetCellIndex(int32 Col, int32 Row) const
	{
		return Row * BoardColumns + Col;
	}
};
