// =====================================================================
//  File   : Visualization.h
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: 3D layers that explain the algorithm on the board:
//    - heat-map: h of every successor written on its square (lecture slide 10)
//    - best successors (gold outline) and the move chosen next (white)
//    - attack lines between every attacking pair (this is what h counts)
//    - hover highlight under the mouse while editing
// =====================================================================
#pragma once

namespace Visualization {
    void setHover(bool valid, int col, int row);
    void drawBoardOverlays();      // after the squares, before the queens
    void drawAttackLines();        // after the queens
    void drawHeatmapNumbers();     // last (text)
}
