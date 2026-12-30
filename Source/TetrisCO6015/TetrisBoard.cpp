// Fill out your copyright notice in the Description page of Project Settings.

#include "TetrisBoard.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ATetrisBoard::ATetrisBoard()
{
	PrimaryActorTick.bCanEverTick = false;

	BoardRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BoardRoot"));
	RootComponent = BoardRoot;

	// Load Unreal's built-in 100x100x100 cube mesh and base materials.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		BlockCubeMesh = CubeMeshFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMatFinder.Succeeded())
	{
		BlockBaseMaterial = BaseMatFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GhostMatFinder(TEXT("/Game/Materials/M_TetrisGhost.M_TetrisGhost"));
	if (GhostMatFinder.Succeeded())
	{
		GhostBaseMaterial = GhostMatFinder.Object;
	}

	LeftWallMesh = CreateStaticCubeComponent(TEXT("LeftWallMesh"), BlockCubeMesh);
	RightWallMesh = CreateStaticCubeComponent(TEXT("RightWallMesh"), BlockCubeMesh);
	BottomWallMesh = CreateStaticCubeComponent(TEXT("BottomWallMesh"), BlockCubeMesh);
	TopWallMesh = CreateStaticCubeComponent(TEXT("TopWallMesh"), BlockCubeMesh);
	BackWallMesh = CreateStaticCubeComponent(TEXT("BackWallMesh"), BlockCubeMesh);

	// Create lightweight 3D preview cube clusters for Hold (left) and Next (right).
	HoldPreviewMeshes.Reserve(PreviewBlockCount);
	NextPreviewMeshes.Reserve(PreviewBlockCount);
	for (int32 Index = 0; Index < PreviewBlockCount; ++Index)
	{
		UStaticMeshComponent* HoldCube = CreateStaticCubeComponent(*FString::Printf(TEXT("HoldPreviewCube_%d"), Index), BlockCubeMesh);
		HoldCube->SetVisibility(false);
		HoldPreviewMeshes.Add(HoldCube);

		UStaticMeshComponent* NextCube = CreateStaticCubeComponent(*FString::Printf(TEXT("NextPreviewCube_%d"), Index), BlockCubeMesh);
		NextCube->SetVisibility(false);
		NextPreviewMeshes.Add(NextCube);
	}

	GridCells.Init(0, BoardColumns * TotalRows);
	UpdateBorderEnclosureGeometry();
}

void ATetrisBoard::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Keep the 3D enclosure synchronized if CellSize or border dimensions are edited in the viewport.
	UpdateBorderEnclosureGeometry();
}

void ATetrisBoard::BeginPlay()
{
	Super::BeginPlay();

	EnsureGridStorageInitialized();

	// Pre-create the 7 opaque and 7 translucent dynamic material instances.
	for (int32 PieceID = 1; PieceID <= 7; ++PieceID)
	{
		GetOrCreatePieceMaterial(PieceID);
		GetOrCreateGhostMaterial(PieceID);
	}

	UpdateHoldPreview(ETetriminoType::None, false);
	UpdateNextPreview(ETetriminoType::None);
}

FVector ATetrisBoard::GridToWorld(int32 Col, int32 Row) const
{
	// Columns are horizontally centered on local Y; rows stack upward from local Z = 0.
	const float LocalY = (static_cast<float>(Col) - static_cast<float>(BoardColumns - 1) * 0.5f) * CellSize;
	const float LocalZ = (static_cast<float>(Row) + 0.5f) * CellSize;
	const FVector LocalCellCenter(0.0f, LocalY, LocalZ);

	return GetActorTransform().TransformPosition(LocalCellCenter);
}

bool ATetrisBoard::IsCellInsideBoard(int32 Col, int32 Row) const
{
	return Col >= 0 && Col < BoardColumns && Row >= 0 && Row < TotalRows;
}

