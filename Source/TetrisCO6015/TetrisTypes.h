// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TetrisTypes.generated.h"

/**
 * Identifies the 7 standard Tetris Tetrimino shapes (1..7) plus None (0) for empty grid cells.
 * Values map 1-to-1 with ATetrisBoard::GridCells PieceTypeID entries.
 */
UENUM(BlueprintType)
enum class ETetriminoType : uint8
{
	None = 0 UMETA(DisplayName = "None"),
	I    = 1 UMETA(DisplayName = "I (Cyan)"),
	O    = 2 UMETA(DisplayName = "O (Yellow)"),
	T    = 3 UMETA(DisplayName = "T (Purple)"),
	S    = 4 UMETA(DisplayName = "S (Green)"),
	Z    = 5 UMETA(DisplayName = "Z (Red)"),
	J    = 6 UMETA(DisplayName = "J (Blue)"),
	L    = 7 UMETA(DisplayName = "L (Orange)")
};

/**
 * Static lookup data for Tetrimino colors, standard SRS 4-state shapes,
 * spawn positions, and official SRS wall-kick offset tables.
 *
 * Grid coordinate convention matches ATetrisBoard:
 *   X = Column offset (+1 is right)
 *   Y = Row offset    (+1 is up)
 *
 * Rotation states:
 *   0 = Spawn (North)
 *   1 = R     (Clockwise 90 degrees / East)
 *   2 = 2     (180 degrees / South)
 *   3 = L     (Counter-Clockwise 90 degrees / West)
 */
struct FTetrisPieceData
{
	/** Returns the distinct guideline display color for a given Tetrimino type (sRGB -> Linear). */
	static FLinearColor GetColorForType(ETetriminoType Type)
	{
		switch (Type)
		{
		case ETetriminoType::I: return FLinearColor::FromSRGBColor(FColor(  0, 195, 230)); // Cyan
		case ETetriminoType::O: return FLinearColor::FromSRGBColor(FColor(240, 210,   0)); // Yellow
		case ETetriminoType::T: return FLinearColor::FromSRGBColor(FColor(140,  15, 220)); // Purple
		case ETetriminoType::S: return FLinearColor::FromSRGBColor(FColor( 15, 195,  35)); // Green
		case ETetriminoType::Z: return FLinearColor::FromSRGBColor(FColor(225,  15,  15)); // Red
		case ETetriminoType::J: return FLinearColor::FromSRGBColor(FColor( 15,  55, 235)); // Blue
		case ETetriminoType::L: return FLinearColor::FromSRGBColor(FColor(240,  95,   0)); // Orange
		default:                return FLinearColor::White;
		}
	}

	/** Convenience overload accepting an integer PieceTypeID (1..7). */
	static FLinearColor GetColorForPieceID(int32 PieceTypeID)
	{
		if (PieceTypeID >= 1 && PieceTypeID <= 7)
		{
			return GetColorForType(static_cast<ETetriminoType>(PieceTypeID));
		}
		return FLinearColor::White;
	}

	/**
	 * Returns the spawn grid origin (Col, Row) centered at the top of the 10x20 visible board.
	 * I spawns at (4, 19) so its horizontal bar sits in Row 19 (cols 3..6).
	 * Two-row shapes (O, T, S, Z, J, L) spawn at (4, 18) so their top edge sits flush in Row 19.
	 */
	static FIntPoint GetSpawnOrigin(ETetriminoType Type)
	{
		if (Type == ETetriminoType::I)
		{
			return FIntPoint(4, 19);
		}
		return FIntPoint(4, 18);
	}

