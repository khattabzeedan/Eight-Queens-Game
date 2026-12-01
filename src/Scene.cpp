// Scene.cpp - Abood Aqel (202313199): crystal board, queens, lights, reflection, shadow, camera
#include "App.h"
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>

// ---- settings: colors (RGBA), light, camera ----
static const GLfloat NAVY[] = {0.04f, 0.10f, 0.32f, 0.78f}, ICE[] = {0.90f, 0.94f, 1.0f, 0.78f};
static const GLfloat LACQUER[] = {0.03f, 0.05f, 0.14f, 1}, SILVER[] = {0.75f, 0.78f, 0.85f, 1};
static const GLfloat PEARL[] = {0.95f, 0.96f, 1.0f, 1}, RED[] = {0.85f, 0.08f, 0.10f, 1};
static const GLfloat FLOOR_C[] = {0.80f, 0.83f, 0.90f, 1}, LIGHT_POS[] = {-6, 13, 9, 1};
static const float HALF = 4.0f, FLOOR_Y = -0.45f;                  // 8x8 squares of size 1
static float yaw = 25, pitch = 52, dist = 20;                        // orbit camera
static glm::mat4 view, proj;
static glm::vec4 viewport;
static GLuint crystalTex, frameList, queenList;

static void material(const GLfloat* color, float shininess) {   // Phong material: diffuse + white specular
    const GLfloat spec[] = {0.9f, 0.9f, 1.0f, 1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, color); glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}

// Procedural crystal texture: smooth sine "caustics" + diagonal light streaks (grey, tinted by the material)
static void makeTexture() {
    const int S = 128;
    static unsigned char px[S * S];
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            float n = 0.75f + 0.12f * std::sin(x * 0.10f + 3 * std::sin(y * 0.07f)) + 0.08f * std::sin(y * 0.15f + 2 * std::sin(x * 0.05f));
            px[y * S + x] = (unsigned char)(255 * std::min(1.0f, n + 0.25f * std::pow(std::max(0.0f, std::sin((x + y) * 0.049f)), 12.0f)));
        }
    glGenTextures(1, &crystalTex); glBindTexture(GL_TEXTURE_2D, crystalTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, S, S, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, px);
    glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
}

// One ring of the frame between two square outlines (half size r0 at height y0 -> r1 at y1), 4 sides.
static void ring(float r0, float y0, float r1, float y1) {
    float nr = y0 - y1, ny = r1 - r0, len = std::sqrt(nr * nr + ny * ny);   // normal of the profile
    for (int k = 0; k < 4; k++) {
        glPushMatrix(); glRotatef(90.0f * k, 0, 1, 0);
        glBegin(GL_QUADS); glNormal3f(0, ny / len, nr / len);
        glVertex3f(-r0, y0, r0); glVertex3f(r0, y0, r0); glVertex3f(r1, y1, r1); glVertex3f(-r1, y1, r1);
        glEnd(); glPopMatrix();
    }
}

static void frameModel() {                // lacquered frame with a silver strip (profile from inside to outside)
    material(LACQUER, 110);
    ring(4.0f, 0.0f, 4.0f, 0.07f); ring(4.0f, 0.07f, 4.55f, 0.07f); ring(4.55f, 0.07f, 4.72f, -0.05f);
    ring(4.72f, -0.05f, 4.72f, -0.2f); ring(4.72f, -0.28f, 4.85f, FLOOR_Y);
    material(SILVER, 120);
    ring(4.72f, -0.2f, 4.75f, -0.2f); ring(4.75f, -0.2f, 4.75f, -0.28f); ring(4.75f, -0.28f, 4.72f, -0.28f);
}

