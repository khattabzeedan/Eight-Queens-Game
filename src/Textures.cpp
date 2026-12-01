// =====================================================================
//  File   : Textures.cpp
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Procedural marble, DevIL wood loader, PNG screenshots.
// =====================================================================
#include "Textures.h"
#include "Config.h"

#include <IL/il.h>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {

// ---------------------------------------------------------------------
// DevIL uses wide strings when it is built with _UNICODE (Visual Studio).
// ---------------------------------------------------------------------
#if defined(_UNICODE) || defined(UNICODE)
    std::wstring toIL(const char* s) { std::string a(s); return std::wstring(a.begin(), a.end()); }
    #define IL_STR(s) toIL(s).c_str()
#else
    #define IL_STR(s) (s)
#endif

// ---------------------------------------------------------------------
// Value noise: random values on an integer lattice, smoothly interpolated.
// ---------------------------------------------------------------------
float latticeValue(int x, int y, int period) {
    x = ((x % period) + period) % period;     // wrap -> the texture tiles seamlessly
    y = ((y % period) + period) % period;
    unsigned int n = (unsigned int)x * 374761393u + (unsigned int)y * 668265263u;   // integer hash
    n = (n ^ (n >> 13)) * 1274126177u;
    n ^= n >> 16;
    return (float)(n & 0xFFFF) / 65535.0f;    // [0, 1]
}

float smoothNoise(float x, float y, int period) {
    const int   x0 = (int)std::floor(x), y0 = (int)std::floor(y);
    const float fx = x - x0, fy = y - y0;
    const float sx = fx * fx * (3.0f - 2.0f * fx);     // smoothstep weights
    const float sy = fy * fy * (3.0f - 2.0f * fy);
    const float a = latticeValue(x0, y0, period),     b = latticeValue(x0 + 1, y0, period);
    const float c = latticeValue(x0, y0 + 1, period), d = latticeValue(x0 + 1, y0 + 1, period);
    const float top = a + (b - a) * sx;
    const float bot = c + (d - c) * sx;
    return top + (bot - top) * sy;                     // bilinear with smooth weights
}

// Turbulence: sum of noise octaves (each octave: double frequency, half amplitude)
float turbulence(float x, float y, int basePeriod, int octaves) {
    float sum = 0.0f, amp = 1.0f, norm = 0.0f;
    int period = basePeriod;
    float fx = x, fy = y;
    for (int o = 0; o < octaves; ++o) {
        sum  += amp * smoothNoise(fx, fy, period);
        norm += amp;
        amp *= 0.5f; fx *= 2.0f; fy *= 2.0f; period *= 2;
    }
    return sum / norm;
}

GLuint uploadTexture(const unsigned char* pixels, int w, int h, GLenum format) {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, format, GL_UNSIGNED_BYTE, pixels);

    // Mipmapping: smaller pre-filtered copies avoid shimmering at a distance
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glBindTexture(GL_TEXTURE_2D, 0);
    return id;
}

GLuint createProceduralWood(int size) {
    std::vector<unsigned char> px(size * size * 3);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float u = (float)x / size, v = (float)y / size;
            const float n = turbulence(u * 4.0f, v * 4.0f, 4, 4);
            // concentric growth rings distorted by noise, stretched along the grain
            const float rings = std::sin((v * 18.0f + n * 6.0f) * Config::PI);
            const float t = 0.5f + 0.5f * rings;
            const float grain = 0.85f + 0.15f * smoothNoise(u * 64.0f, v * 4.0f, 64);
            unsigned char* p = &px[(y * size + x) * 3];
            p[0] = (unsigned char)(255 * grain * (0.55f + 0.25f * t));
            p[1] = (unsigned char)(255 * grain * (0.36f + 0.18f * t));
            p[2] = (unsigned char)(255 * grain * (0.20f + 0.10f * t));
        }
    }
    return uploadTexture(px.data(), size, size, GL_RGB);
}

} // namespace

namespace Textures {

void init() {
    ilInit();
    ilEnable(IL_ORIGIN_SET);
    ilOriginFunc(IL_ORIGIN_LOWER_LEFT);   // match OpenGL: first row = bottom
    ilEnable(IL_FILE_OVERWRITE);
}

GLuint createMarbleTexture(int size) {
    std::vector<unsigned char> px(size * size * 3);
    const int period = 8;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float u = (float)x / size * period;
            const float v = (float)y / size * period;
            const float t = turbulence(u, v, period, 5);
            // Marble: sin() bands along a diagonal, distorted by turbulence
            const float veins = std::fabs(std::sin((u + v) * 0.5f * Config::PI + t * 9.0f));
            float g = 0.72f + 0.28f * std::pow(veins, 0.35f);   // mostly bright, thin dark veins
            g *= 0.92f + 0.08f * t;
            const unsigned char c = (unsigned char)(255.0f * std::fmin(g, 1.0f));
            unsigned char* p = &px[(y * size + x) * 3];
            p[0] = c; p[1] = c; p[2] = c;    // greyscale; the square color tints it (GL_MODULATE)
        }
    }
    return uploadTexture(px.data(), size, size, GL_RGB);
}

GLuint loadWoodTexture() {
    for (int i = 0; i < Config::WOOD_TEXTURE_PATH_COUNT; ++i) {
        const char* path = Config::WOOD_TEXTURE_PATHS[i];
        ILuint img = 0;
        ilGenImages(1, &img);
        ilBindImage(img);
        if (ilLoadImage(IL_STR(path)) && ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE)) {
            const int w = ilGetInteger(IL_IMAGE_WIDTH);
            const int h = ilGetInteger(IL_IMAGE_HEIGHT);
            const GLuint id = uploadTexture(ilGetData(), w, h, GL_RGBA);
            ilDeleteImages(1, &img);
            std::printf("Loaded texture %s (%dx%d) with DevIL\n", path, w, h);
            return id;
        }
        ilDeleteImages(1, &img);
    }
    std::printf("Could not load media/wood.jpg - using procedural wood instead\n");
    return createProceduralWood(256);
}

bool saveScreenshot(const std::string& path, int width, int height) {
    std::vector<unsigned char> px(width * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, px.data());

    ILuint img = 0;
    ilGenImages(1, &img);
    ilBindImage(img);
    ilTexImage(width, height, 1, 3, IL_RGB, IL_UNSIGNED_BYTE, px.data());
    const bool ok = ilSave(IL_PNG, IL_STR(path.c_str())) == IL_TRUE;
    ilDeleteImages(1, &img);
    return ok;
}

} // namespace Textures
