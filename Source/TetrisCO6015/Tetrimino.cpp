// Fill out your copyright notice in the Description page of Project Settings.

#include "Tetrimino.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TetrisBoard.h"
#include "UObject/ConstructorHelpers.h"

ATetrimino::ATetrimino()
{
	PrimaryActorTick.bCanEverTick = false;

	PieceRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PieceRoot"));
	RootComponent = PieceRoot;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		BlockCubeMesh = CubeMeshFinder.Object;
	}

	BlockMeshes.Reserve(NumBlocks);
	GhostBlockMeshes.Reserve(NumBlocks);

	for (int32 BlockIndex = 0; BlockIndex < NumBlocks; ++BlockIndex)
	{
		// Active falling cube component
		const FName CompName(*FString::Printf(TEXT("BlockMesh_%d"), BlockIndex));
		UStaticMeshComponent* BlockMesh = CreateDefaultSubobject<UStaticMeshComponent>(CompName);
		BlockMesh->SetupAttachment(PieceRoot);

		if (BlockCubeMesh)
		{
			BlockMesh->SetStaticMesh(BlockCubeMesh);
		}

		// Active Tetriminos are strictly grid-driven; disable physics simulation and collision.
		BlockMesh->SetSimulatePhysics(false);
		BlockMesh->SetEnableGravity(false);
		BlockMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BlockMesh->SetGenerateOverlapEvents(false);
		BlockMeshes.Add(BlockMesh);

		// Translucent ghost landing preview cube component
		const FName GhostCompName(*FString::Printf(TEXT("GhostBlockMesh_%d"), BlockIndex));
		UStaticMeshComponent* GhostMesh = CreateDefaultSubobject<UStaticMeshComponent>(GhostCompName);
		GhostMesh->SetupAttachment(PieceRoot);

		if (BlockCubeMesh)
		{
			GhostMesh->SetStaticMesh(BlockCubeMesh);
		}

		GhostMesh->SetSimulatePhysics(false);
		GhostMesh->SetEnableGravity(false);
		GhostMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GhostMesh->SetGenerateOverlapEvents(false);
		GhostMesh->SetCastShadow(false);
		GhostMesh->SetVisibility(false);
		GhostBlockMeshes.Add(GhostMesh);
	}
}

bool ATetrimino::InitializePiece(ATetrisBoard* InBoard, ETetriminoType InType, FIntPoint SpawnOrigin)
{
	Board = InBoard;
	PieceType = InType;
	GridOrigin = SpawnOrigin;
	GhostGridOrigin = SpawnOrigin;
	RotationState = 0;

	if (!Board.IsValid() || PieceType == ETetriminoType::None)
	{
		SetPieceVisible(false);
		return false;
	}

	ApplyPieceMaterial();

	const bool bCanSpawn = CanPlaceAt(GridOrigin, RotationState);
	bIsPieceVisible = true;
	UpdateBlockVisuals();

	return bCanSpawn;
}

bool ATetrimino::TryMove(int32 DeltaCol, int32 DeltaRow)
{
	const FIntPoint CandidateOrigin(GridOrigin.X + DeltaCol, GridOrigin.Y + DeltaRow);
	if (!CanPlaceAt(CandidateOrigin, RotationState))
	{
		return false;
	}

	GridOrigin = CandidateOrigin;
	UpdateBlockVisuals();
	return true;
}

bool ATetrimino::TryRotate(bool bClockwise)
{
	if (!Board.IsValid() || PieceType == ETetriminoType::None)
	{
		return false;
	}

	const int32 TargetRotation = bClockwise ? ((RotationState + 1) % 4) : ((RotationState + 3) % 4);

	TArray<FIntPoint> KickOffsets;
	FTetrisPieceData::GetWallKickOffsets(PieceType, RotationState, TargetRotation, KickOffsets);

	for (const FIntPoint& KickOffset : KickOffsets)
	{
		const FIntPoint CandidateOrigin = GridOrigin + KickOffset;
		if (CanPlaceAt(CandidateOrigin, TargetRotation))
		{
			GridOrigin = CandidateOrigin;
			RotationState = TargetRotation;
			UpdateBlockVisuals();
			return true;
		}
	}

	return false;
}

