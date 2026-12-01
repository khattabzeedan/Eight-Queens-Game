// =====================================================================
//  File   : Scene.cpp
//  Owner  : Abood Aqel (202313199) - Member 1: Scene & Graphics
//  Purpose: World rendering and the per-queen transformations.
// =====================================================================
#include "Scene.h"
#include "ChessBoard.h"
#include "Config.h"
#include "Lighting.h"
#include "QueenModel.h"
#include "Shadows.h"
#include "Simulation.h"
#include "ViewOptions.h"

#include <GL/glew.h>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace {

    bool solvedNow() {
        return Simulation::state() == AppState::Playback && Simulation::isFinished() &&
               Simulation::result().solved;
    }

    // Is the queen of column c attacked by any other queen on the logical board?
    bool isAttacked(int c) {
        const Board& b = Simulation::board();
        if (b[c] < 0) return false;
        for (int o = 0; o < Config::N; ++o)
            if (o != c && b[o] >= 0 && HillClimbing::attacks(c, b[c], o, b[o])) return true;
        return false;
    }

    // Model matrix of queen c:  T(square + lift) * R(lean) * S(scale)
    glm::mat4 queenModelMatrix(int c) {
        const QueenVisual& v = Simulation::queen(c);
        glm::vec3 pos = ChessBoard::squareCenter(c, v.row());
        pos.y += v.lift();
        if (solvedNow())   // celebration: gentle bobbing wave
            pos.y += 0.06f * (0.5f + 0.5f * std::sin(Simulation::time() * 4.0f + c * 0.8f));

        glm::mat4 m(1.0f);
        m = glm::translate(m, pos);
        m = glm::rotate(m, glm::radians(-v.tilt()), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::scale(m, glm::vec3(Config::QUEEN_SCALE));
        return m;
    }

    float crownSpin(int c) {
        const QueenVisual& v = Simulation::queen(c);
        if (solvedNow()) return Simulation::time() * 120.0f;   // spinning crowns
        if (v.animating() && v.hop > 0.0f) return v.eased() * 360.0f;
        return 0.0f;
    }

    void drawQueenGeometry(bool shadowPass) {
        const int moving = Simulation::movingColumn();
        const bool solved = solvedNow();
        for (int c = 0; c < Config::N; ++c) {
            if (!Simulation::queen(c).visible) continue;
            if (!shadowPass) {
                if (solved)               Lighting::setMaterial(Config::MAT_QUEEN_SOLVED);
                else if (c == moving)     Lighting::setMaterial(Config::MAT_QUEEN_MOVING);
                else if (isAttacked(c))   Lighting::setMaterial(Config::MAT_QUEEN_ATTACKED);
                else                      Lighting::setMaterial(Config::MAT_QUEEN_SAFE);
            }
            glPushMatrix();
            glMultMatrixf(glm::value_ptr(queenModelMatrix(c)));
            QueenModel::draw(crownSpin(c), shadowPass);
            glPopMatrix();
        }
    }
}

namespace Scene {

void init() {
    ChessBoard::init();
    QueenModel::init();
}

void drawBackground(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glBegin(GL_QUADS);                       // Gouraud-interpolated colors
    glColor3fv(Config::BG_BOTTOM); glVertex2f(0.0f, 0.0f); glVertex2f((float)width, 0.0f);
    glColor3fv(Config::BG_TOP);    glVertex2f((float)width, (float)height); glVertex2f(0.0f, (float)height);
    glEnd();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void drawEnvironment() {
    ChessBoard::drawTable();
    ChessBoard::drawFrame();

    Shadows::beginReceiver();     // squares write stencil = 1
    ChessBoard::drawSquares();
    Shadows::endReceiver();

    if (gView.shadows && Shadows::begin(Lighting::shadowLight())) {
        drawQueenGeometry(true);  // same queens, flattened by the shadow matrix
        Shadows::end();
    }
}

void drawQueens() {
    drawQueenGeometry(false);
}

glm::vec3 queenHeadPosition(int c) {
    const glm::mat4 m = queenModelMatrix(c);
    return glm::vec3(m * glm::vec4(0.0f, 0.78f, 0.0f, 1.0f));   // a point on the neck
}

} // namespace Scene