bool ATetrisBoard::IsCellOccupied(int32 Col, int32 Row) const
{
	// Treat cells outside the 10x22 playfield as occupied so pieces cannot escape the board.
	if (!IsCellInsideBoard(Col, Row))
	{
		return true;
	}

	const int32 CellIndex = GetCellIndex(Col, Row);
	return GridCells.IsValidIndex(CellIndex) && GridCells[CellIndex] != 0;
}

void ATetrisBoard::SetCell(int32 Col, int32 Row, int32 PieceTypeID)
{
	if (!IsCellInsideBoard(Col, Row))
	{
		return;
	}

	EnsureGridStorageInitialized();

	const int32 ClampedID = FMath::Clamp(PieceTypeID, 0, 7);
	const int32 CellIndex = GetCellIndex(Col, Row);
	GridCells[CellIndex] = ClampedID;

	// Clearing the cell removes any existing locked block visual component.
	if (ClampedID == 0)
	{
		if (UStaticMeshComponent* ExistingMesh = LockedBlockMeshes[CellIndex])
		{
			ExistingMesh->DestroyComponent();
			LockedBlockMeshes[CellIndex] = nullptr;
		}
		return;
	}

	// Create the locked block mesh component on demand if one does not exist at this cell.
	UStaticMeshComponent* BlockMesh = LockedBlockMeshes[CellIndex];
	if (!BlockMesh)
	{
		BlockMesh = NewObject<UStaticMeshComponent>(this);
		BlockMesh->SetupAttachment(BoardRoot);

		if (BlockCubeMesh)
		{
			BlockMesh->SetStaticMesh(BlockCubeMesh);
		}

		// Locked blocks are strictly grid-driven: never simulate physics or generate collisions.
		BlockMesh->SetSimulatePhysics(false);
		BlockMesh->SetEnableGravity(false);
		BlockMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BlockMesh->SetGenerateOverlapEvents(false);
		BlockMesh->RegisterComponent();

		LockedBlockMeshes[CellIndex] = BlockMesh;
	}

	constexpr float CubeBaseSize = 100.0f;
	const float UniformScale = (CellSize * BlockVisualScale) / CubeBaseSize;

	BlockMesh->SetWorldLocation(GridToWorld(Col, Row));
	BlockMesh->SetRelativeScale3D(FVector(UniformScale));
	BlockMesh->SetVisibility(Row < VisibleRows);

	if (UMaterialInstanceDynamic* PieceMat = GetOrCreatePieceMaterial(ClampedID))
	{
		BlockMesh->SetMaterial(0, PieceMat);
	}
}

int32 ATetrisBoard::GetCell(int32 Col, int32 Row) const
{
	if (!IsCellInsideBoard(Col, Row))
	{
		return 0;
	}

	const int32 CellIndex = GetCellIndex(Col, Row);
	return GridCells.IsValidIndex(CellIndex) ? GridCells[CellIndex] : 0;
}

int32 ATetrisBoard::ClearFullLines()
{
	EnsureGridStorageInitialized();

	int32 LinesCleared = 0;
	int32 WriteRow = 0;

	// Single bottom-to-top compaction pass: clear full rows and shift surviving rows downward.
	for (int32 ReadRow = 0; ReadRow < TotalRows; ++ReadRow)
	{
		bool bRowIsFull = true;
		for (int32 Col = 0; Col < BoardColumns; ++Col)
		{
			if (GridCells[GetCellIndex(Col, ReadRow)] == 0)
			{
				bRowIsFull = false;
				break;
			}
		}

		if (bRowIsFull)
		{
			++LinesCleared;

			for (int32 Col = 0; Col < BoardColumns; ++Col)
			{
				const int32 ReadIndex = GetCellIndex(Col, ReadRow);
				GridCells[ReadIndex] = 0;

				if (UStaticMeshComponent* ClearedMesh = LockedBlockMeshes[ReadIndex])
				{
					ClearedMesh->DestroyComponent();
					LockedBlockMeshes[ReadIndex] = nullptr;
				}
			}
		}
		else
		{
			if (WriteRow != ReadRow)
			{
				for (int32 Col = 0; Col < BoardColumns; ++Col)
				{
					const int32 ReadIndex = GetCellIndex(Col, ReadRow);
					const int32 WriteIndex = GetCellIndex(Col, WriteRow);

					GridCells[WriteIndex] = GridCells[ReadIndex];
					GridCells[ReadIndex] = 0;

					UStaticMeshComponent* MovedMesh = LockedBlockMeshes[ReadIndex];
					LockedBlockMeshes[WriteIndex] = MovedMesh;
					LockedBlockMeshes[ReadIndex] = nullptr;

					if (MovedMesh)
					{
						MovedMesh->SetWorldLocation(GridToWorld(Col, WriteRow));
						MovedMesh->SetVisibility(WriteRow < VisibleRows);
					}
				}
			}

			++WriteRow;
		}
	}

	return LinesCleared;
}

