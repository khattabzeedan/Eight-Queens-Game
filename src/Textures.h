// =====================================================================
//  File   : Textures.h
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Texture creation.
//    - Marble texture for the squares is generated PROCEDURALLY in code
//      (value noise + turbulence + sine veins).
//    - Wood texture for the frame and the table is LOADED from an image
//      file with DevIL (media/wood.jpg). If the file is missing, a
//      procedural wood texture is generated instead, so the program
//      always runs.
//    - Screenshots are saved as PNG with DevIL (key P).
// =====================================================================
#pragma once

#include <GL/glew.h>
#include <string>

namespace Textures {
    void   init();                        // initialise DevIL
    GLuint createMarbleTexture(int size);
    GLuint loadWoodTexture();             // DevIL, with procedural fallback
    bool   saveScreenshot(const std::string& path, int width, int height);
}
