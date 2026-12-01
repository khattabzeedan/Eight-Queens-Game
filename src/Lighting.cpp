// =====================================================================
//  File   : Lighting.cpp
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Light setup, light modes, materials, indicators.
// =====================================================================
#include "Lighting.h"

#include <cmath>
#include <GL/freeglut.h>

namespace {
    int   lightMode = 0;
    bool  orbit = true;
    float orbitAngle = 0.8f;
    glm::vec4 pointPos(0.0f, Config::POINT_LIGHT_HEIGHT, 0.0f, 1.0f);

    const char* const MODE_NAMES[] = { "Point light", "Directional (sun)", "Spot light", "All lights" };

    void setupPoint() {
        glEnable(GL_LIGHT0);
        glLightfv(GL_LIGHT0, GL_AMBIENT,  Config::LIGHT_AMBIENT);
        glLightfv(GL_LIGHT0, GL_DIFFUSE,  Config::POINT_DIFFUSE);
        glLightfv(GL_LIGHT0, GL_SPECULAR, Config::LIGHT_SPECULAR);
        // attenuation = 1 / (kc + kl*d + kq*d^2)
        glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION,  1.0f);
        glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION,    0.02f);
        glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.002f);
    }

    void setupSun() {
        glEnable(GL_LIGHT1);
        glLightfv(GL_LIGHT1, GL_AMBIENT,  Config::LIGHT_AMBIENT);
        glLightfv(GL_LIGHT1, GL_DIFFUSE,  Config::SUN_DIFFUSE);
        glLightfv(GL_LIGHT1, GL_SPECULAR, Config::LIGHT_SPECULAR);
    }

    void setupSpot() {
        glEnable(GL_LIGHT2);
        glLightfv(GL_LIGHT2, GL_AMBIENT,  Config::LIGHT_AMBIENT);
        glLightfv(GL_LIGHT2, GL_DIFFUSE,  Config::SPOT_DIFFUSE);
        glLightfv(GL_LIGHT2, GL_SPECULAR, Config::LIGHT_SPECULAR);
        glLightf(GL_LIGHT2, GL_SPOT_CUTOFF,   Config::SPOT_CUTOFF);
        glLightf(GL_LIGHT2, GL_SPOT_EXPONENT, Config::SPOT_EXPONENT);
        glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION,   0.01f);
    }

    void configure() {
        glDisable(GL_LIGHT0);
        glDisable(GL_LIGHT1);
        glDisable(GL_LIGHT2);
        switch (lightMode) {
        case 0: setupPoint(); break;
        case 1: setupSun();   break;
        case 2: setupSpot();  break;
        case 3: setupPoint(); setupSun(); setupSpot(); break;
        }
        // When several lights are on, dim each so the scene is not burned out
        if (lightMode == 3) {
            const GLfloat dim[4] = { 0.55f, 0.52f, 0.48f, 1.0f };
            glLightfv(GL_LIGHT1, GL_DIFFUSE, dim);
            glLightfv(GL_LIGHT2, GL_DIFFUSE, dim);
        }
    }
}

namespace Lighting {

void init() {
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);                                  // re-normalize after scaling
    glShadeModel(GL_SMOOTH);                                 // Gouraud shading
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);     // correct specular highlights
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR); // specular on top of textures
    const GLfloat globalAmbient[4] = { 0.12f, 0.12f, 0.14f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    configure();
}

void setMode(int m) { lightMode = ((m % MODE_COUNT) + MODE_COUNT) % MODE_COUNT; configure(); }
void nextMode()     { setMode(lightMode + 1); }
int  mode()         { return lightMode; }
const char* modeName() { return MODE_NAMES[lightMode]; }
void toggleOrbit()  { orbit = !orbit; }
bool orbiting()     { return orbit; }

void update(float dt) {
    if (orbit) orbitAngle += Config::POINT_LIGHT_SPEED * dt;
    pointPos.x = std::cos(orbitAngle) * Config::POINT_LIGHT_RADIUS;   // circle in the XZ plane
    pointPos.z = std::sin(orbitAngle) * Config::POINT_LIGHT_RADIUS;
    pointPos.y = Config::POINT_LIGHT_HEIGHT;
}

void applyPositions() {
    // GL_POSITION is transformed by the CURRENT modelview matrix, so calling
    // this right after loading the view matrix places the lights in world space.
    glLightfv(GL_LIGHT0, GL_POSITION, &pointPos[0]);
    glLightfv(GL_LIGHT1, GL_POSITION, Config::SUN_DIRECTION);
    glLightfv(GL_LIGHT2, GL_POSITION, Config::SPOT_POSITION);
    glLightfv(GL_LIGHT2, GL_SPOT_DIRECTION, Config::SPOT_DIRECTION);
}

glm::vec4 shadowLight() {
    switch (lightMode) {
    case 1:  return glm::vec4(Config::SUN_DIRECTION[0], Config::SUN_DIRECTION[1],
                              Config::SUN_DIRECTION[2], 0.0f);
    case 2:  return glm::vec4(Config::SPOT_POSITION[0], Config::SPOT_POSITION[1],
                              Config::SPOT_POSITION[2], 1.0f);
    default: return pointPos;   // point light (also used in "all lights")
    }
}

void setMaterial(const Config::Material& m) {
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   m.ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   m.diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  m.specular);
    glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, m.shininess);
}

void drawIndicators() {
    const GLboolean lit = glIsEnabled(GL_LIGHTING);
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.9f, 0.2f);

    auto sphereAt = [](float x, float y, float z) {
        glPushMatrix();
        glTranslatef(x, y, z);
        glutSolidSphere(0.13, 14, 14);
        glPopMatrix();
    };

    if (lightMode == 0 || lightMode == 3) sphereAt(pointPos.x, pointPos.y, pointPos.z);
    if (lightMode == 1 || lightMode == 3) {
        const glm::vec3 d = glm::normalize(glm::vec3(Config::SUN_DIRECTION[0],
                              Config::SUN_DIRECTION[1], Config::SUN_DIRECTION[2])) * 11.0f;
        sphereAt(d.x, d.y, d.z);   // directional light: shown far away in its direction
    }
    if (lightMode == 2 || lightMode == 3) {
        sphereAt(Config::SPOT_POSITION[0], Config::SPOT_POSITION[1], Config::SPOT_POSITION[2]);
        // a short line showing the spot direction
        glBegin(GL_LINES);
        glVertex3fv(Config::SPOT_POSITION);
        glVertex3f(Config::SPOT_POSITION[0] + Config::SPOT_DIRECTION[0] * 2.0f,
                   Config::SPOT_POSITION[1] + Config::SPOT_DIRECTION[1] * 2.0f,
                   Config::SPOT_POSITION[2] + Config::SPOT_DIRECTION[2] * 2.0f);
        glEnd();
    }
    if (lit) glEnable(GL_LIGHTING);
}

} // namespace Lighting
