// =====================================================================
//  File   : Camera.h
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Perspective orbit camera built with GLM.
//
//   View matrix       : glm::lookAt(eye, target, up)
//   Projection matrix : glm::perspective(fov, aspect, near, far)
//   The eye moves on a sphere around the target (spherical coordinates):
//      eye = target + dist * (cos(pitch) sin(yaw), sin(pitch), cos(pitch) cos(yaw))
// =====================================================================
#pragma once

#include <glm/glm.hpp>

namespace Camera {

    void reset();
    void orbit(float dYawDeg, float dPitchDeg);
    void zoom(float factor);              // < 1 zooms in, > 1 zooms out
    void setViewport(int width, int height);

    // Load the matrices into the fixed-function pipeline.
    void applyProjection();               // GL_PROJECTION
    void applyView();                     // GL_MODELVIEW (identity * view)

    glm::vec3 eye();
    glm::mat4 viewMatrix();
    glm::mat4 projectionMatrix();
    glm::vec4 viewport();                 // (0, 0, width, height)
    float     yaw();
    float     pitch();
    float     distance();
}
