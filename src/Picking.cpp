// =====================================================================
//  File   : Picking.cpp
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: Ray / plane intersection for selecting board squares.
// =====================================================================
#include "Picking.h"
#include "Camera.h"
#include "Config.h"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace Picking {

bool pickSquare(int mouseX, int mouseY, int& col, int& row) {
    const glm::vec4 vp = Camera::viewport();
    const glm::mat4 view = Camera::viewMatrix();
    const glm::mat4 proj = Camera::projectionMatrix();

    // GLUT gives y from the top, OpenGL window coordinates start at the bottom
    const float winX = (float)mouseX;
    const float winY = vp.w - (float)mouseY;

    // Un-project the pixel on the near and far planes -> two world points
    const glm::vec3 nearPt = glm::unProject(glm::vec3(winX, winY, 0.0f), view, proj, vp);
    const glm::vec3 farPt  = glm::unProject(glm::vec3(winX, winY, 1.0f), view, proj, vp);
    const glm::vec3 dir = farPt - nearPt;

    // Ray: P(t) = nearPt + t * dir   intersect plane y = BOARD_TOP_Y
    if (std::fabs(dir.y) < 1e-6f) return false;          // ray parallel to the board
    const float t = (Config::BOARD_TOP_Y - nearPt.y) / dir.y;
    if (t < 0.0f) return false;                           // board is behind the camera
    const glm::vec3 hit = nearPt + t * dir;

    // World -> board coordinates (board is centered at the origin)
    const float half = Config::N * Config::SQUARE_SIZE * 0.5f;
    const float bx = (hit.x + half) / Config::SQUARE_SIZE;
    const float bz = (hit.z + half) / Config::SQUARE_SIZE;
    if (bx < 0.0f || bz < 0.0f || bx >= Config::N || bz >= Config::N) return false;

    col = (int)bx;
    row = Config::N - 1 - (int)bz;   // row 0 is at +z (closest to the default camera),
                                     // the inverse of ChessBoard::squareCenter()
    return true;
}

} // namespace Picking
