// =====================================================================
//  Eight Queens: Interactive 3D Hill Climbing Algorithm Visualizer
//  Computer Graphics Project 2026 - Dr. Hasan Alhajhamad
//
//    Abood Aqel     (202313199) - Member 1: Scene & Graphics
//    Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//
//  File   : main.cpp
//  Owner  : Shared (both members) - program entry and GLUT callbacks
//  Purpose: Creates the window, initialises GLEW / DevIL / OpenGL state,
//           registers the event callbacks and renders every frame.
//
//  Libraries (as used in the course labs): FreeGLUT, GLEW, GLM, DevIL.
// =====================================================================
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>

#include "Camera.h"
#include "Config.h"
#include "Lighting.h"
#include "Picking.h"
#include "Scene.h"
#include "Simulation.h"
#include "Textures.h"
#include "UI.h"
#include "ViewOptions.h"
#include "Visualization.h"

ViewOptions gView;   // visual layer switches (see ViewOptions.h)

// ---------------------------------------------------------------------
// Globals
// ---------------------------------------------------------------------
using clock_ = std::chrono::steady_clock;
auto lastFrame  = clock_::now();
auto lastUpdate = clock_::now();

int winWidth = Config::WINDOW_WIDTH, winHeight = Config::WINDOW_HEIGHT;

// Mouse tracking
int  lastMouseX = 0, lastMouseY = 0, pressX = 0, pressY = 0;
bool mouseLeftDown = false;
bool dragging = false;        // left button moved far enough = camera orbit
bool pressOnUI = false;

// Right-click menu entries (values above 100 are light modes)
enum MenuId { MENU_LIGHT_BASE = 100 };

// ---------------------------------------------------------------------
// OpenGL state
// ---------------------------------------------------------------------
void initGL() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClearStencil(0);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    if (Config::ENABLE_MSAA) glEnable(GL_MULTISAMPLE);
}

// ---------------------------------------------------------------------
// Display callback: one frame
// ---------------------------------------------------------------------
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    Scene::drawBackground(winWidth, winHeight);

    // ---- 3D: projection + view matrices from GLM ----
    Camera::applyProjection();
    Camera::applyView();
    Lighting::applyPositions();           // lights are placed in world space

    Scene::drawEnvironment();             // table, frame, squares, shadows
    Visualization::drawBoardOverlays();   // heat-map, best moves, hover
    Scene::drawQueens();                  // hierarchical queens
    Visualization::drawAttackLines();     // what h counts
    Visualization::drawHeatmapNumbers();  // numbers + board labels
    Lighting::drawIndicators();

    // ---- 2D overlay ----
    UI::draw(winWidth, winHeight);

    if (UI::takeScreenshotRequest()) {
        char name[64];
        const std::time_t t = std::time(nullptr);
        std::strftime(name, sizeof(name), "screenshot_%Y%m%d_%H%M%S.png", std::localtime(&t));
        const bool ok = Textures::saveScreenshot(name, winWidth, winHeight);
        UI::showToast(ok ? std::string("Saved ") + name : "Could not save the screenshot");
        std::printf("%s %s\n", ok ? "Saved" : "Failed to save", name);
    }

    glutSwapBuffers();
}

// ---------------------------------------------------------------------
// Reshape callback
// ---------------------------------------------------------------------
void reshape(int w, int h) {
    if (h == 0) h = 1;
    winWidth = w;
    winHeight = h;
    Camera::setViewport(w, h);
    Camera::applyProjection();
    UI::layout(w, h);
}

// ---------------------------------------------------------------------
// Idle callback (~60 FPS, like the lab template)
// ---------------------------------------------------------------------
void idle() {
    const auto now = clock_::now();
    const float ms = std::chrono::duration<float, std::milli>(now - lastFrame).count();
    if (ms < 1000.0f / Config::TARGET_FPS) return;
    lastFrame = now;

    float dt = std::chrono::duration<float>(now - lastUpdate).count();
    lastUpdate = now;
    if (dt > 0.1f) dt = 0.1f;             // avoid huge jumps (window dragged, breakpoint...)

    Simulation::update(dt);
    Lighting::update(dt);
    UI::update(dt);
    glutPostRedisplay();
}