void ATetrisBoard::ClearBoard()
{
	for (TObjectPtr<UStaticMeshComponent>& BlockMesh : LockedBlockMeshes)
	{
		if (BlockMesh)
		{
			BlockMesh->DestroyComponent();
			BlockMesh = nullptr;
		}
	}

	GridCells.Init(0, BoardColumns * TotalRows);
	LockedBlockMeshes.Init(nullptr, BoardColumns * TotalRows);
}

void ATetrisBoard::ClearGrid()
{
	ClearBoard();
}

void ATetrisBoard::UpdateHoldPreview(ETetriminoType HeldType, bool bLockedOut)
{
	const float HalfWidth = static_cast<float>(BoardColumns) * CellSize * 0.5f;
	const float VisibleHeight = static_cast<float>(VisibleRows) * CellSize;
	const FVector LeftPreviewCenter(0.0f, -HalfWidth - BorderThickness - PreviewSideOffset, VisibleHeight - (CellSize * 2.5f));

	UpdatePreviewCluster(HoldPreviewMeshes, HeldType, LeftPreviewCenter, bLockedOut);
}

void ATetrisBoard::UpdateNextPreview(ETetriminoType NextType)
{
	const float HalfWidth = static_cast<float>(BoardColumns) * CellSize * 0.5f;
	const float VisibleHeight = static_cast<float>(VisibleRows) * CellSize;
	const FVector RightPreviewCenter(0.0f, HalfWidth + BorderThickness + PreviewSideOffset, VisibleHeight - (CellSize * 2.5f));

	UpdatePreviewCluster(NextPreviewMeshes, NextType, RightPreviewCenter, false);
}

UMaterialInstanceDynamic* ATetrisBoard::GetOrCreatePieceMaterial(int32 PieceTypeID)
{
	if (PieceTypeID < 1 || PieceTypeID > 7)
	{
		return nullptr;
	}

	if (TObjectPtr<UMaterialInstanceDynamic>* FoundMat = PieceMaterials.Find(PieceTypeID))
	{
		if (*FoundMat)
		{
			return *FoundMat;
		}
	}

	if (!BlockBaseMaterial)
	{
		BlockBaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}

	if (!BlockBaseMaterial)
	{
		return nullptr;
	}

	UMaterialInstanceDynamic* DynamicMat = UMaterialInstanceDynamic::Create(BlockBaseMaterial, this);
	if (DynamicMat)
	{
		DynamicMat->SetVectorParameterValue(TEXT("Color"), FTetrisPieceData::GetColorForPieceID(PieceTypeID));
		DynamicMat->SetScalarParameterValue(TEXT("Roughness"), 0.35f);
		PieceMaterials.Add(PieceTypeID, DynamicMat);
	}

	return DynamicMat;
}

