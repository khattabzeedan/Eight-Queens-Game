// =====================================================================
//  File   : Shadows.cpp
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Shadow matrix + stencil setup.
// =====================================================================
#include "Shadows.h"
#include "Config.h"

#include <GL/glew.h>
#include <glm/gtc/type_ptr.hpp>

namespace Shadows {

glm::mat4 shadowMatrix(const glm::vec4& P, const glm::vec4& L) {
    const float d = glm::dot(P, L);
    glm::mat4 M(0.0f);
    // M(row i, column j) = d * delta(i, j) - L[i] * P[j]
    // glm stores matrices column-major: M[column][row]
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            M[j][i] = (i == j ? d : 0.0f) - L[i] * P[j];
    return M;
}

void beginReceiver() {
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);            // every square pixel gets stencil = 1
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
}

void endReceiver() {
    glDisable(GL_STENCIL_TEST);
}

bool begin(const glm::vec4& light) {
    const float planeY = Config::BOARD_TOP_Y + 0.002f;          // just above the squares
    if (light.w == 0.0f ? light.y <= 0.0f : light.y <= planeY + 0.05f) return false;

    const glm::vec4 plane(0.0f, 1.0f, 0.0f, -planeY);           // y - planeY = 0
    const glm::mat4 S = shadowMatrix(plane, light);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, 1, 0xFF);                // only on squares, only once
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);          // after drawing, stencil = 2 -> blocked

    glColor4fv(Config::SHADOW_COLOR);
    glPushMatrix();
    glMultMatrixf(glm::value_ptr(S));
    return true;
}

void end() {
    glPopMatrix();
    glDisable(GL_STENCIL_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

} // namespace Shadows