int32 ATetrimino::HardDrop()
{
	int32 RowsDropped = 0;
	while (CanPlaceAt(FIntPoint(GridOrigin.X, GridOrigin.Y - 1), RotationState))
	{
		--GridOrigin.Y;
		++RowsDropped;
	}

	if (RowsDropped > 0)
	{
		UpdateBlockVisuals();
	}

	return RowsDropped;
}

bool ATetrimino::IsRestingOnSurface() const
{
	return !CanPlaceAt(FIntPoint(GridOrigin.X, GridOrigin.Y - 1), RotationState);
}

void ATetrimino::LockToBoard()
{
	if (!Board.IsValid() || PieceType == ETetriminoType::None)
	{
		return;
	}

	const int32 PieceTypeID = static_cast<int32>(PieceType);
	const TArray<FIntPoint> Cells = GetOccupiedCells();
	for (const FIntPoint& Cell : Cells)
	{
		Board->SetCell(Cell.X, Cell.Y, PieceTypeID);
	}
}

TArray<FIntPoint> ATetrimino::GetOccupiedCells() const
{
	TArray<FIntPoint> Offsets;
	FTetrisPieceData::GetShapeOffsets(PieceType, RotationState, Offsets);

	TArray<FIntPoint> Cells;
	Cells.Reserve(Offsets.Num());
	for (const FIntPoint& Offset : Offsets)
	{
		Cells.Add(GridOrigin + Offset);
	}

	return Cells;
}

FIntPoint ATetrimino::CalculateGhostOrigin() const
{
	FIntPoint LandingOrigin = GridOrigin;
	if (!Board.IsValid() || PieceType == ETetriminoType::None)
	{
		return LandingOrigin;
	}

	while (CanPlaceAt(FIntPoint(LandingOrigin.X, LandingOrigin.Y - 1), RotationState))
	{
		--LandingOrigin.Y;
	}

	return LandingOrigin;
}

void ATetrimino::SetPieceVisible(bool bVisible)
{
	bIsPieceVisible = bVisible;

	for (UStaticMeshComponent* BlockMesh : BlockMeshes)
	{
		if (BlockMesh)
		{
			BlockMesh->SetVisibility(bVisible);
		}
	}

	if (!bVisible)
	{
		for (UStaticMeshComponent* GhostMesh : GhostBlockMeshes)
		{
			if (GhostMesh)
			{
				GhostMesh->SetVisibility(false);
			}
		}
	}
	else
	{
		UpdateGhostVisuals();
	}
}

void ATetrimino::SetGhostVisible(bool bVisible)
{
	bShowGhost = bVisible;
	UpdateGhostVisuals();
}

bool ATetrimino::CanPlaceAt(FIntPoint TestOrigin, int32 TestRotation) const
{
	if (!Board.IsValid() || PieceType == ETetriminoType::None)
	{
		return false;
	}

	TArray<FIntPoint> Offsets;
	FTetrisPieceData::GetShapeOffsets(PieceType, TestRotation, Offsets);

	for (const FIntPoint& Offset : Offsets)
	{
		const int32 CellCol = TestOrigin.X + Offset.X;
		const int32 CellRow = TestOrigin.Y + Offset.Y;

		if (!Board->IsCellInsideBoard(CellCol, CellRow) || Board->IsCellOccupied(CellCol, CellRow))
		{
			return false;
		}
	}

	return true;
}

