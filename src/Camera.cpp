// =====================================================================
//  File   : Camera.cpp
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Orbit + zoom camera, GLM matrices uploaded to OpenGL.
// =====================================================================
#include "Camera.h"
#include "Config.h"

#include <algorithm>
#include <cmath>
#include <GL/glew.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace {
    float camYaw   = Config::CAM_DEFAULT_YAW;
    float camPitch = Config::CAM_DEFAULT_PITCH;
    float camDist  = Config::CAM_DEFAULT_DIST;
    int   vpWidth  = Config::WINDOW_WIDTH;
    int   vpHeight = Config::WINDOW_HEIGHT;

    const glm::vec3 TARGET(0.0f, 0.0f, 0.0f);   // board center
    const glm::vec3 UP(0.0f, 1.0f, 0.0f);
}

namespace Camera {

void reset() {
    camYaw   = Config::CAM_DEFAULT_YAW;
    camPitch = Config::CAM_DEFAULT_PITCH;
    camDist  = Config::CAM_DEFAULT_DIST;
}

void orbit(float dYawDeg, float dPitchDeg) {
    camYaw += dYawDeg;
    if (camYaw > 360.0f) camYaw -= 360.0f;
    if (camYaw < 0.0f)   camYaw += 360.0f;
    camPitch = std::min(std::max(camPitch + dPitchDeg, Config::CAM_MIN_PITCH), Config::CAM_MAX_PITCH);
}

void zoom(float factor) {
    camDist = std::min(std::max(camDist * factor, Config::CAM_MIN_DIST), Config::CAM_MAX_DIST);
}

void setViewport(int width, int height) {
    vpWidth = std::max(width, 1);
    vpHeight = std::max(height, 1);
    glViewport(0, 0, vpWidth, vpHeight);
}

glm::vec3 eye() {
    const float y = glm::radians(camYaw);
    const float p = glm::radians(camPitch);
    const glm::vec3 offset(std::cos(p) * std::sin(y), std::sin(p), std::cos(p) * std::cos(y));
    return TARGET + camDist * offset;          // spherical -> Cartesian
}

glm::mat4 viewMatrix() {
    return glm::lookAt(eye(), TARGET, UP);
}

glm::mat4 projectionMatrix() {
    const glm::mat4 persp = glm::perspective(glm::radians(Config::CAM_FOV),
                                             (float)vpWidth / (float)vpHeight,
                                             Config::CAM_NEAR, Config::CAM_FAR);
    // Off-center projection: shift the image in normalized device coordinates
    // (NDC range is [-1, 1], so 2 units = full window) so the board is centered
    // in the free area left of the button panel. The orbit still rotates
    // around the board center.
    const float shiftX = -(float)(Config::UI_PANEL_WIDTH + Config::UI_MARGIN) / (float)vpWidth;
    const glm::mat4 ndcShift = glm::translate(glm::mat4(1.0f), glm::vec3(shiftX, 0.0f, 0.0f));
    return ndcShift * persp;
}

glm::vec4 viewport() { return glm::vec4(0.0f, 0.0f, (float)vpWidth, (float)vpHeight); }

void applyProjection() {
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(glm::value_ptr(projectionMatrix()));
    glMatrixMode(GL_MODELVIEW);
}

void applyView() {
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(glm::value_ptr(viewMatrix()));
}

float yaw()      { return camYaw; }
float pitch()    { return camPitch; }
float distance() { return camDist; }

} // namespace Camera
