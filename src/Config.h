// =====================================================================
//  Eight Queens: Interactive 3D Hill Climbing Algorithm Visualizer
//  Computer Graphics Project 2026 - Dr. Hasan Alhajhamad
//
//  Group:
//    Abood Aqel     (202313199) - Member 1: Scene & Graphics
//    Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//
//  File   : Config.h
//  Owner  : Shared (both members)
//  Purpose: Every tunable value of the program lives here, so that
//           colors, sizes, speeds and algorithm limits can be changed
//           in one place without touching the logic.
// =====================================================================
#pragma once

#ifndef NOMINMAX
#define NOMINMAX          // stop <windows.h> from defining min/max macros
#endif
#include <GL/glew.h>

namespace Config {

// ---------------------------------------------------------------------
// Math
// ---------------------------------------------------------------------
const float PI = 3.14159265358979f;

// ---------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------
const int   WINDOW_WIDTH  = 1280;
const int   WINDOW_HEIGHT = 800;
const char* const WINDOW_TITLE =
    "Eight Queens - Interactive 3D Hill Climbing Visualizer";
const bool  ENABLE_MSAA   = true;   // multisample anti-aliasing (if supported)
const float TARGET_FPS    = 60.0f;

// ---------------------------------------------------------------------
// Problem size (the code is written for N = 8, the classic puzzle)
// ---------------------------------------------------------------------
const int N = 8;

// ---------------------------------------------------------------------
// Hill Climbing (values from the lecture: Chapter 4 - Local Search)
// ---------------------------------------------------------------------
const int  SIDEWAYS_LIMIT          = 100;   // slide 14: limit of 100 sideways moves
const int  MAX_RESTARTS            = 1000;  // safety cap for random-restart mode
const bool RESTART_USES_SIDEWAYS   = true;  // restart mode = sideways + restarts
const bool TIE_BREAK_RANDOM        = true;  // slide 7: choose randomly among best
const int  BENCHMARK_RUNS          = 1000;  // random boards per mode in the benchmark
const unsigned int RANDOM_SEED     = 0;     // 0 = different every run

// ---------------------------------------------------------------------
// Playback / animation
// ---------------------------------------------------------------------
const float STEP_DURATION      = 0.70f;  // seconds per queen move at 1x speed
const float RESTART_DURATION   = 1.10f;  // seconds for a random restart at 1x
const float STEP_PAUSE         = 0.25f;  // pause between steps while playing
const float EDIT_MOVE_DURATION = 0.25f;  // queen glide time while editing
const float HOP_HEIGHT         = 0.45f;  // height of the jump arc
const float DROP_HEIGHT        = 1.60f;  // new queens fall from this height
const float SPEED_LEVELS[]     = { 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f };
const int   SPEED_LEVEL_COUNT  = 7;
const int   DEFAULT_SPEED_LEVEL = 2;     // index into SPEED_LEVELS (1x)

// ---------------------------------------------------------------------
// Board geometry (world units, board centered at the origin, y is up)
// ---------------------------------------------------------------------
const float SQUARE_SIZE     = 1.0f;
const float BOARD_TOP_Y     = 0.0f;
const float FRAME_WIDTH     = 0.55f;
const float FRAME_LIP       = 0.04f;   // frame is slightly higher than the squares
const float BOARD_THICKNESS = 0.35f;
const float TABLE_SIZE      = 40.0f;
const float TABLE_TEX_REPEAT = 6.0f;

// ---------------------------------------------------------------------
// Queen model
// ---------------------------------------------------------------------
const float QUEEN_SCALE   = 0.95f;  // overall size relative to one square
const int   QUEEN_SLICES  = 40;     // smoothness of the lathe (surface of revolution)
const int   CROWN_POINTS  = 8;      // number of small balls on the crown

// ---------------------------------------------------------------------
// Camera (orbit camera around the board center)
// ---------------------------------------------------------------------
const float CAM_FOV          = 45.0f;
const float CAM_NEAR         = 0.1f;
const float CAM_FAR          = 200.0f;
const float CAM_DEFAULT_YAW   = 0.0f;    // degrees
const float CAM_DEFAULT_PITCH = 52.0f;   // degrees above the board
const float CAM_DEFAULT_DIST  = 19.0f;
const float CAM_MIN_PITCH = 8.0f,  CAM_MAX_PITCH = 88.0f;
const float CAM_MIN_DIST  = 6.0f,  CAM_MAX_DIST  = 40.0f;
const float CAM_ORBIT_SPEED = 0.35f;     // degrees per pixel of mouse drag
const float CAM_ZOOM_STEP   = 0.9f;      // distance multiplier per wheel notch

// ---------------------------------------------------------------------
// Colors (RGBA)
// ---------------------------------------------------------------------
const GLfloat LIGHT_SQUARE[4]  = { 0.93f, 0.88f, 0.78f, 1.0f };   // cream marble
const GLfloat DARK_SQUARE[4]   = { 0.36f, 0.24f, 0.17f, 1.0f };   // walnut marble
const GLfloat FRAME_TINT[4]    = { 0.62f, 0.40f, 0.24f, 1.0f };
const GLfloat TABLE_TINT[4]    = { 0.42f, 0.30f, 0.22f, 1.0f };
const GLfloat BG_TOP[3]        = { 0.10f, 0.12f, 0.20f };
const GLfloat BG_BOTTOM[3]     = { 0.02f, 0.02f, 0.05f };
const GLfloat ATTACK_LINE[4]   = { 1.00f, 0.15f, 0.10f, 0.85f };
const GLfloat HOVER_COLOR[4]   = { 0.30f, 0.80f, 1.00f, 0.35f };
const GLfloat BEST_MOVE[4]     = { 1.00f, 0.85f, 0.10f, 0.95f };
const GLfloat SHADOW_COLOR[4]  = { 0.00f, 0.00f, 0.00f, 0.45f };

// ---------------------------------------------------------------------
// Materials: { ambient, diffuse, specular, shininess }
// ---------------------------------------------------------------------
struct Material {
    GLfloat ambient[4];
    GLfloat diffuse[4];
    GLfloat specular[4];
    GLfloat shininess;
};

const Material MAT_QUEEN_SAFE     = { {0.25f,0.24f,0.22f,1}, {0.92f,0.90f,0.84f,1}, {0.9f,0.9f,0.9f,1}, 80.0f };  // ivory porcelain
const Material MAT_QUEEN_ATTACKED = { {0.25f,0.03f,0.03f,1}, {0.85f,0.10f,0.10f,1}, {1.0f,0.7f,0.7f,1}, 90.0f };  // ruby
const Material MAT_QUEEN_MOVING   = { {0.25f,0.20f,0.05f,1}, {0.95f,0.75f,0.20f,1}, {1.0f,0.95f,0.7f,1}, 110.0f }; // gold
const Material MAT_QUEEN_SOLVED   = { {0.05f,0.22f,0.12f,1}, {0.15f,0.80f,0.45f,1}, {0.8f,1.0f,0.9f,1}, 100.0f }; // emerald
const Material MAT_BOARD          = { {0.35f,0.35f,0.35f,1}, {1.0f,1.0f,1.0f,1},    {0.6f,0.6f,0.6f,1}, 60.0f };  // used with color material
const Material MAT_WOOD           = { {0.30f,0.30f,0.30f,1}, {1.0f,1.0f,1.0f,1},    {0.25f,0.22f,0.20f,1}, 20.0f };

// ---------------------------------------------------------------------
// Lights (world space positions; w = 0 means a directional light)
// ---------------------------------------------------------------------
const GLfloat LIGHT_AMBIENT[4]     = { 0.18f, 0.17f, 0.16f, 1.0f };
const GLfloat LIGHT_SPECULAR[4]    = { 1.00f, 0.97f, 0.90f, 1.0f };
const GLfloat POINT_DIFFUSE[4]     = { 1.00f, 0.92f, 0.78f, 1.0f };   // warm
const GLfloat SUN_DIFFUSE[4]       = { 0.95f, 0.95f, 1.00f, 1.0f };   // cool white
const GLfloat SPOT_DIFFUSE[4]      = { 1.00f, 0.98f, 0.92f, 1.0f };
const float   POINT_LIGHT_HEIGHT   = 7.0f;
const float   POINT_LIGHT_RADIUS   = 6.0f;
const float   POINT_LIGHT_SPEED    = 0.35f;  // radians per second when orbiting
const GLfloat SUN_DIRECTION[4]     = { 0.45f, 1.0f, 0.35f, 0.0f };   // towards the sun
const GLfloat SPOT_POSITION[4]     = { 0.0f, 9.0f, 3.0f, 1.0f };
const GLfloat SPOT_DIRECTION[3]    = { 0.0f, -0.95f, -0.31f };
const float   SPOT_CUTOFF          = 35.0f;
const float   SPOT_EXPONENT        = 12.0f;

// ---------------------------------------------------------------------
// Textures
// ---------------------------------------------------------------------
const int   MARBLE_TEX_SIZE = 256;
const char* const WOOD_TEXTURE_PATHS[] = { "media/wood.jpg", "../media/wood.jpg" };
const int   WOOD_TEXTURE_PATH_COUNT = 2;

// ---------------------------------------------------------------------
// User interface (pixels)
// ---------------------------------------------------------------------
const int UI_PANEL_WIDTH   = 230;
const int UI_BUTTON_HEIGHT = 28;
const int UI_BUTTON_GAP    = 5;
const int UI_MARGIN        = 12;
const int CHART_HEIGHT     = 150;

} // namespace Config
