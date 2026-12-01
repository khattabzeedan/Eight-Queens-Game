// =====================================================================
//  File   : Visualization.cpp
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: Heat-map, best moves, attack lines, hover.
// =====================================================================
#include "Visualization.h"
#include "ChessBoard.h"
#include "Config.h"
#include "Scene.h"
#include "Simulation.h"
#include "ViewOptions.h"

#include <GL/glew.h>
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
    bool hoverValid = false;
    int  hoverCol = 0, hoverRow = 0;

    int  hTable[Config::N][Config::N];
    int  minH = 0, maxH = 0;
    bool tableValid = false;

    // The heat-map is shown for a complete board that is not in the middle
    // of a random restart (all queens flying).
    bool heatmapVisible() {
        if (!gView.heatmap) return false;
        if (!HillClimbing::isComplete(Simulation::board())) return false;
        float flash;
        if (Simulation::restartFlash(flash) && Simulation::isAnimating()) return false;
        return true;
    }

    void computeTable() {
        const Board& b = Simulation::board();
        HillClimbing::successorTable(b, hTable);
        minH = 1 << 30; maxH = 0;
        for (int c = 0; c < Config::N; ++c)
            for (int r = 0; r < Config::N; ++r) {
                if (r == b[c]) continue;               // the queen's own square is not a successor
                minH = std::min(minH, hTable[c][r]);
                maxH = std::max(maxH, hTable[c][r]);
            }
        tableValid = true;
    }

    // green (low h, good) -> yellow -> red (high h, bad)
    void heatColor(int h, float out[4]) {
        const float t = (maxH > minH) ? (float)(h - minH) / (maxH - minH) : 0.0f;
        out[0] = std::min(1.0f, 2.0f * t);
        out[1] = std::min(1.0f, 2.0f * (1.0f - t)) * 0.85f;
        out[2] = 0.15f;
        out[3] = 0.50f;
    }

    // The square the algorithm will move to in the NEXT step (playback only)
    bool nextMove(int& col, int& row) {
        if (Simulation::state() != AppState::Playback) return false;
        const int i = Simulation::stepIndex() + 1;
        if (i >= Simulation::stepCount() || Simulation::isAnimating()) return false;
        const SearchStep& s = Simulation::result().steps[i];
        if (s.type != StepType::Move && s.type != StepType::Sideways) return false;
        col = s.col; row = s.toRow;
        return true;
    }

    void beginOverlay() {
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);   // transparent layers must not hide each other
    }

    void endOverlay() {
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
}

namespace Visualization {

void setHover(bool valid, int col, int row) {
    hoverValid = valid; hoverCol = col; hoverRow = row;
}

void drawBoardOverlays() {
    beginOverlay();
    tableValid = false;

    if (heatmapVisible()) {
        computeTable();
        const Board& b = Simulation::board();
        float rgba[4];
        for (int c = 0; c < Config::N; ++c)
            for (int r = 0; r < Config::N; ++r) {
                if (r == b[c]) continue;
                heatColor(hTable[c][r], rgba);
                ChessBoard::drawSquareOverlay(c, r, rgba, 0.03f, 0.004f);
            }
        // gold outline on every best successor (pulsing)
        const float pulse = 0.6f + 0.4f * std::sin(Simulation::time() * 5.0f);
        float gold[4] = { Config::BEST_MOVE[0], Config::BEST_MOVE[1], Config::BEST_MOVE[2],
                          Config::BEST_MOVE[3] * pulse };
        for (int c = 0; c < Config::N; ++c)
            for (int r = 0; r < Config::N; ++r)
                if (r != b[c] && hTable[c][r] == minH)
                    ChessBoard::drawSquareOutline(c, r, gold, 3.0f, 0.008f);

        int nc, nr;
        if (nextMove(nc, nr)) {
            const float white[4] = { 1.0f, 1.0f, 1.0f, 0.95f };
            ChessBoard::drawSquareOutline(nc, nr, white, 5.0f, 0.010f);
        }
    }

    // where the moving queen came from
    const int moving = Simulation::movingColumn();
    if (moving >= 0) {
        const SearchStep& s = Simulation::currentStep();
        const float ghost[4] = { 0.3f, 0.9f, 1.0f, 0.9f };
        ChessBoard::drawSquareOutline(s.col, s.fromRow, ghost, 3.0f, 0.012f);
    }

    if (hoverValid && Simulation::state() == AppState::Editing) {
        ChessBoard::drawSquareOverlay(hoverCol, hoverRow, Config::HOVER_COLOR, 0.0f, 0.006f);
        const float edge[4] = { 0.4f, 0.9f, 1.0f, 0.9f };
        ChessBoard::drawSquareOutline(hoverCol, hoverRow, edge, 2.0f, 0.012f);
    }
    endOverlay();
}

void drawAttackLines() {
    if (!gView.attacks) return;
    const Board& b = Simulation::board();
    beginOverlay();
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(2.5f);
    glColor4fv(Config::ATTACK_LINE);
    glBegin(GL_LINES);
    for (int i = 0; i < Config::N; ++i) {
        if (b[i] < 0 || !Simulation::queen(i).visible) continue;
        for (int j = i + 1; j < Config::N; ++j) {
            if (b[j] < 0 || !Simulation::queen(j).visible) continue;
            if (!HillClimbing::attacks(i, b[i], j, b[j])) continue;
            const glm::vec3 a = Scene::queenHeadPosition(i);
            const glm::vec3 c = Scene::queenHeadPosition(j);
            glVertex3f(a.x, a.y, a.z);
            glVertex3f(c.x, c.y, c.z);
        }
    }
    glEnd();
    glLineWidth(1.0f);
    glDisable(GL_LINE_SMOOTH);
    endOverlay();
}

void drawHeatmapNumbers() {
    if (gView.labels) ChessBoard::drawLabels();
    if (!tableValid) return;
    const Board& b = Simulation::board();
    glDisable(GL_LIGHTING);        // depth test stays on: queens hide the numbers behind them
    char buf[8];
    for (int c = 0; c < Config::N; ++c)
        for (int r = 0; r < Config::N; ++r) {
            if (r == b[c]) continue;
            std::snprintf(buf, sizeof(buf), "%d", hTable[c][r]);
            const glm::vec3 p = ChessBoard::squareCenter(c, (float)r) + glm::vec3(0.0f, 0.02f, 0.0f);
            if (hTable[c][r] == minH) glColor3f(1.0f, 1.0f, 0.6f);
            else                      glColor3f(0.08f, 0.06f, 0.05f);
            ChessBoard::drawText3D(p, buf, GLUT_BITMAP_HELVETICA_18);
        }
    glEnable(GL_LIGHTING);
}

} // namespace Visualization
