// =====================================================================
//  File   : Lighting.h
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Fixed-function Phong lighting (ambient + diffuse + specular),
//           four light modes, materials and light indicators.
//
//   Mode 0  Point light       GL_LIGHT0 (w = 1, with attenuation, can orbit)
//   Mode 1  Directional light GL_LIGHT1 (w = 0, like the sun)
//   Mode 2  Spot light        GL_LIGHT2 (cutoff angle + exponent)
//   Mode 3  All lights combined
// =====================================================================
#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>
#include "Config.h"

namespace Lighting {

    const int MODE_COUNT = 4;

    void init();
    void setMode(int mode);
    void nextMode();
    int  mode();
    const char* modeName();
    void toggleOrbit();
    bool orbiting();

    void update(float dt);          // animates the orbiting point light
    void applyPositions();          // call after the view matrix is loaded

    // Light used to cast the planar shadows (w = 0 for directional)
    glm::vec4 shadowLight();

    void setMaterial(const Config::Material& m);
    void drawIndicators();          // small yellow spheres at the lights
}
