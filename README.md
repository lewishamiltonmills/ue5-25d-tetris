# 2.5D Tetris Prototype (`TetrisCO6015`)

![2.5D Tetris Prototype Preview](https://lewishamiltonmills.github.io/assets/tetris.png)

A 2.5D Tetris prototype built in **Unreal Engine 5.7 (C++)**, implementing the 10×22 logical board grid, Super Rotation System (SRS) with official wall-kick tables, 7-bag randomizer, translucent ghost landing preview, 3D world-space Hold/Next previews, Guideline scoring, and DAS/ARR keyboard controls entirely in C++.

## Key Systems Implemented

- **Playfield Grid & 2.5D Enclosure (`ATetrisBoard`):**
  - Row-major 10×22 logical grid (20 visible rows + 2 hidden spawn rows) paired with non-simulating 3D static-mesh cube visuals (`LockedBlockMeshes`) and a procedurally sized 3D border frame (`LeftWallMesh`, `RightWallMesh`, `BottomWallMesh`, `TopWallMesh`, `BackWallMesh`).
  - Full-line detection and row collapse (`ClearFullLines`) with automatic block repositioning.
  - World-space 4-cube **Hold** and **Next** preview clusters beside the outer walls and cached dynamic opaque/translucent materials per piece type.
- **Tetrimino Data & Super Rotation System (`TetrisTypes.h`, `ATetrimino`):**
  - All 7 standard Tetriminos (`I`, `O`, `T`, `S`, `Z`, `J`, `L`) with Guideline colors, 4-state SRS shape offsets, and official SRS wall-kick offset tables (`FTetrisPieceData`).
  - Grid-validated movement (`TryMove`), CW/CCW SRS rotation with wall kicks (`TryRotate`), instant hard drop (`HardDrop`), and live 4-cube translucent ghost landing preview (`CalculateGhostOrigin`, `UpdateGhostVisuals`).
- **Game Loop, Scoring & Progression (`ATetrisGameMode`):**
  - Fisher-Yates 7-bag piece randomizer (`RefillPieceBag`, `DrawNextPieceType`, `PeekNextPieceType`).
  - Level-scaled gravity (`max(0.08, 0.85^(Level - 1))`), configurable lock delay (`0.5s`) with move/rotation reset cap (`MaxLockResetMoves = 15`), Hold piece swapping (`HoldCurrentPiece`), and Game Over / full reset (`RestartGame`).
  - Tetris Guideline scoring (soft drop +1/cell, hard drop +2/cell, line clears, combo count, back-to-back Tetris bonus) exposed via `BlueprintAssignable` HUD delegates (`OnStatsUpdated`, `OnPiecesUpdated`, `OnGameOver`).
- **Controls & Fixed Camera (`ATetrisPlayerController`):**
  - Locks the viewport to `TetrisBoardCamera` on `BeginPlay`.
  - C++ keyboard bindings with DAS (`0.18s`) / ARR (`0.05s`) horizontal auto-repeat and soft-drop repeat:
    - **Move Left / Right:** `Left`/`Right` or `A`/`D`
    - **Soft Drop:** `Down` or `S`
    - **Hard Drop:** `Space`
    - **Rotate CW:** `Up`, `W`, or `X`
    - **Rotate CCW:** `Z` or `Left/Right Ctrl`
    - **Hold Piece:** `C` or `Left/Right Shift`
    - **Restart (on Game Over):** `R`

## Tech Stack

- **Engine:** Unreal Engine 5.7
- **Language:** C++
- **Modules:** `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`

## Project Structure

```text
TetrisCO6015/
├── Config/                      # Unreal Engine project configuration
├── Content/
│   └── Materials/               # Ghost preview material assets (M_TetrisGhost)
├── Source/
│   ├── TetrisCO6015/
│   │   ├── TetrisTypes.h        # Piece enum, Guideline colors, SRS shapes & kick tables
│   │   ├── TetrisBoard.h/.cpp   # 10x22 grid, 2.5D border, locked blocks, Hold/Next previews
│   │   ├── Tetrimino.h/.cpp     # Active piece, SRS rotation, hard drop, ghost preview
│   │   ├── TetrisGameMode.h/.cpp # 7-bag, gravity, lock delay, scoring, delegates
│   │   ├── TetrisPlayerController.h/.cpp # Camera target & DAS/ARR keyboard input
│   │   └── TetrisCO6015.Build.cs
│   ├── TetrisCO6015.Target.cs
│   └── TetrisCO6015Editor.Target.cs
└── TetrisCO6015.uproject
```

## Opening the Project

1. Install **Unreal Engine 5.7** and **Visual Studio** with the *Game development with C++* workload.
2. Right-click `TetrisCO6015.uproject` and select **Generate Visual Studio project files**.
3. Build in Visual Studio (`Development Editor` / `Win64`) or open `TetrisCO6015.uproject` in Unreal Editor.
