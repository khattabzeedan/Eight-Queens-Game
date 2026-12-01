// =====================================================================
//  File   : Shadows.h
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Planar projected shadows with the stencil buffer.
//
//   A 4x4 "shadow matrix" flattens every vertex of a queen onto the
//   board plane along the ray coming from the light:
//        M = (P . L) * I  -  L * P^T      (P = plane, L = light)
//   The stencil buffer is used so that
//     (1) shadows only appear on the squares (receiver mask = 1), and
//     (2) every pixel is darkened only once (no double blending where
//         two shadow triangles overlap).
// =====================================================================
#pragma once

#include <glm/glm.hpp>

namespace Shadows {

    glm::mat4 shadowMatrix(const glm::vec4& plane, const glm::vec4& light);

    void beginReceiver();                // before drawing the squares
    void endReceiver();

    // Returns false if the light is below the board (no shadow).
    bool begin(const glm::vec4& light);  // pushes the shadow matrix
    void end();
}
