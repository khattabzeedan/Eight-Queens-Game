// =====================================================================
//  File   : UI.h
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: 2D user interface drawn on top of the 3D scene with an
//           orthographic projection (gluOrtho2D): buttons, information
//           panel, h-chart, banners, benchmark table and help screen.
// =====================================================================
#pragma once

#include <string>

namespace UI {

    enum class Action {
        ModeBasic, ModeSideways, ModeRestart,
        RandomBoard, ClearBoard, PresetLecture, PresetLocalMin,
        Analyze, Next, PlayPause, Reset, End, Edit, SpeedDown, SpeedUp,
        Benchmark,
        ToggleHeatmap, ToggleAttacks, ToggleShadows, ToggleChart,
        LightMode, LightOrbit, CameraReset, Help, Screenshot, Quit
    };

    void init();
    void layout(int width, int height);
    void update(float dt);
    void draw(int width, int height);

    // Mouse in GLUT window coordinates (y grows downwards).
    bool mouseDown(int x, int y);     // true = the UI used the click
    bool mouseUp(int x, int y);
    void mouseMove(int x, int y);
    bool isOverUI(int x, int y);

    void doAction(Action a);
    bool modalOpen();
    void closeModal();
    void showToast(const std::string& text, float seconds = 2.5f);

    bool takeScreenshotRequest();     // main.cpp saves the frame when true
}