UMaterialInstanceDynamic* ATetrisBoard::GetOrCreateGhostMaterial(int32 PieceTypeID)
{
	if (PieceTypeID < 1 || PieceTypeID > 7)
	{
		return nullptr;
	}

	if (TObjectPtr<UMaterialInstanceDynamic>* FoundMat = GhostPieceMaterials.Find(PieceTypeID))
	{
		if (*FoundMat)
		{
			return *FoundMat;
		}
	}

	if (!GhostBaseMaterial)
	{
		GhostBaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_TetrisGhost.M_TetrisGhost"));
	}

	UMaterialInterface* BaseMat = GhostBaseMaterial ? GhostBaseMaterial.Get() : BlockBaseMaterial.Get();
	if (!BaseMat)
	{
		return nullptr;
	}

	UMaterialInstanceDynamic* DynamicMat = UMaterialInstanceDynamic::Create(BaseMat, this);
	if (DynamicMat)
	{
		DynamicMat->SetVectorParameterValue(TEXT("Color"), FTetrisPieceData::GetColorForPieceID(PieceTypeID));
		DynamicMat->SetScalarParameterValue(TEXT("Opacity"), GhostOpacity);
		GhostPieceMaterials.Add(PieceTypeID, DynamicMat);
	}

	return DynamicMat;
}

UStaticMeshComponent* ATetrisBoard::CreateStaticCubeComponent(const FName& ComponentName, UStaticMesh* CubeMesh)
{
	UStaticMeshComponent* CubeComp = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
	CubeComp->SetupAttachment(BoardRoot);

	if (CubeMesh)
	{
		CubeComp->SetStaticMesh(CubeMesh);
	}

	// All board and preview geometry is purely visual/grid-driven; never simulate physics.
	CubeComp->SetSimulatePhysics(false);
	CubeComp->SetEnableGravity(false);
	CubeComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CubeComp->SetGenerateOverlapEvents(false);

	return CubeComp;
}

void ATetrisBoard::UpdateBorderEnclosureGeometry()
{
	// /Engine/BasicShapes/Cube has a base size of 100 Unreal units on each axis.
	constexpr float CubeBaseSize = 100.0f;

	const float PlayfieldWidth = static_cast<float>(BoardColumns) * CellSize;
	const float VisibleHeight = static_cast<float>(VisibleRows) * CellSize;
	const float HalfWidth = PlayfieldWidth * 0.5f;
	const float HalfBorder = BorderThickness * 0.5f;
	const float OuterWidth = PlayfieldWidth + (BorderThickness * 2.0f);
	const float OuterHeight = VisibleHeight + (BorderThickness * 2.0f);
	const float BackWallThickness = BorderThickness * 0.5f;

	if (LeftWallMesh)
	{
		LeftWallMesh->SetRelativeLocation(FVector(0.0f, -HalfWidth - HalfBorder, VisibleHeight * 0.5f));
		LeftWallMesh->SetRelativeScale3D(FVector(
			BorderDepth / CubeBaseSize,
			BorderThickness / CubeBaseSize,
			VisibleHeight / CubeBaseSize));
	}

	if (RightWallMesh)
	{
		RightWallMesh->SetRelativeLocation(FVector(0.0f, HalfWidth + HalfBorder, VisibleHeight * 0.5f));
		RightWallMesh->SetRelativeScale3D(FVector(
			BorderDepth / CubeBaseSize,
			BorderThickness / CubeBaseSize,
			VisibleHeight / CubeBaseSize));
	}

	if (BottomWallMesh)
	{
		BottomWallMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -HalfBorder));
		BottomWallMesh->SetRelativeScale3D(FVector(
			BorderDepth / CubeBaseSize,
			OuterWidth / CubeBaseSize,
			BorderThickness / CubeBaseSize));
	}

	if (TopWallMesh)
	{
		TopWallMesh->SetRelativeLocation(FVector(0.0f, 0.0f, VisibleHeight + HalfBorder));
		TopWallMesh->SetRelativeScale3D(FVector(
			BorderDepth / CubeBaseSize,
			OuterWidth / CubeBaseSize,
			BorderThickness / CubeBaseSize));
	}

	if (BackWallMesh)
	{
		// Place the backboard flush behind the side/top/bottom walls to prevent overlapping faces.
		const float BackWallCenterX = (BorderDepth * 0.5f) + (BackWallThickness * 0.5f);
		BackWallMesh->SetRelativeLocation(FVector(BackWallCenterX, 0.0f, VisibleHeight * 0.5f));
		BackWallMesh->SetRelativeScale3D(FVector(
			BackWallThickness / CubeBaseSize,
			OuterWidth / CubeBaseSize,
			OuterHeight / CubeBaseSize));
	}
}

