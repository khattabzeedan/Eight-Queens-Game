// =====================================================================
//  File   : Scene.h
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Draws the 3D world: background, table, frame, squares,
//           shadows and the eight animated queens.
// =====================================================================
#pragma once

#include <glm/glm.hpp>

namespace Scene {
    void init();
    void drawBackground(int width, int height);   // vertical gradient (2D)
    void drawEnvironment();                       // table, frame, squares, shadows
    void drawQueens();
    glm::vec3 queenHeadPosition(int col);         // used by the attack lines
}
