@echo off
rem Build and run without VS Code (double-click). Needs MSYS2 UCRT64: freeglut, glew, glm
set PATH=C:\msys64\ucrt64\bin;%PATH%
cd /d "%~dp0"
g++ -std=c++17 -O2 -Wall -DNOMINMAX src\main.cpp src\Search.cpp src\Scene.cpp src\Interface.cpp ^
    -o EightQueens.exe -lfreeglut -lglew32 -lglu32 -lopengl32 -lwinmm
if errorlevel 1 (
    echo.
    echo Build failed.
    pause
    exit /b 1
)
EightQueens.exe
