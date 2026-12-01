// =====================================================================
//  File   : QueenModel.h
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Hierarchical model of a chess queen built from primitives.
//
//   Hierarchy (each child is positioned relative to its parent):
//
//     Queen (root)        world transform from the caller (square, jump, lean)
//      +-- Body           surface of revolution (lathe) in a VBO + index buffer
//      +-- Crown          translate(0, crownY) * rotateY(spin)
//           +-- Point[i]  rotateY(i * 360/8) * translate(radius, 0, 0) -> sphere
//           +-- Orb       translate(0, orbY)  -> sphere
//                +-- Finial translate(0, finialY) -> small sphere
//
//   Rotating the Crown node spins all of its children together; that is
//   the main idea of hierarchical modeling: World = Parent * Local.
// =====================================================================
#pragma once

namespace QueenModel {
    void  init();
    // Draws one queen in its local space (base at y = 0, height ~1.1).
    // shadowPass = true: geometry only (no materials), used for shadows.
    void  draw(float crownSpinDeg, bool shadowPass);
    float height();
}