// ---------------------------------------------------------------------
// Keyboard
// ---------------------------------------------------------------------
void keyboard(unsigned char key, int, int) {
    using UI::Action;
    if (UI::modalOpen()) {             // any key closes the help / benchmark window
        UI::closeModal();
        return;
    }
    switch (key) {
    case 27:  glutLeaveMainLoop(); break;                     // ESC
    case 13:  UI::doAction(Action::Analyze); break;           // Enter
    case ' ': UI::doAction(Action::PlayPause); break;
    case 'n': case 'N': UI::doAction(Action::Next); break;
    case 'r': case 'R': UI::doAction(Action::Reset); break;
    case 'f': case 'F': UI::doAction(Action::End); break;
    case 'e': case 'E': UI::doAction(Action::Edit); break;
    case 'x': case 'X': UI::doAction(Action::RandomBoard); break;
    case 'c': case 'C': UI::doAction(Action::ClearBoard); break;
    case '1': UI::doAction(Action::ModeBasic); break;
    case '2': UI::doAction(Action::ModeSideways); break;
    case '3': UI::doAction(Action::ModeRestart); break;
    case 'b': case 'B': UI::doAction(Action::Benchmark); break;
    case 'h': case 'H': UI::doAction(Action::ToggleHeatmap); break;
    case 'a': case 'A': UI::doAction(Action::ToggleAttacks); break;
    case 's': case 'S': UI::doAction(Action::ToggleShadows); break;
    case 'g': case 'G': UI::doAction(Action::ToggleChart); break;
    case 'l': case 'L': UI::doAction(Action::LightMode); break;
    case 'o': case 'O': UI::doAction(Action::LightOrbit); break;
    case 'v': case 'V': UI::doAction(Action::CameraReset); break;
    case 'p': case 'P': UI::doAction(Action::Screenshot); break;
    case '+': case '=': UI::doAction(Action::SpeedUp); break;
    case '-': case '_': UI::doAction(Action::SpeedDown); break;
    default: break;
    }
}

void special(int key, int, int) {
    using UI::Action;
    if (UI::modalOpen()) { UI::closeModal(); return; }
    switch (key) {
    case GLUT_KEY_F1:        UI::doAction(Action::Help); break;
    case GLUT_KEY_F2:        UI::doAction(Action::PresetLecture); break;
    case GLUT_KEY_F3:        UI::doAction(Action::PresetLocalMin); break;
    case GLUT_KEY_LEFT:      Camera::orbit(-5.0f, 0.0f); break;
    case GLUT_KEY_RIGHT:     Camera::orbit(5.0f, 0.0f); break;
    case GLUT_KEY_UP:        Camera::orbit(0.0f, 3.0f); break;
    case GLUT_KEY_DOWN:      Camera::orbit(0.0f, -3.0f); break;
    case GLUT_KEY_PAGE_UP:   Camera::zoom(Config::CAM_ZOOM_STEP); break;
    case GLUT_KEY_PAGE_DOWN: Camera::zoom(1.0f / Config::CAM_ZOOM_STEP); break;
    case GLUT_KEY_HOME:      UI::doAction(Action::Reset); break;
    case GLUT_KEY_END:       UI::doAction(Action::End); break;
    default: break;
    }
}

// ---------------------------------------------------------------------
// Mouse
// ---------------------------------------------------------------------
void mouseWheel(int, int direction, int, int) {
    Camera::zoom(direction > 0 ? Config::CAM_ZOOM_STEP : 1.0f / Config::CAM_ZOOM_STEP);
}

void mouse(int button, int state, int x, int y) {
    // some systems report the wheel as buttons 3 and 4
    if ((button == 3 || button == 4) && state == GLUT_DOWN) { mouseWheel(0, button == 3 ? 1 : -1, x, y); return; }
    if (button != GLUT_LEFT_BUTTON) return;

    if (state == GLUT_DOWN) {
        mouseLeftDown = true;
        dragging = false;
        lastMouseX = pressX = x;
        lastMouseY = pressY = y;
        pressOnUI = UI::mouseDown(x, y);
        return;
    }

    // GLUT_UP
    mouseLeftDown = false;
    if (pressOnUI) { UI::mouseUp(x, y); return; }
    if (dragging) return;                       // it was a camera drag, not a click

    int col, row;
    if (!Picking::pickSquare(x, y, col, row)) return;
    if (Simulation::state() == AppState::Editing) Simulation::placeQueen(col, row);
    else UI::showToast("Press 'Edit Board' (E) to change the queens");
}

