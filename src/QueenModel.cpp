// =====================================================================
//  File   : QueenModel.cpp
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Lathe body (VBO + IBO) and hierarchical crown.
// =====================================================================
#include "QueenModel.h"
#include "Config.h"
#include "Lighting.h"

#include <GL/glew.h>
#include <GL/freeglut.h>
#include <cmath>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace {

    // Side profile of the queen: (height y, radius r), from the bottom center
    // up to the rim of the crown and back down into the crown "cup".
    const float PROFILE[][2] = {
        {0.000f, 0.000f}, {0.000f, 0.340f}, {0.035f, 0.345f}, {0.070f, 0.330f},
        {0.090f, 0.295f}, {0.110f, 0.300f}, {0.135f, 0.300f}, {0.155f, 0.265f},
        {0.200f, 0.215f}, {0.300f, 0.170f}, {0.420f, 0.135f}, {0.540f, 0.112f},
        {0.620f, 0.105f}, {0.640f, 0.165f}, {0.665f, 0.175f}, {0.690f, 0.160f},
        {0.705f, 0.110f}, {0.760f, 0.100f}, {0.830f, 0.125f}, {0.900f, 0.165f},
        {0.950f, 0.200f}, {0.965f, 0.195f}, {0.930f, 0.120f}, {0.900f, 0.000f},
    };
    const int PROFILE_COUNT = sizeof(PROFILE) / sizeof(PROFILE[0]);

    const float CROWN_Y       = 0.955f;   // crown node, relative to the body
    const float POINT_RADIUS  = 0.192f;   // distance of the points from the axis
    const float POINT_SIZE    = 0.034f;
    const float ORB_Y         = 0.040f;   // orb, relative to the crown node
    const float ORB_SIZE      = 0.058f;
    const float FINIAL_Y      = 0.075f;   // finial, relative to the orb
    const float FINIAL_SIZE   = 0.026f;

    const Config::Material MAT_ACCENT = { {0.25f,0.20f,0.06f,1}, {0.90f,0.72f,0.25f,1}, {1.0f,0.95f,0.75f,1}, 120.0f };

    GLuint vbo = 0, ibo = 0;      // interleaved [x y z nx ny nz], indices
    GLsizei indexCount = 0;

    // 2D normal of a profile segment (perpendicular to the tangent, pointing outwards)
    glm::vec2 segmentNormal(int k) {
        const float dy = PROFILE[k + 1][0] - PROFILE[k][0];
        const float dr = PROFILE[k + 1][1] - PROFILE[k][1];
        return glm::normalize(glm::vec2(dy, -dr));      // (r component, y component)
    }

    // Smooth normal at point i, unless the corner is sharp (> ~40 degrees)
    glm::vec2 cornerNormal(int i, int segment) {
        const glm::vec2 own = segmentNormal(segment);
        const int other = (segment == i) ? i - 1 : i;    // the segment on the other side of point i
        if (other < 0 || other >= PROFILE_COUNT - 1) return own;
        const glm::vec2 n2 = segmentNormal(other);
        if (glm::dot(own, n2) < 0.76f) return own;       // sharp edge: keep flat normal
        return glm::normalize(own + n2);                 // smooth: average
    }

    // Surface of revolution: rotate the profile around the y axis.
    void buildLathe() {
        std::vector<GLfloat> verts;
        std::vector<GLuint>  idx;
        const int slices = Config::QUEEN_SLICES;

        for (int k = 0; k < PROFILE_COUNT - 1; ++k) {        // one band per segment
            const GLuint base = (GLuint)(verts.size() / 6);
            for (int end = 0; end < 2; ++end) {               // bottom ring, top ring
                const int i = k + end;
                const glm::vec2 n = cornerNormal(i, k);
                for (int s = 0; s <= slices; ++s) {
                    const float a = 2.0f * Config::PI * s / slices;
                    const float ca = std::cos(a), sa = std::sin(a);
                    const float r = PROFILE[i][1], y = PROFILE[i][0];
                    verts.insert(verts.end(), { r * ca, y, r * sa, n.x * ca, n.y, n.x * sa });
                }
            }
            for (int s = 0; s < slices; ++s) {                // two triangles per quad
                const GLuint a = base + s, b = base + s + 1;
                const GLuint c = base + (slices + 1) + s, d = c + 1;
                idx.insert(idx.end(), { a, c, b, b, c, d });
            }
        }
        indexCount = (GLsizei)idx.size();

        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(GLfloat), verts.data(), GL_STATIC_DRAW);
        glGenBuffers(1, &ibo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(GLuint), idx.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }

    void drawBody() {
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        const GLsizei stride = 6 * sizeof(GLfloat);
        glVertexPointer(3, GL_FLOAT, stride, (void*)0);
        glNormalPointer(GL_FLOAT, stride, (void*)(3 * sizeof(GLfloat)));
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, (void*)0);
        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }

    void multiply(const glm::mat4& m) { glMultMatrixf(glm::value_ptr(m)); }
}

namespace QueenModel {

void init() { buildLathe(); }

float height() { return CROWN_Y + ORB_Y + FINIAL_Y + FINIAL_SIZE; }

void draw(float crownSpinDeg, bool shadowPass) {
    // ---- Body (child of the root) ----
    drawBody();

    // ---- Crown node ----
    glPushMatrix();
    glm::mat4 crown(1.0f);
    crown = glm::translate(crown, glm::vec3(0.0f, CROWN_Y, 0.0f));
    crown = glm::rotate(crown, glm::radians(crownSpinDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    multiply(crown);

    if (!shadowPass) Lighting::setMaterial(MAT_ACCENT);

    //   -- Points: children of the crown --
    for (int i = 0; i < Config::CROWN_POINTS; ++i) {
        glPushMatrix();
        glm::mat4 point(1.0f);
        point = glm::rotate(point, glm::radians(360.0f * i / Config::CROWN_POINTS), glm::vec3(0, 1, 0));
        point = glm::translate(point, glm::vec3(POINT_RADIUS, 0.0f, 0.0f));
        multiply(point);
        glutSolidSphere(POINT_SIZE, 10, 8);
        glPopMatrix();
    }

    //   -- Orb: child of the crown --
    glPushMatrix();
    multiply(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, ORB_Y, 0.0f)));
    glutSolidSphere(ORB_SIZE, 16, 12);

    //      -- Finial: child of the orb --
    glPushMatrix();
    multiply(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, FINIAL_Y, 0.0f)));
    glutSolidSphere(FINIAL_SIZE, 10, 8);
    glPopMatrix();   // finial

    glPopMatrix();   // orb
    glPopMatrix();   // crown
}

} // namespace QueenModel