// Hierarchical queen: base -> body -> collar -> crown -> (8 points, orb); each child is placed
// relative to its parent inside glPushMatrix / glPopMatrix.
static void queenModel() {
    GLUquadric* q = gluNewQuadric();
    glPushMatrix(); glRotatef(-90, 1, 0, 0);                         // GLU builds along +z -> stand it up
    gluDisk(q, 0, 0.34, 32, 1); gluCylinder(q, 0.34, 0.30, 0.10, 32, 1);           // base
    glTranslatef(0, 0, 0.10); glutSolidTorus(0.04, 0.28, 12, 32);
    gluCylinder(q, 0.25, 0.10, 0.56, 32, 1);                                         // body
    glPushMatrix(); glTranslatef(0, 0, 0.56); glutSolidTorus(0.035, 0.13, 12, 32);  // collar node
    gluCylinder(q, 0.10, 0.19, 0.27, 32, 1); glTranslatef(0, 0, 0.27);               // crown node
    for (int i = 0; i < 8; i++) {                                                    // crown points
        glPushMatrix(); glRotatef(45.0f * i, 0, 0, 1); glTranslatef(0.19f, 0, 0);
        glutSolidSphere(0.035, 10, 8); glPopMatrix();
    }
    glTranslatef(0, 0, -0.03); gluDisk(q, 0, 0.18, 32, 1);
    glTranslatef(0, 0, 0.09); glutSolidSphere(0.06, 16, 12);                         // orb
    glPopMatrix(); glPopMatrix();
    gluDeleteQuadric(q);
}

static glm::vec3 queenPos(int c) {        // animated position: glide between rows + jump arc
    const Anim& a = app.anim[c];
    float t = std::min(a.t, 1.0f), s = t * t * (3 - 2 * t), lift = (a.from != a.to) ? 0.5f * std::sin(3.14159f * t) : 0;   // smoothstep + arc
    return glm::vec3(c - 3.5f, lift, 3.5f - (a.from + (a.to - a.from) * s));
}

static bool attacked(int c) {
    for (int o = 0; o < N; o++)
        if (o != c && app.board.row[o] >= 0 && attacks(c, app.board.row[c], o, app.board.row[o])) return true;
    return false;
}

static void drawQueens() {
    for (int c = 0; c < N; c++) {
        if (app.board.row[c] < 0) continue;
        glPushMatrix(); glMultMatrixf(glm::value_ptr(glm::translate(glm::mat4(1), queenPos(c))));   // model matrix
        material(attacked(c) ? RED : PEARL, 100);
        glCallList(queenList); glPopMatrix();
    }
}

static void squares(bool colored) {      // 64 crystal squares, navy / ice
    glBegin(GL_QUADS); glNormal3f(0, 1, 0);
    for (int c = 0; c < N; c++)
        for (int r = 0; r < N; r++) {
            if (colored) material((c + r) % 2 ? ICE : NAVY, 120);
            float x = c - HALF, z = HALF - r;
            glTexCoord2f(0, 0); glVertex3f(x, 0, z);         glTexCoord2f(1, 0); glVertex3f(x + 1, 0, z);
            glTexCoord2f(1, 1); glVertex3f(x + 1, 0, z - 1); glTexCoord2f(0, 1); glVertex3f(x, 0, z - 1);
        }
    glEnd();
}

void Scene::init() {
    makeTexture();
    frameList = glGenLists(2); queenList = frameList + 1;                         // display lists
    glNewList(frameList, GL_COMPILE); frameModel(); glEndList();
    glNewList(queenList, GL_COMPILE); queenModel(); glEndList();
    const GLfloat white[] = {1, 1, 1, 1}, fill[] = {0.25f, 0.3f, 0.45f, 1}, amb[] = {0.18f, 0.2f, 0.26f, 1};
    glLightfv(GL_LIGHT0, GL_DIFFUSE, white); glLightfv(GL_LIGHT0, GL_SPECULAR, white);   // key light
    glLightfv(GL_LIGHT1, GL_DIFFUSE, fill);                                               // blue fill light
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb); glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
    glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);           // highlights on textures
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_LIGHT1); glEnable(GL_NORMALIZE); glEnable(GL_DEPTH_TEST);
    const GLfloat fog[] = {0.02f, 0.03f, 0.08f, 1};                               // linear fog = background
    glFogi(GL_FOG_MODE, GL_LINEAR); glFogf(GL_FOG_START, 22); glFogf(GL_FOG_END, 55); glFogfv(GL_FOG_COLOR, fog); glClearColor(fog[0], fog[1], fog[2], 1);
}

static void setLights() {                 // positions are transformed by the current modelview matrix
    const GLfloat fillDir[] = {4, 3, -6, 0};                                      // w = 0: directional
    glLightfv(GL_LIGHT0, GL_POSITION, LIGHT_POS); glLightfv(GL_LIGHT1, GL_POSITION, fillDir);
}