	/**
	 * Fills OutOffsets with the 4 local (dCol, dRow) cell offsets for the given
	 * Tetrimino type and SRS rotation state (0..3).
	 */
	static void GetShapeOffsets(ETetriminoType Type, int32 RotationState, TArray<FIntPoint>& OutOffsets)
	{
		const int32 State = ((RotationState % 4) + 4) % 4;
		OutOffsets.Reset(4);

		switch (Type)
		{
		case ETetriminoType::I:
			switch (State)
			{
			case 0: OutOffsets = { FIntPoint(-1,  0), FIntPoint( 0,  0), FIntPoint( 1,  0), FIntPoint( 2,  0) }; break;
			case 1: OutOffsets = { FIntPoint( 1,  1), FIntPoint( 1,  0), FIntPoint( 1, -1), FIntPoint( 1, -2) }; break;
			case 2: OutOffsets = { FIntPoint( 2, -1), FIntPoint( 1, -1), FIntPoint( 0, -1), FIntPoint(-1, -1) }; break;
			case 3: OutOffsets = { FIntPoint( 0, -2), FIntPoint( 0, -1), FIntPoint( 0,  0), FIntPoint( 0,  1) }; break;
			}
			break;

		case ETetriminoType::O:
			// O-piece keeps a stable 2x2 footprint across all 4 rotation states.
			OutOffsets = { FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(1, 1) };
			break;

		case ETetriminoType::T:
			switch (State)
			{
			case 0: OutOffsets = { FIntPoint(-1,  0), FIntPoint( 0,  0), FIntPoint( 1,  0), FIntPoint( 0,  1) }; break;
			case 1: OutOffsets = { FIntPoint( 0,  1), FIntPoint( 0,  0), FIntPoint( 0, -1), FIntPoint( 1,  0) }; break;
			case 2: OutOffsets = { FIntPoint( 1,  0), FIntPoint( 0,  0), FIntPoint(-1,  0), FIntPoint( 0, -1) }; break;
			case 3: OutOffsets = { FIntPoint( 0, -1), FIntPoint( 0,  0), FIntPoint( 0,  1), FIntPoint(-1,  0) }; break;
			}
			break;

		case ETetriminoType::S:
			switch (State)
			{
			case 0: OutOffsets = { FIntPoint(-1,  0), FIntPoint( 0,  0), FIntPoint( 0,  1), FIntPoint( 1,  1) }; break;
			case 1: OutOffsets = { FIntPoint( 0,  1), FIntPoint( 0,  0), FIntPoint( 1,  0), FIntPoint( 1, -1) }; break;
			case 2: OutOffsets = { FIntPoint( 1,  0), FIntPoint( 0,  0), FIntPoint( 0, -1), FIntPoint(-1, -1) }; break;
			case 3: OutOffsets = { FIntPoint( 0, -1), FIntPoint( 0,  0), FIntPoint(-1,  0), FIntPoint(-1,  1) }; break;
			}
			break;

		case ETetriminoType::Z:
			switch (State)
			{
			case 0: OutOffsets = { FIntPoint(-1,  1), FIntPoint( 0,  1), FIntPoint( 0,  0), FIntPoint( 1,  0) }; break;
			case 1: OutOffsets = { FIntPoint( 1,  1), FIntPoint( 1,  0), FIntPoint( 0,  0), FIntPoint( 0, -1) }; break;
			case 2: OutOffsets = { FIntPoint( 1, -1), FIntPoint( 0, -1), FIntPoint( 0,  0), FIntPoint(-1,  0) }; break;
			case 3: OutOffsets = { FIntPoint(-1, -1), FIntPoint(-1,  0), FIntPoint( 0,  0), FIntPoint( 0,  1) }; break;
			}
			break;

		case ETetriminoType::J:
			switch (State)
			{
			case 0: OutOffsets = { FIntPoint(-1,  1), FIntPoint(-1,  0), FIntPoint( 0,  0), FIntPoint( 1,  0) }; break;
			case 1: OutOffsets = { FIntPoint( 1,  1), FIntPoint( 0,  1), FIntPoint( 0,  0), FIntPoint( 0, -1) }; break;
			case 2: OutOffsets = { FIntPoint( 1, -1), FIntPoint( 1,  0), FIntPoint( 0,  0), FIntPoint(-1,  0) }; break;
			case 3: OutOffsets = { FIntPoint(-1, -1), FIntPoint( 0, -1), FIntPoint( 0,  0), FIntPoint( 0,  1) }; break;
			}
			break;

		case ETetriminoType::L:
			switch (State)
			{
			case 0: OutOffsets = { FIntPoint(-1,  0), FIntPoint( 0,  0), FIntPoint( 1,  0), FIntPoint( 1,  1) }; break;
			case 1: OutOffsets = { FIntPoint( 0,  1), FIntPoint( 0,  0), FIntPoint( 0, -1), FIntPoint( 1, -1) }; break;
			case 2: OutOffsets = { FIntPoint( 1,  0), FIntPoint( 0,  0), FIntPoint(-1,  0), FIntPoint(-1, -1) }; break;
			case 3: OutOffsets = { FIntPoint( 0, -1), FIntPoint( 0,  0), FIntPoint( 0,  1), FIntPoint(-1,  1) }; break;
			}
			break;

		default:
			break;
		}
	}

