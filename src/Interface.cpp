// Interface.cpp - Khattab Zeedan (202310229): 2D overlay drawn with an orthographic projection
#include "App.h"
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <algorithm>
#include <cstdio>
#include <string>
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

static const char* NAMES[] = {"Basic", "Developed", "Random", "Clear", "Run", "Edit", "Next", "Play", "Reset", "Slower", "Faster"};
static const int BW = 125, BH = 30, GAP = 8, PANEL_W = 2 * BW + 3 * GAP;   // buttons in a 2-column grid

void playSound(const char* name) {                                        // Windows built-in sound (winmm)
#ifdef _WIN32
    PlaySoundA((std::string("media/") + name + ".wav").c_str(), NULL, SND_FILENAME | SND_ASYNC);
#endif
    (void)name;
}

static void text(float x, float y, const std::string& s, void* font = GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2f(x, y); for (char c : s) glutBitmapCharacter(font, c);
}

static void panel(float x, float y, float w, float h) { glColor4f(0.03f, 0.05f, 0.13f, 0.85f); glRectf(x, y, x + w, y + h); }

static void buttonRect(int a, int w, int h, int& x, int& y, int& bw) {    // Reset takes a whole row
    int row = a < RESET ? a / 2 : (a == RESET ? 4 : 5), col = a < RESET ? a % 2 : (a == FASTER);
    bw = (a == RESET) ? 2 * BW + GAP : BW;
    x = w - PANEL_W - 10 + GAP + col * (BW + GAP);
    y = h - 20 - (row + 1) * (BH + GAP);
}

int Interface::buttonAt(int mx, int my, int w, int h) {
    for (int a = 0, x, y, bw; a <= FASTER; a++)
        if (buttonRect(a, w, h, x, y, bw), mx >= x && mx < x + bw && h - my >= y && h - my < y + BH) return a;
    return -1;
}

// h of every recorded step, drawn upside down: higher = fewer attacking pairs, the top line is h = 0.
static void chart(int w) {
    const float x0 = 20, y0 = 20, cw = w - 40.0f, ch = 130;               // full width of the window
    panel(x0 - 10, y0 - 10, cw + 20, ch + 34);
    glColor3f(0.75f, 0.8f, 0.95f);
    text(x0, y0 + ch + 8, "Search landscape  (higher = fewer attacking pairs, top = h 0)");
    if (!app.ran) return;
    int maxH = 1; size_t len = 2;
    for (auto& t : app.trace) { len = std::max(len, t.size()); for (auto& s : t) maxH = std::max(maxH, s.h); }
    auto X = [&](size_t i) { return x0 + 40 + (cw - 230) * i / (float)(len - 1); };
    auto Y = [&](int hv) { return y0 + ch * (1.0f - hv / (float)maxH); };
    glColor3f(0.4f, 0.85f, 0.6f); text(x0, Y(0) - 4, "h=0"); text(x0, Y(maxH) - 4, "h=" + std::to_string(maxH));
    const float col[2][3] = {{1, 1, 1}, {0.35f, 0.7f, 1}};                // Basic white, Developed blue
    for (int a = 0; a < 2; a++) {
        const std::vector<Step>& t = app.trace[a];
        glColor3fv(col[a]); glLineWidth(a == app.algo ? 2.5f : 1.2f);
        glBegin(GL_LINE_STRIP); for (size_t i = 0; i < t.size(); i++) glVertex2f(X(i), Y(t[i].h)); glEnd();
        float ex = X(t.size() - 1), ey = Y(t.back().h);                    // mark and name the end
        glPointSize(7); glBegin(GL_POINTS); glVertex2f(ex, ey); glEnd();
        std::string end = t.back().h ? "local minimum h=" + std::to_string(t.back().h) : "global minimum h=0";
        text(ex + 8, ey + (a ? 6 : -14), std::string(NAMES[a]) + ": " + end);
    }
    glLineWidth(1); glColor4f(1, 1, 1, 0.4f);                              // current step
    glBegin(GL_LINES); glVertex2f(X(app.index), y0); glVertex2f(X(app.index), y0 + ch); glEnd();
}

static void info(int w, int h) {                                        // under the buttons
    char buf[100];
    const float x = w - PANEL_W - 10.0f + 12, y = h - 60.0f - 6 * (BH + GAP);
    panel(x - 12, y - 120, PANEL_W, 140); glColor3f(0.85f, 0.9f, 1);
    text(x, y, "EIGHT QUEENS - HILL CLIMBING");
    text(x, y - 20, app.algo ? "Developed: Random Restart + Sideways (100)" : "Basic: Steepest-Ascent Hill Climbing");
    std::snprintf(buf, sizeof buf, "h = %d attacking pairs", attackingPairs(app.board));
    text(x, y - 40, buf);
    if (!app.ran) { text(x, y - 60, "Place one queen per column,"); text(x, y - 80, "then press Run."); return; }
    const std::vector<Step>& t = app.trace[app.algo];
    int restarts = 0, moves = 0, remaining = 0;
    for (int i = 1; i < (int)t.size(); i++) {
        if (t[i].type == RESTART) restarts += (i <= app.index);
        else (i <= app.index ? moves : remaining)++;
    }
    std::snprintf(buf, sizeof buf, "Step %d/%d   Moves %d   Remaining %d", app.index, (int)t.size() - 1, moves, remaining);
    text(x, y - 60, buf);
    std::snprintf(buf, sizeof buf, "Restarts %d   Speed %gx", restarts, app.speed);
    text(x, y - 80, buf);
    if (app.index == (int)t.size() - 1) text(x, y - 100, t.back().h ? "Result: local minimum" : "Result: global minimum (h = 0)");
}

void Interface::draw(int w, int h) {
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    info(w, h);
    chart(w);
    panel(w - PANEL_W - 10.0f, h - 26.0f - 6 * (BH + GAP), PANEL_W, 6 * (BH + GAP) + 16.0f);
    for (int a = 0, x, y, bw; a <= FASTER; a++) {
        buttonRect(a, w, h, x, y, bw);
        bool on = (a == BASIC && app.algo == 0) || (a == DEVELOPED && app.algo == 1) || (a == PLAY && app.playing);
        glColor4f(on ? 0.2f : 0.1f, on ? 0.4f : 0.16f, on ? 0.85f : 0.32f, 0.95f); glRecti(x, y, x + bw, y + BH);
        std::string s = (a == PLAY && app.playing) ? "Pause" : NAMES[a]; glColor3f(0.95f, 0.97f, 1);
        text(x + (bw - glutBitmapLength(GLUT_BITMAP_HELVETICA_12, (const unsigned char*)s.c_str())) / 2.0f, y + 11.0f, s);
    }
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
}
