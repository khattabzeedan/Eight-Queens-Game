// Eight Queens: Interactive 3D Hill Climbing Visualizer - Computer Graphics Project 2026
// Abood Aqel (202313199): Scene & Graphics | Khattab Zeedan (202310229): Algorithm & Interaction
// main.cpp (shared): window, GLUT callbacks, playback and animation
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include "App.h"

App app;
static int winW = 1280, winH = 800, lastX, lastY, downX, downY;
static bool leftDown = false;
static auto lastTime = std::chrono::steady_clock::now();

static void animateTo(const Board& b, float duration) {    // every queen that changes row glides to it
    for (int c = 0; c < N; c++) {
        Anim& a = app.anim[c];
        float now = a.from + (a.to - a.from) * std::min(a.t, 1.0f);
        a = {app.board.row[c] < 0 ? (float)b.row[c] : now, (float)b.row[c], b.row[c] == app.board.row[c] ? 1.0f : 0.0f, duration};
    }
    app.board = b;
}

static void showStep(int i) {
    const Step& s = app.trace[app.algo][app.index = i];
    animateTo(s.b, (s.type == RESTART ? 1.0f : 0.6f) / app.speed);
    if (i > 0) playSound(s.type == RESTART ? "restart" : "move");
    if (i > 0 && i == (int)app.trace[app.algo].size() - 1) playSound(s.h ? "stuck" : "solved");
}

static void edit(const Board& b) { app.ran = app.playing = false; app.start = b; animateTo(b, 0.3f); }

void doAction(Action a) {
    int last = app.ran ? (int)app.trace[app.algo].size() - 1 : 0;
    switch (a) {
    case BASIC: case DEVELOPED: app.algo = (a == DEVELOPED); if (app.ran) { app.playing = false; showStep(0); } break;
    case RANDOM: edit(randomBoard()); break;
    case CLEAR:  { Board b; std::fill(b.row, b.row + N, -1); edit(b); } break;
    case RUN: if (std::count(app.start.row, app.start.row + N, -1) > 0) break;   // all 8 queens needed
        for (int k = 0; k < 2; k++) app.trace[k] = hillClimbing(app.start, k == 1);   // same start board
        app.ran = true; app.playing = false; showStep(0); break;
    case EDIT:   if (app.ran) edit(app.start); break;
    case PREV:   if (app.ran && app.index > 0) { app.playing = false; showStep(app.index - 1); } break;   // step back
    case NEXT:   if (app.ran && app.index < last) showStep(app.index + 1); break;
    case PLAY:   if (app.ran) { if (app.index == last) showStep(0); app.playing = !app.playing; } break;
    case RESET:  if (app.ran) { app.playing = false; showStep(0); } break;
    case SLOWER: app.speed = std::max(0.25f, app.speed / 2); break;
    case FASTER: app.speed = std::min(32.0f, app.speed * 2); break;
    }
}

static void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    Scene::draw(winW, winH);
    Interface::draw(winW, winH);
    glutSwapBuffers();
}

static void idle() {                                        // ~60 FPS: animation + automatic playback
    auto now = std::chrono::steady_clock::now();
    float dt = std::chrono::duration<float>(now - lastTime).count();
    if (dt < 1.0f / 60) return;
    lastTime = now;
    bool moving = false;
    for (Anim& a : app.anim) { a.t = std::min(1.0f, a.t + dt / a.dur); moving |= a.t < 1; }
    if (app.playing && !moving && (app.timer += dt) > 0.25f / app.speed) {
        app.timer = 0;
        if (app.index + 1 < (int)app.trace[app.algo].size()) showStep(app.index + 1); else app.playing = false;
    }
    glutPostRedisplay();
}

static void mouse(int button, int state, int x, int y) {
    int col, row;
    if (button == 3 || button == 4) { if (state == GLUT_DOWN) Scene::zoom(button == 3 ? 0.9f : 1.1f); return; }
    if (button != GLUT_LEFT_BUTTON) return;
    if ((leftDown = (state == GLUT_DOWN))) { lastX = downX = x; lastY = downY = y; return; }
    int b = Interface::buttonAt(x, y, winW, winH);
    if (b >= 0) doAction((Action)b);
    else if (std::abs(x - downX) + std::abs(y - downY) < 5 && !app.ran && Scene::pick(x, y, col, row)) {
        Board nb = app.start;                               // click a square: place / move / remove a queen
        nb.row[col] = (nb.row[col] == row) ? -1 : row;
        edit(nb); playSound("move");
    }
}

static void motion(int x, int y) {                          // drag: orbit the camera
    if (leftDown) Scene::orbit(-(x - lastX) * 0.4f, (y - lastY) * 0.4f);
    lastX = x; lastY = y;
}

static void keyboard(unsigned char k, int, int) {           // Enter run, Space play, P prev, N next, R reset, Esc quit
    if (k == 13) doAction(RUN); else if (k == ' ') doAction(PLAY); else if (k == 'n') doAction(NEXT); else if (k == 'p') doAction(PREV);
    else if (k == 'r') doAction(RESET); else if (k == 27) glutLeaveMainLoop();
}

int main(int argc, char** argv) {
    std::srand((unsigned)std::time(nullptr));
    glutInit(&argc, argv);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_STENCIL);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("Eight Queens - Hill Climbing Visualizer");
    if (glewInit() != GLEW_OK) return 1;
    Scene::init();
    doAction(CLEAR);
    glutDisplayFunc(display); glutIdleFunc(idle);                // event callbacks
    glutMouseFunc(mouse); glutMotionFunc(motion); glutKeyboardFunc(keyboard);
    glutReshapeFunc([](int w, int h) { winW = w; winH = std::max(h, 1); glViewport(0, 0, w, winH); });
    glutMouseWheelFunc([](int, int dir, int, int) { Scene::zoom(dir > 0 ? 0.9f : 1.1f); });
    glutMainLoop();
    return 0;
}
