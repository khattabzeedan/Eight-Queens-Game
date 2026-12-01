@echo off
rem ================================================================
rem  Build and run without VS Code (double-click this file).
rem  Needs MSYS2 UCRT64 with: freeglut, glew, glm, devil
rem ================================================================
set PATH=C:\msys64\ucrt64\bin;%PATH%
cd /d "%~dp0"

g++ -std=c++17 -O2 -Wall -DNOMINMAX ^
    src\main.cpp src\Camera.cpp src\ChessBoard.cpp src\HillClimbing.cpp ^
    src\Lighting.cpp src\Picking.cpp src\QueenModel.cpp src\Scene.cpp ^
    src\Shadows.cpp src\Simulation.cpp src\Textures.cpp src\UI.cpp ^
    src\Visualization.cpp ^
    -o EightQueens.exe -lfreeglut -lglew32 -lIL -lglu32 -lopengl32

if errorlevel 1 (
    echo.
    echo Build failed.
    pause
    exit /b 1
)
EightQueens.exe
