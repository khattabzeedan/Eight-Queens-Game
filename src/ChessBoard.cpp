// =====================================================================
//  File   : ChessBoard.cpp
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: Geometry of the board, frame and table in VBOs.
// =====================================================================
#include "ChessBoard.h"
#include "Config.h"
#include "Lighting.h"
#include "Textures.h"

#include <GL/freeglut.h>
#include <cstdio>
#include <vector>

namespace {

    const int FLOATS_PER_VERTEX = 11;   // position(3) normal(3) color(3) uv(2)

    struct Mesh {
        GLuint vbo = 0;
        GLsizei vertexCount = 0;
    };

    Mesh squaresMesh, frameMesh, tableMesh;
    GLuint marbleTex = 0, woodTex = 0;

    const float HALF = Config::N * Config::SQUARE_SIZE * 0.5f;

    // Append one vertex to an interleaved array
    void addVertex(std::vector<GLfloat>& v, const glm::vec3& p, const glm::vec3& n,
                   const GLfloat* color, float u, float t) {
        v.insert(v.end(), { p.x, p.y, p.z, n.x, n.y, n.z, color[0], color[1], color[2], u, t });
    }

    // A quad (p0 p1 p2 p3 counter-clockwise) = two triangles
    void addQuad(std::vector<GLfloat>& v, const glm::vec3 p[4], const glm::vec3& n,
                 const GLfloat* color, const glm::vec2 uv[4]) {
        const int order[6] = { 0, 1, 2, 0, 2, 3 };
        for (int i : order) addVertex(v, p[i], n, color, uv[i].x, uv[i].y);
    }