void ATetrimino::UpdateBlockVisuals()
{
	if (!Board.IsValid())
	{
		return;
	}

	constexpr float CubeBaseSize = 100.0f;
	const float UniformScale = (Board->CellSize * Board->BlockVisualScale) / CubeBaseSize;
	const FRotator BoardRotation = Board->GetActorRotation();

	const TArray<FIntPoint> Cells = GetOccupiedCells();
	for (int32 Index = 0; Index < BlockMeshes.Num(); ++Index)
	{
		UStaticMeshComponent* BlockMesh = BlockMeshes[Index];
		if (!BlockMesh)
		{
			continue;
		}

		if (Cells.IsValidIndex(Index))
		{
			const FIntPoint& Cell = Cells[Index];
			const FVector WorldPos = Board->GridToWorld(Cell.X, Cell.Y);

			BlockMesh->SetWorldLocationAndRotation(WorldPos, BoardRotation);
			BlockMesh->SetWorldScale3D(FVector(UniformScale));
			// Hide blocks positioned inside the 2 hidden top spawn rows so they do not clip the top border.
			BlockMesh->SetVisibility(bIsPieceVisible && Cell.Y < ATetrisBoard::VisibleRows);
		}
		else
		{
			BlockMesh->SetVisibility(false);
		}
	}

	UpdateGhostVisuals();
}

void ATetrimino::UpdateGhostVisuals()
{
	if (!Board.IsValid() || PieceType == ETetriminoType::None)
	{
		for (UStaticMeshComponent* GhostMesh : GhostBlockMeshes)
		{
			if (GhostMesh)
			{
				GhostMesh->SetVisibility(false);
			}
		}
		return;
	}

	GhostGridOrigin = CalculateGhostOrigin();

	// Hide ghost preview if piece is hidden, disabled, or already resting at its landing row.
	const bool bShouldRenderGhost = bIsPieceVisible && bShowGhost && (GhostGridOrigin != GridOrigin);

	TArray<FIntPoint> Offsets;
	FTetrisPieceData::GetShapeOffsets(PieceType, RotationState, Offsets);

	constexpr float CubeBaseSize = 100.0f;
	const float UniformScale = (Board->CellSize * Board->BlockVisualScale) / CubeBaseSize;
	const FRotator BoardRotation = Board->GetActorRotation();

	for (int32 Index = 0; Index < GhostBlockMeshes.Num(); ++Index)
	{
		UStaticMeshComponent* GhostMesh = GhostBlockMeshes[Index];
		if (!GhostMesh)
		{
			continue;
		}

		if (bShouldRenderGhost && Offsets.IsValidIndex(Index))
		{
			const FIntPoint GhostCell = GhostGridOrigin + Offsets[Index];
			const FVector WorldPos = Board->GridToWorld(GhostCell.X, GhostCell.Y);

			GhostMesh->SetWorldLocationAndRotation(WorldPos, BoardRotation);
			GhostMesh->SetWorldScale3D(FVector(UniformScale));
			GhostMesh->SetVisibility(GhostCell.Y < ATetrisBoard::VisibleRows);
		}
		else
		{
			GhostMesh->SetVisibility(false);
		}
	}
}

void ATetrimino::ApplyPieceMaterial()
{
	if (!Board.IsValid())
	{
		return;
	}

	const int32 PieceID = static_cast<int32>(PieceType);
	UMaterialInstanceDynamic* PieceMat = Board->GetOrCreatePieceMaterial(PieceID);
	UMaterialInstanceDynamic* GhostMat = Board->GetOrCreateGhostMaterial(PieceID);

	if (PieceMat)
	{
		for (UStaticMeshComponent* BlockMesh : BlockMeshes)
		{
			if (BlockMesh)
			{
				BlockMesh->SetMaterial(0, PieceMat);
			}
		}
	}

	if (GhostMat)
	{
		for (UStaticMeshComponent* GhostMesh : GhostBlockMeshes)
		{
			if (GhostMesh)
			{
				GhostMesh->SetMaterial(0, GhostMat);
			}
		}
	}
}