void motion(int x, int y) {
    if (!mouseLeftDown || pressOnUI) return;
    const int dx = x - lastMouseX, dy = y - lastMouseY;
    if (!dragging && (std::abs(x - pressX) + std::abs(y - pressY)) > 4) dragging = true;
    if (dragging) Camera::orbit(-dx * Config::CAM_ORBIT_SPEED, dy * Config::CAM_ORBIT_SPEED);
    lastMouseX = x;
    lastMouseY = y;
    Visualization::setHover(false, 0, 0);
}

void passiveMotion(int x, int y) {
    UI::mouseMove(x, y);
    int col, row;
    const bool overBoard = !UI::isOverUI(x, y) && Picking::pickSquare(x, y, col, row);
    Visualization::setHover(overBoard, overBoard ? col : 0, overBoard ? row : 0);
}

// ---------------------------------------------------------------------
// Right-click menu (GLUT pop-up menus)
// ---------------------------------------------------------------------
void menu(int value) {
    if (value >= MENU_LIGHT_BASE) { Lighting::setMode(value - MENU_LIGHT_BASE); return; }
    UI::doAction((UI::Action)value);
}

void createMenus() {
    using UI::Action;
    const int algo = glutCreateMenu(menu);
    glutAddMenuEntry("1  Basic Steepest-Ascent", (int)Action::ModeBasic);
    glutAddMenuEntry("2  + Sideways Moves", (int)Action::ModeSideways);
    glutAddMenuEntry("3  + Random Restart", (int)Action::ModeRestart);

    const int board = glutCreateMenu(menu);
    glutAddMenuEntry("Random board", (int)Action::RandomBoard);
    glutAddMenuEntry("Clear board", (int)Action::ClearBoard);
    glutAddMenuEntry("Lecture board (h=17)", (int)Action::PresetLecture);
    glutAddMenuEntry("Local minimum (h=1)", (int)Action::PresetLocalMin);

    const int light = glutCreateMenu(menu);
    glutAddMenuEntry("Point light", MENU_LIGHT_BASE + 0);
    glutAddMenuEntry("Directional (sun)", MENU_LIGHT_BASE + 1);
    glutAddMenuEntry("Spot light", MENU_LIGHT_BASE + 2);
    glutAddMenuEntry("All lights", MENU_LIGHT_BASE + 3);

    const int view = glutCreateMenu(menu);
    glutAddMenuEntry("Heat-map", (int)Action::ToggleHeatmap);
    glutAddMenuEntry("Attack lines", (int)Action::ToggleAttacks);
    glutAddMenuEntry("Shadows", (int)Action::ToggleShadows);
    glutAddMenuEntry("Chart", (int)Action::ToggleChart);
    glutAddMenuEntry("Reset camera", (int)Action::CameraReset);

    glutCreateMenu(menu);
    glutAddSubMenu("Algorithm", algo);
    glutAddSubMenu("Board", board);
    glutAddSubMenu("Lighting", light);
    glutAddSubMenu("View", view);
    glutAddMenuEntry("Analyze", (int)Action::Analyze);
    glutAddMenuEntry("Benchmark", (int)Action::Benchmark);
    glutAddMenuEntry("Help", (int)Action::Help);
    glutAddMenuEntry("Quit", (int)Action::Quit);
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}

// ---------------------------------------------------------------------
// main
// ---------------------------------------------------------------------
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);

    // double buffer + depth buffer + stencil buffer (shadows) [+ multisampling]
    unsigned int displayMode = GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_STENCIL;
    if (Config::ENABLE_MSAA) {
        glutSetOption(GLUT_MULTISAMPLE, 4);
        glutInitDisplayMode(displayMode | GLUT_MULTISAMPLE);
        if (glutGet(GLUT_DISPLAY_MODE_POSSIBLE)) displayMode |= GLUT_MULTISAMPLE;
    }
    glutInitDisplayMode(displayMode);
    glutInitWindowSize(winWidth, winHeight);
    glutCreateWindow(Config::WINDOW_TITLE);

    GLenum err = glewInit();
    if (GLEW_OK != err) {
        std::fprintf(stderr, "Error: %s\n", glewGetErrorString(err));
        return -1;
    }
    std::printf("Status: Using GLEW %s\n", glewGetString(GLEW_VERSION));
    std::printf("OpenGL %s - %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));

    Textures::init();       // DevIL
    initGL();
    Lighting::init();
    Scene::init();          // VBOs, textures, queen model
    Simulation::init();
    UI::init();
    UI::layout(winWidth, winHeight);
    createMenus();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutIdleFunc(idle);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutPassiveMotionFunc(passiveMotion);
    glutMouseWheelFunc(mouseWheel);

    glutMainLoop();
    return 0;
}