	/**
	 * Fills OutKickOffsets with the ordered Super Rotation System (SRS) wall-kick test offsets
	 * for rotating from FromState to ToState (+X = right, +Y = up).
	 */
	static void GetWallKickOffsets(ETetriminoType Type, int32 FromState, int32 ToState, TArray<FIntPoint>& OutKickOffsets)
	{
		const int32 From = ((FromState % 4) + 4) % 4;
		const int32 To = ((ToState % 4) + 4) % 4;
		OutKickOffsets.Reset(5);

		if (Type == ETetriminoType::O)
		{
			OutKickOffsets = { FIntPoint(0, 0) };
			return;
		}

		if (Type == ETetriminoType::I)
		{
			// Official SRS I-piece wall kick table
			if (From == 0 && To == 1)      OutKickOffsets = { FIntPoint(0, 0), FIntPoint(-2, 0), FIntPoint( 1, 0), FIntPoint(-2, -1), FIntPoint( 1,  2) };
			else if (From == 1 && To == 0) OutKickOffsets = { FIntPoint(0, 0), FIntPoint( 2, 0), FIntPoint(-1, 0), FIntPoint( 2,  1), FIntPoint(-1, -2) };
			else if (From == 1 && To == 2) OutKickOffsets = { FIntPoint(0, 0), FIntPoint(-1, 0), FIntPoint( 2, 0), FIntPoint(-1,  2), FIntPoint( 2, -1) };
			else if (From == 2 && To == 1) OutKickOffsets = { FIntPoint(0, 0), FIntPoint( 1, 0), FIntPoint(-2, 0), FIntPoint( 1, -2), FIntPoint(-2,  1) };
			else if (From == 2 && To == 3) OutKickOffsets = { FIntPoint(0, 0), FIntPoint( 2, 0), FIntPoint(-1, 0), FIntPoint( 2,  1), FIntPoint(-1, -2) };
			else if (From == 3 && To == 2) OutKickOffsets = { FIntPoint(0, 0), FIntPoint(-2, 0), FIntPoint( 1, 0), FIntPoint(-2, -1), FIntPoint( 1,  2) };
			else if (From == 3 && To == 0) OutKickOffsets = { FIntPoint(0, 0), FIntPoint( 1, 0), FIntPoint(-2, 0), FIntPoint( 1, -2), FIntPoint(-2,  1) };
			else if (From == 0 && To == 3) OutKickOffsets = { FIntPoint(0, 0), FIntPoint(-1, 0), FIntPoint( 2, 0), FIntPoint(-1,  2), FIntPoint( 2, -1) };
			else                           OutKickOffsets = { FIntPoint(0, 0) };
			return;
		}

		// Official SRS J, L, S, T, Z wall kick table
		if (From == 0 && To == 1)      OutKickOffsets = { FIntPoint(0, 0), FIntPoint(-1, 0), FIntPoint(-1,  1), FIntPoint(0, -2), FIntPoint(-1, -2) };
		else if (From == 1 && To == 0) OutKickOffsets = { FIntPoint(0, 0), FIntPoint( 1, 0), FIntPoint( 1, -1), FIntPoint(0,  2), FIntPoint( 1,  2) };
		else if (From == 1 && To == 2) OutKickOffsets = { FIntPoint(0, 0), FIntPoint( 1, 0), FIntPoint( 1, -1), FIntPoint(0,  2), FIntPoint( 1,  2) };
		else if (From == 2 && To == 1) OutKickOffsets = { FIntPoint(0, 0), FIntPoint(-1, 0), FIntPoint(-1,  1), FIntPoint(0, -2), FIntPoint(-1, -2) };
		else if (From == 2 && To == 3) OutKickOffsets = { FIntPoint(0, 0), FIntPoint( 1, 0), FIntPoint( 1,  1), FIntPoint(0, -2), FIntPoint( 1, -2) };
		else if (From == 3 && To == 2) OutKickOffsets = { FIntPoint(0, 0), FIntPoint(-1, 0), FIntPoint(-1, -1), FIntPoint(0,  2), FIntPoint(-1,  2) };
		else if (From == 3 && To == 0) OutKickOffsets = { FIntPoint(0, 0), FIntPoint(-1, 0), FIntPoint(-1, -1), FIntPoint(0,  2), FIntPoint(-1,  2) };
		else if (From == 0 && To == 3) OutKickOffsets = { FIntPoint(0, 0), FIntPoint( 1, 0), FIntPoint( 1,  1), FIntPoint(0, -2), FIntPoint( 1, -2) };
		else                           OutKickOffsets = { FIntPoint(0, 0) };
	}
};