    Mesh uploadMesh(const std::vector<GLfloat>& data) {
        Mesh m;
        glGenBuffers(1, &m.vbo);                                   // generate VBO
        glBindBuffer(GL_ARRAY_BUFFER, m.vbo);                      // bind
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(GLfloat), data.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);                          // unbind
        m.vertexCount = (GLsizei)(data.size() / FLOATS_PER_VERTEX);
        return m;
    }

    void drawMesh(const Mesh& m, GLuint texture) {
        glEnable(GL_COLOR_MATERIAL);              // vertex color -> ambient & diffuse
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);   // texel * lit color

        glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);

        const GLsizei stride = FLOATS_PER_VERTEX * sizeof(GLfloat);
        glVertexPointer(3, GL_FLOAT, stride, (void*)0);
        glNormalPointer(GL_FLOAT, stride, (void*)(3 * sizeof(GLfloat)));
        glColorPointer(3, GL_FLOAT, stride, (void*)(6 * sizeof(GLfloat)));
        glTexCoordPointer(2, GL_FLOAT, stride, (void*)(9 * sizeof(GLfloat)));

        glDrawArrays(GL_TRIANGLES, 0, m.vertexCount);

        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_COLOR_ARRAY);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_COLOR_MATERIAL);
    }

    // ---------------------------------------------------------------------
    // 64 squares, each with a different part of the marble texture
    // ---------------------------------------------------------------------
    void buildSquares() {
        std::vector<GLfloat> v;
        const float S = Config::SQUARE_SIZE;
        const float y = Config::BOARD_TOP_Y;
        const glm::vec3 up(0.0f, 1.0f, 0.0f);

        for (int c = 0; c < Config::N; ++c) {
            for (int r = 0; r < Config::N; ++r) {
                const float x0 = -HALF + c * S, x1 = x0 + S;
                const float z1 = HALF - r * S, z0 = z1 - S;     // row grows towards -z
                const glm::vec3 p[4] = { {x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0} };

                // pseudo-random offset into the texture so squares look different
                const float ou = ((c * 37 + r * 91) % 97) / 97.0f;
                const float ov = ((c * 53 + r * 17) % 89) / 89.0f;
                const float k = 0.45f;                            // part of the texture per square
                const glm::vec2 uv[4] = { {ou, ov}, {ou + k, ov}, {ou + k, ov + k}, {ou, ov + k} };

                const bool light = ((c + r) % 2) == 1;            // (0,0) is a dark square
                addQuad(v, p, up, light ? Config::LIGHT_SQUARE : Config::DARK_SQUARE, uv);
            }
        }
        squaresMesh = uploadMesh(v);
    }

    // ---------------------------------------------------------------------
    // Frame: raised top ring, inner lip, outer sides (wood texture)
    // ---------------------------------------------------------------------
    void buildFrame() {
        std::vector<GLfloat> v;
        const float in  = HALF;
        const float out = HALF + Config::FRAME_WIDTH;
        const float top = Config::BOARD_TOP_Y + Config::FRAME_LIP;
        const float bottom = Config::BOARD_TOP_Y - Config::BOARD_THICKNESS;
        const GLfloat* col = Config::FRAME_TINT;
        const float tex = 0.12f;   // texture coordinates per world unit

        // Each side described by a corner direction; built with 4 rotations
        // (x, z) of the inner and outer corners, going counter-clockwise.
        const glm::vec2 innerC[4] = { {-in,  in}, { in,  in}, { in, -in}, {-in, -in} };
        const glm::vec2 outerC[4] = { {-out, out}, { out, out}, { out, -out}, {-out, -out} };
        const glm::vec3 outward[4] = { {0, 0, 1}, {1, 0, 0}, {0, 0, -1}, {-1, 0, 0} };

        for (int s = 0; s < 4; ++s) {
            const int e = (s + 1) % 4;
            const float len = Config::N * Config::SQUARE_SIZE + 2.0f * Config::FRAME_WIDTH;

            // top ring (trapezoid)
            {
                const glm::vec3 p[4] = { {outerC[s].x, top, outerC[s].y}, {outerC[e].x, top, outerC[e].y},
                                         {innerC[e].x, top, innerC[e].y}, {innerC[s].x, top, innerC[s].y} };
                const glm::vec2 uv[4] = { {0, 0}, {len * tex, 0}, {len * tex, Config::FRAME_WIDTH * tex * 3},
                                          {0, Config::FRAME_WIDTH * tex * 3} };
                addQuad(v, p, glm::vec3(0, 1, 0), col, uv);
            }
            // outer side
            {
                const glm::vec3 p[4] = { {outerC[s].x, bottom, outerC[s].y}, {outerC[e].x, bottom, outerC[e].y},
                                         {outerC[e].x, top, outerC[e].y}, {outerC[s].x, top, outerC[s].y} };
                const glm::vec2 uv[4] = { {0, 0}, {len * tex, 0}, {len * tex, 0.05f}, {0, 0.05f} };
                addQuad(v, p, outward[s], col, uv);
            }
            // inner lip (faces the board)
            {
                const glm::vec3 p[4] = { {innerC[e].x, Config::BOARD_TOP_Y, innerC[e].y},
                                         {innerC[s].x, Config::BOARD_TOP_Y, innerC[s].y},
                                         {innerC[s].x, top, innerC[s].y}, {innerC[e].x, top, innerC[e].y} };
                const glm::vec2 uv[4] = { {0, 0}, {len * tex, 0}, {len * tex, 0.02f}, {0, 0.02f} };
                addQuad(v, p, -outward[s], col, uv);
            }
        }
        frameMesh = uploadMesh(v);
    }

    void buildTable() {
        std::vector<GLfloat> v;
        const float h = Config::TABLE_SIZE * 0.5f;
        const float y = Config::BOARD_TOP_Y - Config::BOARD_THICKNESS;
        const float rep = Config::TABLE_TEX_REPEAT;
        const glm::vec3 p[4] = { {-h, y, h}, {h, y, h}, {h, y, -h}, {-h, y, -h} };
        const glm::vec2 uv[4] = { {0, 0}, {rep, 0}, {rep, rep}, {0, rep} };   // GL_REPEAT tiling
        addQuad(v, p, glm::vec3(0, 1, 0), Config::TABLE_TINT, uv);
        tableMesh = uploadMesh(v);
    }
}