void Scene::draw(int w, int h) {
    float y = glm::radians(yaw), p = glm::radians(pitch);
    view = glm::lookAt(dist * glm::vec3(std::cos(p) * std::sin(y), std::sin(p), std::cos(p) * std::cos(y)), glm::vec3(0), glm::vec3(0, 1, 0));
    proj = glm::translate(glm::mat4(1), glm::vec3(-230.0f / w, 150.0f / h, 0))     // shift: room for the UI
         * glm::perspective(glm::radians(45.0f), (float)w / h, 0.1f, 200.0f);
    viewport = glm::vec4(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadMatrixf(glm::value_ptr(proj));
    glMatrixMode(GL_MODELVIEW);  glLoadMatrixf(glm::value_ptr(view)); glEnable(GL_FOG); glEnable(GL_STENCIL_TEST);

    // 1) stencil = 1 on the squares   2) reflection: mirrored queens (scale y by -1) only where stencil = 1
    glStencilFunc(GL_ALWAYS, 1, 0xFF); glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(0, 0, 0, 0); glDepthMask(GL_FALSE); squares(false); glColorMask(1, 1, 1, 1); glDepthMask(GL_TRUE);
    glStencilFunc(GL_EQUAL, 1, 0xFF); glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glPushMatrix(); glScalef(1, -1, 1); setLights(); drawQueens(); glPopMatrix();
    setLights();

    // 3) floor outside the board (tessellated for per-vertex lighting)   4) the board's shadow on the floor
    glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
    material(FLOOR_C, 10);
    glBegin(GL_QUADS); glNormal3f(0, 1, 0);
    for (float i = -60; i < 60; i += 2)
        for (float j = -60; j < 60; j += 2) { glVertex3f(i, FLOOR_Y, j); glVertex3f(i, FLOOR_Y, j + 2); glVertex3f(i + 2, FLOOR_Y, j + 2); glVertex3f(i + 2, FLOOR_Y, j); }
    glEnd();
    glm::vec4 P(0, 1, 0, -(FLOOR_Y + 0.003f)), L = glm::make_vec4(LIGHT_POS);
    glm::mat4 S = glm::dot(P, L) * glm::mat4(1) - glm::outerProduct(L, P);         // planar shadow matrix
    glStencilFunc(GL_EQUAL, 0, 0xFF); glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);      // darken each pixel once
    glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0.03f, 0.45f);
    glPushMatrix(); glMultMatrixf(glm::value_ptr(S));                              // flatten the board box
    glTranslatef(0, (0.07f + FLOOR_Y) / 2, 0); glScalef(9.7f, 0.07f - FLOOR_Y, 9.7f); glutSolidCube(1); glPopMatrix();
    glEnable(GL_LIGHTING); glDisable(GL_STENCIL_TEST);

    // 5) frame   6) translucent crystal squares over the reflection   7) queens   8) attack lines
    glCallList(frameList);
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, crystalTex); squares(true); glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    drawQueens();
    glDisable(GL_LIGHTING); glEnable(GL_BLEND); glColor4f(1, 0.25f, 0.25f, 0.6f);
    glBegin(GL_LINES);
    for (int i = 0; i < N; i++)
        for (int j = i + 1; j < N; j++)
            if (app.board.row[i] >= 0 && app.board.row[j] >= 0 && attacks(i, app.board.row[i], j, app.board.row[j])) {
                glm::vec3 a = queenPos(i), b = queenPos(j);
                glVertex3f(a.x, 0.7f + a.y, a.z); glVertex3f(b.x, 0.7f + b.y, b.z);
            }
    glEnd();
    glDisable(GL_BLEND); glEnable(GL_LIGHTING); glDisable(GL_FOG);
}

void Scene::orbit(float dYaw, float dPitch) { yaw += dYaw; pitch = std::min(85.0f, std::max(10.0f, pitch + dPitch)); }
void Scene::zoom(float f) { dist = std::min(40.0f, std::max(8.0f, dist * f)); }

bool Scene::pick(int x, int y, int& col, int& row) {      // ray from the near to the far plane, hit y = 0
    glm::vec3 a = glm::unProject(glm::vec3(x, viewport.w - y, 0), view, proj, viewport);
    glm::vec3 b = glm::unProject(glm::vec3(x, viewport.w - y, 1), view, proj, viewport);
    if (std::fabs(b.y - a.y) < 1e-6f) return false;
    glm::vec3 hit = a + (b - a) * (-a.y / (b.y - a.y));
    col = (int)std::floor(hit.x + HALF); row = (int)std::floor(HALF - hit.z);
    return col >= 0 && col < N && row >= 0 && row < N;
}
