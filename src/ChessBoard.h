// =====================================================================
//  File   : ChessBoard.h
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: The 3D chessboard: squares, wooden frame and table, stored in
//           Vertex Buffer Objects (VBO) with an interleaved layout
//           [x y z | nx ny nz | r g b | u v]  (11 floats per vertex),
//           plus helpers for overlays (hover, heat-map) and 3D text.
//
//  Board coordinates: column c grows along +x, row r grows along -z.
//  Square (c, r) center = ((c + 0.5) * S - half, y, half - (r + 0.5) * S)
// =====================================================================
#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>

namespace ChessBoard {

    void init();                                   // build VBOs and textures

    glm::vec3 squareCenter(int col, float row);    // world position of a square center

    void drawTable();
    void drawFrame();
    void drawSquares();                            // marble squares (texture * color)
    void drawLabels();                             // column / row numbers on the frame

    // Flat colored quad over a square (blended). inset shrinks the quad.
    void drawSquareOverlay(int col, int row, const float rgba[4], float inset, float lift);
    void drawSquareOutline(int col, int row, const float rgba[4], float width, float lift);

    // 3D bitmap text at a world position
    void drawText3D(const glm::vec3& pos, const char* text, void* font);
}