namespace ChessBoard {

void init() {
    marbleTex = Textures::createMarbleTexture(Config::MARBLE_TEX_SIZE);
    woodTex   = Textures::loadWoodTexture();
    buildSquares();
    buildFrame();
    buildTable();
}

glm::vec3 squareCenter(int col, float row) {
    const float S = Config::SQUARE_SIZE;
    return glm::vec3(-HALF + (col + 0.5f) * S, Config::BOARD_TOP_Y, HALF - (row + 0.5f) * S);
}

void drawTable() {
    Lighting::setMaterial(Config::MAT_WOOD);
    drawMesh(tableMesh, woodTex);
}

void drawFrame() {
    Lighting::setMaterial(Config::MAT_WOOD);
    drawMesh(frameMesh, woodTex);
}

void drawSquares() {
    Lighting::setMaterial(Config::MAT_BOARD);
    drawMesh(squaresMesh, marbleTex);
}

void drawText3D(const glm::vec3& pos, const char* text, void* font) {
    // center the text horizontally around pos
    const int widthPx = glutBitmapLength(font, (const unsigned char*)text);
    glRasterPos3f(pos.x, pos.y, pos.z);
    glBitmap(0, 0, 0, 0, -widthPx * 0.5f, -4.0f, nullptr);   // move raster position in pixels
    for (const char* c = text; *c; ++c) glutBitmapCharacter(font, *c);
}

void drawLabels() {
    glDisable(GL_LIGHTING);
    glColor3f(0.98f, 0.92f, 0.78f);
    char buf[8];
    const float y = Config::BOARD_TOP_Y + Config::FRAME_LIP + 0.01f;
    const float edge = HALF + Config::FRAME_WIDTH * 0.5f;
    for (int i = 0; i < Config::N; ++i) {
        std::snprintf(buf, sizeof(buf), "C%d", i + 1);           // columns (front edge)
        drawText3D(glm::vec3(squareCenter(i, 0).x, y, edge), buf, GLUT_BITMAP_HELVETICA_12);
        std::snprintf(buf, sizeof(buf), "%d", i + 1);            // rows (left edge)
        drawText3D(glm::vec3(-edge, y, squareCenter(0, (float)i).z), buf, GLUT_BITMAP_HELVETICA_12);
    }
    glEnable(GL_LIGHTING);
}

void drawSquareOverlay(int col, int row, const float rgba[4], float inset, float lift) {
    const glm::vec3 c = squareCenter(col, (float)row);
    const float h = Config::SQUARE_SIZE * 0.5f - inset;
    const float y = Config::BOARD_TOP_Y + lift;
    glColor4fv(rgba);
    glBegin(GL_QUADS);
    glVertex3f(c.x - h, y, c.z + h);
    glVertex3f(c.x + h, y, c.z + h);
    glVertex3f(c.x + h, y, c.z - h);
    glVertex3f(c.x - h, y, c.z - h);
    glEnd();
}

void drawSquareOutline(int col, int row, const float rgba[4], float width, float lift) {
    const glm::vec3 c = squareCenter(col, (float)row);
    const float h = Config::SQUARE_SIZE * 0.5f - 0.04f;
    const float y = Config::BOARD_TOP_Y + lift;
    glLineWidth(width);
    glColor4fv(rgba);
    glBegin(GL_LINE_LOOP);
    glVertex3f(c.x - h, y, c.z + h);
    glVertex3f(c.x + h, y, c.z + h);
    glVertex3f(c.x + h, y, c.z - h);
    glVertex3f(c.x - h, y, c.z - h);
    glEnd();
    glLineWidth(1.0f);
}

} // namespace ChessBoard