void ATetrisBoard::UpdatePreviewCluster(
	TArray<TObjectPtr<UStaticMeshComponent>>& ClusterMeshes,
	ETetriminoType PreviewType,
	const FVector& LocalCenter,
	bool bUseGhostMaterial)
{
	if (PreviewType == ETetriminoType::None)
	{
		for (UStaticMeshComponent* CubeMesh : ClusterMeshes)
		{
			if (CubeMesh)
			{
				CubeMesh->SetVisibility(false);
			}
		}
		return;
	}

	TArray<FIntPoint> Offsets;
	FTetrisPieceData::GetShapeOffsets(PreviewType, 0, Offsets);
	if (Offsets.IsEmpty())
	{
		return;
	}

	// Compute shape bounding-box center so every Tetrimino sits neatly centered in its preview slot.
	int32 MinCol = Offsets[0].X;
	int32 MaxCol = Offsets[0].X;
	int32 MinRow = Offsets[0].Y;
	int32 MaxRow = Offsets[0].Y;
	for (const FIntPoint& Offset : Offsets)
	{
		MinCol = FMath::Min(MinCol, Offset.X);
		MaxCol = FMath::Max(MaxCol, Offset.X);
		MinRow = FMath::Min(MinRow, Offset.Y);
		MaxRow = FMath::Max(MaxRow, Offset.Y);
	}

	const float CenterCol = (static_cast<float>(MinCol) + static_cast<float>(MaxCol)) * 0.5f;
	const float CenterRow = (static_cast<float>(MinRow) + static_cast<float>(MaxRow)) * 0.5f;

	constexpr float CubeBaseSize = 100.0f;
	const float PreviewStep = CellSize * PreviewCellScale;
	const float UniformScale = (PreviewStep * BlockVisualScale) / CubeBaseSize;

	const int32 PieceID = static_cast<int32>(PreviewType);
	UMaterialInstanceDynamic* PreviewMat = bUseGhostMaterial
		? GetOrCreateGhostMaterial(PieceID)
		: GetOrCreatePieceMaterial(PieceID);

	for (int32 Index = 0; Index < ClusterMeshes.Num(); ++Index)
	{
		UStaticMeshComponent* CubeMesh = ClusterMeshes[Index];
		if (!CubeMesh)
		{
			continue;
		}

		if (Offsets.IsValidIndex(Index))
		{
			const float OffsetY = (static_cast<float>(Offsets[Index].X) - CenterCol) * PreviewStep;
			const float OffsetZ = (static_cast<float>(Offsets[Index].Y) - CenterRow) * PreviewStep;
			const FVector LocalPos = LocalCenter + FVector(0.0f, OffsetY, OffsetZ);

			CubeMesh->SetRelativeLocation(LocalPos);
			CubeMesh->SetRelativeScale3D(FVector(UniformScale));
			CubeMesh->SetCastShadow(!bUseGhostMaterial);
			if (PreviewMat)
			{
				CubeMesh->SetMaterial(0, PreviewMat);
			}
			CubeMesh->SetVisibility(true);
		}
		else
		{
			CubeMesh->SetVisibility(false);
		}
	}
}

void ATetrisBoard::EnsureGridStorageInitialized()
{
	const int32 TotalCells = BoardColumns * TotalRows;
	if (GridCells.Num() != TotalCells)
	{
		GridCells.Init(0, TotalCells);
	}
	if (LockedBlockMeshes.Num() != TotalCells)
	{
		LockedBlockMeshes.Init(nullptr, TotalCells);
	}
}
