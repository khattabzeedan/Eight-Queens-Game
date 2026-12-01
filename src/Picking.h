// =====================================================================
//  File   : Picking.h
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: Mouse picking by ray casting.
//
//   1. The mouse pixel is un-projected (inverse of projection * view and
//      the viewport transform) at depth 0 (near plane) and 1 (far plane).
//   2. Those two world points define a ray.
//   3. The ray is intersected with the board plane y = BOARD_TOP_Y.
//   4. The hit point is converted to a (column, row) square.
// =====================================================================
#pragma once

namespace Picking {
    // Returns true and fills col,row if the mouse (window coords, y down)
    // is over a square of the board.
    bool pickSquare(int mouseX, int mouseY, int& col, int& row);
}
