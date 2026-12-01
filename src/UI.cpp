// =====================================================================
//  File   : UI.cpp
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: Buttons, panels, chart, banners and modal windows.
//           All coordinates here are pixels with (0,0) at the BOTTOM-left
//           (same as gluOrtho2D(0, width, 0, height)).
// =====================================================================
#include "UI.h"
#include "Camera.h"
#include "Config.h"
#include "Lighting.h"
#include "Simulation.h"
#include "ViewOptions.h"

#include <GL/glew.h>
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

namespace {

using UI::Action;

// ---------------------------------------------------------------------
// Data
// ---------------------------------------------------------------------
struct Button {
    Action action;
    int x = 0, y = 0, w = 0, h = 0;
    bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

struct Header { std::string text; int x = 0, y = 0; };

struct Row {                       // one line of the panel: a header OR 1-2 buttons
    std::string header;
    std::vector<Action> actions;
};

std::vector<Button> buttons;
std::vector<Header> headers;
int panelX = 0, panelY = 0, panelW = 0, panelH = 0;
int winW = Config::WINDOW_WIDTH, winH = Config::WINDOW_HEIGHT;

int  infoPanelRight = 0, infoPanelBottom = 0;   // set by drawInfoPanel (for the banners)

int  hoverButton = -1;
int  pressedButton = -1;

enum class Modal { None, Help, Benchmark };
Modal modal = Modal::Help;          // the help screen is shown at start-up as a welcome

std::string toastText;
float toastTimer = 0.0f;
bool  screenshotRequested = false;

void* const FONT_SMALL  = GLUT_BITMAP_HELVETICA_12;
void* const FONT_NORMAL = GLUT_BITMAP_HELVETICA_18;

// ---------------------------------------------------------------------
// Drawing helpers
// ---------------------------------------------------------------------
int textWidth(const std::string& s, void* font) {
    return glutBitmapLength(font, (const unsigned char*)s.c_str());
}

void text(float x, float y, const std::string& s, void* font = GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2f(x, y);
    for (char c : s) glutBitmapCharacter(font, c);
}

void textColored(float x, float y, const std::string& s, float r, float g, float b,
                 void* font = GLUT_BITMAP_HELVETICA_12) {
    glColor3f(r, g, b);
    text(x, y, s, font);
}

void textCentered(float cx, float y, const std::string& s, void* font) {
    text(cx - textWidth(s, font) * 0.5f, y, s, font);
}

void rect(float x, float y, float w, float h, float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

void frameRect(float x, float y, float w, float h, float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x + 0.5f, y + 0.5f); glVertex2f(x + w - 0.5f, y + 0.5f);
    glVertex2f(x + w - 0.5f, y + h - 0.5f); glVertex2f(x + 0.5f, y + h - 0.5f);
    glEnd();
}

void panel(float x, float y, float w, float h) {
    rect(x, y, w, h, 0.05f, 0.06f, 0.10f, 0.82f);
    frameRect(x, y, w, h, 0.45f, 0.55f, 0.75f, 0.55f);
}

// printf-style formatting into a std::string
std::string fmt(const char* f, ...) {
    char buf[256];
    va_list args;
    va_start(args, f);
    std::vsnprintf(buf, sizeof(buf), f, args);
    va_end(args);
    return buf;
}

// ---------------------------------------------------------------------
// Button state
// ---------------------------------------------------------------------
std::string label(Action a) {
    switch (a) {
    case Action::ModeBasic:      return "1  Basic Steepest-Ascent";
    case Action::ModeSideways:   return "2  + Sideways Moves";
    case Action::ModeRestart:    return "3  + Random Restart";
    case Action::RandomBoard:    return "Random (X)";
    case Action::ClearBoard:     return "Clear (C)";
    case Action::PresetLecture:  return "Lecture h=17";
    case Action::PresetLocalMin: return "Local min h=1";
    case Action::Analyze:        return Simulation::state() == AppState::Playback
                                        ? "Run Again (Enter)" : "ANALYZE (Enter)";
    case Action::Next:           return "Next (N)";
    case Action::PlayPause:      return Simulation::isPlaying() ? "Pause (Space)" : "Play (Space)";
    case Action::Reset:          return "Reset (R)";
    case Action::End:            return "End (F)";
    case Action::Edit:           return "Edit Board (E)";
    case Action::SpeedDown:      return "Slower (-)";
    case Action::SpeedUp:        return "Faster (+)";
    case Action::Benchmark:      return fmt("Benchmark x%d (B)", Config::BENCHMARK_RUNS);
    case Action::ToggleHeatmap:  return "Heat-map (H)";
    case Action::ToggleAttacks:  return "Attacks (A)";
    case Action::ToggleShadows:  return "Shadows (S)";
    case Action::ToggleChart:    return "Chart (G)";
    case Action::LightMode:      return std::string("Light: ") + Lighting::modeName() + " (L)";
    case Action::LightOrbit:     return Lighting::orbiting() ? "Orbit light: on" : "Orbit light: off";
    case Action::CameraReset:    return "Camera (V)";
    case Action::Help:           return "Help (F1)";
    case Action::Screenshot:     return "Screenshot (P)";
    case Action::Quit:           return "Quit";
    }
    return "";
}

bool isActive(Action a) {
    switch (a) {
    case Action::ModeBasic:     return Simulation::mode() == SearchMode::Basic;
    case Action::ModeSideways:  return Simulation::mode() == SearchMode::Sideways;
    case Action::ModeRestart:   return Simulation::mode() == SearchMode::RandomRestart;
    case Action::ToggleHeatmap: return gView.heatmap;
    case Action::ToggleAttacks: return gView.attacks;
    case Action::ToggleShadows: return gView.shadows;
    case Action::ToggleChart:   return gView.chart;
    case Action::PlayPause:     return Simulation::isPlaying();
    default:                    return false;
    }
}

bool isEnabled(Action a) {
    const bool playback = Simulation::state() == AppState::Playback;
    const bool complete = HillClimbing::isComplete(Simulation::startBoard());
    switch (a) {
    case Action::Analyze:
    case Action::Next:
    case Action::PlayPause:     return complete;
    case Action::Reset:
    case Action::End:
    case Action::Edit:          return playback;
    case Action::SpeedDown:     return Simulation::speed() > Config::SPEED_LEVELS[0];
    case Action::SpeedUp:       return Simulation::speed() < Config::SPEED_LEVELS[Config::SPEED_LEVEL_COUNT - 1];
    case Action::LightOrbit:    return Lighting::mode() == 0 || Lighting::mode() == 3;
    default:                    return true;
    }
}

bool isPrimary(Action a) { return a == Action::Analyze; }

// ---------------------------------------------------------------------
// Panels
// ---------------------------------------------------------------------
void drawButtons() {
    panel((float)panelX, (float)panelY, (float)panelW, (float)panelH);

    for (const Header& hd : headers)
        textColored((float)hd.x, (float)hd.y, hd.text, 0.55f, 0.75f, 1.0f);

    for (int i = 0; i < (int)buttons.size(); ++i) {
        const Button& b = buttons[i];
        const bool enabled = isEnabled(b.action);
        const bool active = isActive(b.action);
        const bool hover = (i == hoverButton) && enabled;

        float r = 0.16f, g = 0.19f, bl = 0.27f;                   // normal
        if (isPrimary(b.action)) { r = 0.10f; g = 0.42f; bl = 0.25f; }
        if (active)  { r = 0.20f; g = 0.42f; bl = 0.75f; }         // selected / on
        if (hover)   { r += 0.10f; g += 0.10f; bl += 0.10f; }
        if (i == pressedButton && hover) { r -= 0.08f; g -= 0.08f; bl -= 0.08f; }
        if (!enabled) { r = 0.12f; g = 0.12f; bl = 0.14f; }

        rect((float)b.x, (float)b.y, (float)b.w, (float)b.h, r, g, bl, 0.95f);
        frameRect((float)b.x, (float)b.y, (float)b.w, (float)b.h, 1.0f, 1.0f, 1.0f, hover ? 0.55f : 0.18f);

        const std::string s = label(b.action);
        if (enabled) glColor3f(0.95f, 0.96f, 1.0f); else glColor3f(0.45f, 0.45f, 0.5f);
        textCentered(b.x + b.w * 0.5f, b.y + b.h * 0.5f - 4.0f, s, FONT_SMALL);
    }
}

const char* stateText() {
    if (Simulation::state() == AppState::Editing) return "EDITING - click a square to place a queen";
    if (Simulation::isFinished()) {
        const SearchResult& r = Simulation::result();
        if (r.solved) return "SOLVED (h = 0)";
        return r.restarts >= Config::MAX_RESTARTS ? "GAVE UP" : "STUCK";
    }
    return Simulation::isPlaying() ? "PLAYING" : "PAUSED";
}

void drawInfoPanel() {
    const bool playback = Simulation::state() == AppState::Playback;
    const int x = Config::UI_MARGIN, w = 430;
    const int h = playback ? 226 : 150;
    const int y = winH - Config::UI_MARGIN - h;
    panel((float)x, (float)y, (float)w, (float)h);
    infoPanelRight = x + w;
    infoPanelBottom = y;

    float ty = (float)(y + h - 24);
    const float lx = (float)(x + 12);
    textColored(lx, ty, "EIGHT QUEENS  -  HILL CLIMBING SEARCH", 1.0f, 0.85f, 0.35f, FONT_NORMAL);
    ty -= 22;
    textColored(lx, ty, std::string("Algorithm: ") + searchModeName(Simulation::mode()), 0.85f, 0.9f, 1.0f);
    ty -= 18;
    textColored(lx, ty, std::string("State: ") + stateText(), 0.85f, 0.9f, 1.0f);
    ty -= 18;

    const Board& b = Simulation::board();
    int placed = 0;
    for (int c = 0; c < Config::N; ++c) if (b[c] >= 0) ++placed;
    const int h0 = Simulation::currentH();

    textColored(lx, ty, fmt("Queens placed: %d / %d", placed, Config::N), 0.85f, 0.9f, 1.0f);
    if (h0 == 0 && placed == Config::N) glColor3f(0.35f, 1.0f, 0.5f);   // goal: green
    else                                glColor3f(1.0f, 1.0f, 1.0f);
    text(lx + 190, ty, fmt("h = %d  attacking pairs", h0), FONT_NORMAL);
    ty -= 18;
    textColored(lx, ty, "State vector (row of the queen in C1..C8): " + HillClimbing::boardToString(b),
                0.75f, 0.8f, 0.9f);
    ty -= 18;

    if (!playback) {
        textColored(lx, ty, "Goal: h = 0. Place all 8 queens, then press ANALYZE.", 0.65f, 0.7f, 0.8f);
        return;
    }

    const SearchResult& r = Simulation::result();
    const SearchStep& s = Simulation::currentStep();
    ty -= 4;
    textColored(lx, ty, fmt("Step: %d / %d          Speed: %gx", Simulation::stepIndex(),
                            Simulation::stepCount() - 1, Simulation::speed()), 1.0f, 1.0f, 1.0f);
    ty -= 18;
    textColored(lx, ty, fmt("Queen moves: %d  (sideways: %d)      Remaining moves: %d",
                            Simulation::movesSoFar(), Simulation::sidewaysSoFar(),
                            Simulation::remainingMoves()), 1.0f, 1.0f, 1.0f);
    ty -= 18;
    textColored(lx, ty, fmt("Random restarts: %d      Remaining restarts: %d",
                            Simulation::restartsSoFar(), Simulation::remainingRestarts()),
                1.0f, 0.75f, 0.4f);
    ty -= 18;

    std::string last;
    switch (s.type) {
    case StepType::Start:    last = "Initial board"; break;
    case StepType::Move:     last = fmt("Downhill: queen C%d row %d -> %d", s.col + 1, s.fromRow + 1, s.toRow + 1); break;
    case StepType::Sideways: last = fmt("Sideways: queen C%d row %d -> %d  (%d/%d)", s.col + 1, s.fromRow + 1,
                                        s.toRow + 1, s.sidewaysUsed, Config::SIDEWAYS_LIMIT); break;
    case StepType::Restart:  last = fmt("Random restart #%d (left local minimum h=%d)", s.attempt, s.stuckH); break;
    case StepType::Solved:   last = "Goal reached"; break;
    case StepType::Stuck:    last = "No better neighbor"; break;
    case StepType::GaveUp:   last = "Restart limit reached"; break;
    }
    textColored(lx, ty, "Last step: " + last, 0.8f, 0.95f, 0.8f);
    ty -= 18;
    textColored(lx, ty, fmt("Search total: %d moves, %d sideways, %d restarts -> %s",
                            r.moves, r.sidewaysMoves, r.restarts, r.solved ? "solution" : "no solution"),
                0.6f, 0.65f, 0.75f);
}

// ---------------------------------------------------------------------
// h over the steps (search landscape, lecture slide 5)
// ---------------------------------------------------------------------
void drawChart() {
    if (!gView.chart) return;
    const int x = Config::UI_MARGIN;
    const int y = Config::UI_MARGIN;
    const int w = winW - Config::UI_PANEL_WIDTH - 3 * Config::UI_MARGIN;
    const int h = Config::CHART_HEIGHT;
    if (w < 200) return;
    panel((float)x, (float)y, (float)w, (float)h);

    const float px = x + 46.0f, py = y + 26.0f;              // plot area
    const float pw = w - 60.0f, ph = h - 48.0f;
    textColored((float)x + 10, (float)(y + h - 16), "h(n) per step", 0.55f, 0.75f, 1.0f);

    if (Simulation::state() != AppState::Playback) {
        textColored(px + 20, py + ph * 0.5f, "Run the analysis to see how h changes at every step.",
                    0.6f, 0.65f, 0.75f);
        return;
    }

    const std::vector<SearchStep>& steps = Simulation::result().steps;
    int maxH = 1;
    for (const SearchStep& s : steps) maxH = std::max(maxH, s.h);
    const int n = (int)steps.size();
    const float dx = n > 1 ? pw / (n - 1) : pw;
    auto X = [&](int i) { return px + i * dx; };
    auto Y = [&](int hv) { return py + ph * hv / (float)maxH; };

    // axes and grid
    glColor4f(1, 1, 1, 0.25f);
    glBegin(GL_LINES);
    glVertex2f(px, py); glVertex2f(px + pw, py);
    glVertex2f(px, py); glVertex2f(px, py + ph);
    glEnd();
    glColor3f(0.7f, 0.75f, 0.85f);
    text(px - 22, Y(maxH) - 4, std::to_string(maxH));
    text(px - 22, py - 4, "0");
    text(px + pw - 40, py - 16, fmt("step %d", n - 1));
    textColored(px + 4, py + 4, "goal h=0", 0.4f, 1.0f, 0.5f);

    // restart markers (vertical orange lines)
    glColor4f(1.0f, 0.6f, 0.2f, 0.6f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    for (int i = 0; i < n; ++i)
        if (steps[i].type == StepType::Restart) { glVertex2f(X(i), py); glVertex2f(X(i), py + ph); }
    glEnd();
    glLineWidth(1.0f);

    // the curve: cyan for downhill, yellow for sideways (plateau)
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    for (int i = 1; i < n; ++i) {
        const StepType t = steps[i].type;
        if (t == StepType::Restart) glColor3f(1.0f, 0.6f, 0.2f);
        else if (t == StepType::Sideways) glColor3f(1.0f, 0.9f, 0.2f);
        else glColor3f(0.3f, 0.85f, 1.0f);
        glVertex2f(X(i - 1), Y(steps[i - 1].h));
        glVertex2f(X(i), Y(steps[i].h));
    }
    glEnd();
    glLineWidth(1.0f);

    // current step marker
    const int cur = Simulation::stepIndex();
    glColor4f(1, 1, 1, 0.8f);
    glBegin(GL_LINES);
    glVertex2f(X(cur), py); glVertex2f(X(cur), py + ph);
    glEnd();
    glPointSize(8.0f);
    glBegin(GL_POINTS);
    glVertex2f(X(cur), Y(steps[cur].h));
    glEnd();
    glPointSize(1.0f);

    // legend
    const float lx = x + w - 330.0f, ly = (float)(y + h - 16);
    textColored(lx, ly, "downhill", 0.3f, 0.85f, 1.0f);
    textColored(lx + 70, ly, "sideways (plateau)", 1.0f, 0.9f, 0.2f);
    textColored(lx + 200, ly, "random restart", 1.0f, 0.6f, 0.2f);
}

// ---------------------------------------------------------------------
// Banners (center top of the 3D area)
// ---------------------------------------------------------------------
void banner(const std::string& title, const std::string& sub, float r, float g, float b, float alpha) {
    const float w = (float)std::max(textWidth(title, FONT_NORMAL), textWidth(sub, FONT_SMALL)) + 40.0f;
    const float h = sub.empty() ? 40.0f : 58.0f;
    // between the information panel and the button panel if it fits, otherwise below the info panel
    const float left = (float)(infoPanelRight + Config::UI_MARGIN);
    const float right = (float)(panelX - Config::UI_MARGIN);
    float cx, y;
    if (right - left >= w) { cx = (left + right) * 0.5f; y = winH - Config::UI_MARGIN - 50.0f - h; }
    else { cx = (Config::UI_MARGIN + right) * 0.5f; y = infoPanelBottom - Config::UI_MARGIN - h; }
    rect(cx - w * 0.5f, y, w, h, r * 0.25f, g * 0.25f, b * 0.25f, 0.85f * alpha);
    frameRect(cx - w * 0.5f, y, w, h, r, g, b, alpha);
    glColor4f(r, g, b, alpha);
    textCentered(cx, y + h - 26.0f, title, FONT_NORMAL);
    if (!sub.empty()) {
        glColor4f(0.9f, 0.9f, 0.9f, alpha);
        textCentered(cx, y + 12.0f, sub, FONT_SMALL);
    }
}

void drawBanners() {
    if (toastTimer > 0.0f) {
        banner(toastText, "", 0.6f, 0.85f, 1.0f, std::min(1.0f, toastTimer));
        return;
    }
    if (Simulation::state() != AppState::Playback) return;

    const SearchResult& r = Simulation::result();
    const SearchStep& s = Simulation::currentStep();
    float flash;
    if (Simulation::restartFlash(flash)) {
        banner(fmt("RANDOM RESTART #%d", s.attempt),
               fmt("Stuck at a local minimum (h = %d)  ->  start again from a random board", s.stuckH),
               1.0f, 0.6f, 0.2f, std::max(0.35f, flash));
        return;
    }
    if (Simulation::isFinished()) {
        if (r.solved) {
            banner("SOLVED!  h = 0  (global minimum)",
                   fmt("%d queen moves  |  %d sideways  |  %d restarts  |  last climb: %d moves",
                       r.moves, r.sidewaysMoves, r.restarts, r.movesLastClimb),
                   0.35f, 1.0f, 0.5f, 1.0f);
        } else if (s.type == StepType::Stuck && s.sidewaysUsed >= Config::SIDEWAYS_LIMIT) {
            banner(fmt("STUCK: sideways limit (%d) reached at h = %d", Config::SIDEWAYS_LIMIT, r.finalH),
                   "The plateau was too long. Try '3  + Random Restart' with the same board.",
                   1.0f, 0.4f, 0.35f, 1.0f);
        } else {
            banner(fmt("STUCK in a LOCAL MINIMUM  (h = %d)", r.finalH),
                   Simulation::mode() == SearchMode::Basic
                       ? "No neighbor has a lower h. Try '2  + Sideways' or '3  + Random Restart' (same board)."
                       : "No neighbor is better or equal. Try '3  + Random Restart' (same board).",
                   1.0f, 0.4f, 0.35f, 1.0f);
        }
        return;
    }
    if (s.type == StepType::Sideways && Simulation::isAnimating())
        banner(fmt("Sideways move on a plateau  (%d / %d)", s.sidewaysUsed, Config::SIDEWAYS_LIMIT),
               "No neighbor is strictly better, so a neighbor with the SAME h is taken.",
               1.0f, 0.9f, 0.3f, 0.9f);
}

// ---------------------------------------------------------------------
// Modal windows
// ---------------------------------------------------------------------
void drawModalBox(float w, float h, float& x, float& y) {
    rect(0, 0, (float)winW, (float)winH, 0, 0, 0, 0.45f);    // dim the scene
    x = (winW - w) * 0.5f; y = (winH - h) * 0.5f;
    rect(x, y, w, h, 0.06f, 0.07f, 0.12f, 0.96f);
    frameRect(x, y, w, h, 0.5f, 0.65f, 0.95f, 0.9f);
}

void drawHelp() {
    float x, y;
    const float w = 720, h = 520;
    drawModalBox(w, h, x, y);
    float ty = y + h - 34;
    const float lx = x + 26, rx = x + 380;
    textColored(lx, ty, "Eight Queens: Interactive 3D Hill Climbing Visualizer", 1.0f, 0.85f, 0.35f, FONT_NORMAL);
    ty -= 22;
    textColored(lx, ty, "A real local search (AI, Chapter 4) rendered with OpenGL / FreeGLUT.", 0.8f, 0.85f, 0.95f);
    ty -= 30;

    const char* left[] = {
        "HOW TO USE",
        "1. Click squares to place one queen per column",
        "   (click a queen again to remove it), or press X",
        "   for a random board / use a lecture preset.",
        "2. Choose the algorithm: 1, 2 or 3.",
        "3. Press ANALYZE: the full search is recorded.",
        "4. Step with Next, or Play / Pause, Reset, End.",
        "5. Stuck? Pick another algorithm: it re-runs",
        "   from the SAME start board.",
        "",
        "COLORS",
        "Ivory queen = safe,  red = attacked,",
        "gold = moving,  green = solved.",
        "Squares: h of the board if that queen moved there.",
        "Gold outline = best successors,",
        "white outline = the move chosen next.",
    };
    const char* right[] = {
        "MOUSE",
        "Left click: place / move / remove a queen",
        "Left drag: orbit the camera",
        "Wheel: zoom      Right click: menu",
        "",
        "KEYS",
        "Enter analyze     Space play/pause",
        "N next   R reset   F end   E edit",
        "1 2 3 algorithm   X random   C clear",
        "F2 / F3 lecture presets   B benchmark",
        "H heat-map  A attacks  S shadows  G chart",
        "L light mode  O orbit light  V camera",
        "Arrows orbit   PgUp/PgDn zoom   +/- speed",
        "P screenshot   F1 help   Esc close / quit",
    };
    float ly = ty;
    for (const char* s : left) {
        const bool title = std::string(s) == "HOW TO USE" || std::string(s) == "COLORS";
        if (title) textColored(lx, ly, s, 0.55f, 0.75f, 1.0f); else textColored(lx, ly, s, 0.9f, 0.9f, 0.92f);
        ly -= 18;
    }
    ly = ty;
    for (const char* s : right) {
        const bool title = std::string(s) == "MOUSE" || std::string(s) == "KEYS";
        if (title) textColored(rx, ly, s, 0.55f, 0.75f, 1.0f); else textColored(rx, ly, s, 0.9f, 0.9f, 0.92f);
        ly -= 18;
    }

    const float cy = y + 64;
    glColor4f(0.5f, 0.65f, 0.95f, 0.4f);
    glBegin(GL_LINES); glVertex2f(x + 20, cy + 26); glVertex2f(x + w - 20, cy + 26); glEnd();
    textColored(lx, cy + 6, "Abood Aqel (202313199)  -  Scene & Graphics", 0.95f, 0.95f, 0.8f);
    textColored(rx, cy + 6, "Khattab Zeedan (202310229)  -  Algorithm & Interaction", 0.95f, 0.95f, 0.8f);
    textColored(lx, cy - 14, "Computer Graphics Project 2026  -  Dr. Hasan Alhajhamad", 0.65f, 0.7f, 0.8f);
    textColored(x + w - 220, y + 16, "Click or press any key to continue", 0.55f, 0.75f, 1.0f);
}

void drawBenchmark() {
    float x, y;
    const float w = 790, h = 330;
    drawModalBox(w, h, x, y);
    float ty = y + h - 34;
    const float lx = x + 24;
    textColored(lx, ty, fmt("Benchmark: %d random boards per algorithm", Config::BENCHMARK_RUNS),
                1.0f, 0.85f, 0.35f, FONT_NORMAL);
    ty -= 20;
    textColored(lx, ty, "Reproduces the lecture results (slides 13, 14 and 17). Steps = queen moves.",
                0.8f, 0.85f, 0.95f);
    ty -= 34;

    if (Simulation::benchmarkPending()) {
        textColored(lx, ty, "Running... please wait", 1.0f, 1.0f, 1.0f, FONT_NORMAL);
        return;
    }
    const BenchmarkResult& br = Simulation::benchmarkResult();
    const float cols[] = { lx, lx + 200, lx + 285, lx + 380, lx + 475, lx + 590 };
    const char* heads[] = { "Algorithm", "Solved", "Avg steps", "Avg steps", "Expected", "Lecture" };
    const char* heads2[] = { "", "p", "success s", "failure f", "s+(1/p-1)f", "p / s / f / exp" };
    for (int i = 0; i < 6; ++i) {
        textColored(cols[i], ty, heads[i], 0.55f, 0.75f, 1.0f);
        textColored(cols[i], ty - 15, heads2[i], 0.55f, 0.75f, 1.0f);
    }
    ty -= 40;
    const char* lecture[] = { "14% / 4 / 3 / 22", "94% / 21 / 64 / 25", "~100%, 1/p restarts" };
    for (int m = 0; m < 3; ++m) {
        const BenchmarkRow& row = br.rows[m];
        textColored(cols[0], ty, searchModeName(row.mode), 1, 1, 1);
        textColored(cols[1], ty, fmt("%.1f%%", row.successRate * 100.0f), 1, 1, 1);
        if (m < 2) {
            textColored(cols[2], ty, fmt("%.1f", row.avgStepsSuccess), 1, 1, 1);
            textColored(cols[3], ty, fmt("%.1f", row.avgStepsFailure), 1, 1, 1);
            textColored(cols[4], ty, fmt("%.1f", row.expectedSteps), 0.4f, 1.0f, 0.5f);
        } else {
            textColored(cols[2], ty, fmt("%.1f moves", row.avgTotalMoves), 1, 1, 1);
            textColored(cols[3], ty, fmt("%.2f restarts", row.avgRestarts), 1, 1, 1);
            textColored(cols[4], ty, "(measured)", 0.4f, 1.0f, 0.5f);
        }
        textColored(cols[5], ty, lecture[m], 0.75f, 0.75f, 0.8f);
        ty -= 26;
    }
    ty -= 10;
    textColored(lx, ty, "Expected number of steps for random restart = 1*s + (1/p - 1)*f   (slide 17)", 0.8f, 0.85f, 0.95f);
    ty -= 18;
    textColored(lx, ty, "Random restart uses sideways moves too, so p ~ 94% and on average ~1/p climbs are needed.",
                0.8f, 0.85f, 0.95f);
    textColored(lx, y + 16, fmt("Computed in %.0f ms.", br.elapsedMs), 0.6f, 0.65f, 0.75f);
    textColored(x + w - 230, y + 16, "Click or press Esc to close", 0.55f, 0.75f, 1.0f);
}

int buttonAt(int x, int yUp) {
    for (int i = 0; i < (int)buttons.size(); ++i)
        if (buttons[i].contains(x, yUp)) return i;
    return -1;
}

} // namespace

// =====================================================================
namespace UI {

void init() {}

void layout(int width, int height) {
    winW = width; winH = height;
    buttons.clear();
    headers.clear();

    const std::vector<Row> rows = {
        { "ALGORITHM", {} },
        { "", { Action::ModeBasic } },
        { "", { Action::ModeSideways } },
        { "", { Action::ModeRestart } },
        { "BOARD", {} },
        { "", { Action::RandomBoard, Action::ClearBoard } },
        { "", { Action::PresetLecture, Action::PresetLocalMin } },
        { "SEARCH", {} },
        { "", { Action::Analyze } },
        { "", { Action::Next, Action::PlayPause } },
        { "", { Action::Reset, Action::End } },
        { "", { Action::SpeedDown, Action::SpeedUp } },
        { "", { Action::Edit } },
        { "EXPERIMENT", {} },
        { "", { Action::Benchmark } },
        { "VIEW", {} },
        { "", { Action::ToggleHeatmap, Action::ToggleAttacks } },
        { "", { Action::ToggleShadows, Action::ToggleChart } },
        { "", { Action::LightMode } },
        { "", { Action::LightOrbit, Action::CameraReset } },
        { "", { Action::Help, Action::Screenshot } },
    };

    // measure, then shrink the buttons if the window is short
    const int headerH = 20;
    int buttonRows = 0, headerRows = 0;
    for (const Row& r : rows) (r.header.empty() ? buttonRows : headerRows)++;
    const int pad = 10;
    int bh = Config::UI_BUTTON_HEIGHT, gap = Config::UI_BUTTON_GAP;
    const int available = height - 2 * Config::UI_MARGIN - 2 * pad;
    const int needed = buttonRows * (bh + gap) + headerRows * headerH;
    if (needed > available) {
        const float s = std::max(0.55f, (float)(available - headerRows * headerH) / (buttonRows * (bh + gap)));
        bh = (int)(bh * s); gap = std::max(2, (int)(gap * s));
    }

    panelW = Config::UI_PANEL_WIDTH;
    panelX = width - panelW - Config::UI_MARGIN;
    panelH = std::min(height - 2 * Config::UI_MARGIN, buttonRows * (bh + gap) + headerRows * headerH + 2 * pad);
    panelY = height - Config::UI_MARGIN - panelH;

    int y = panelY + panelH - pad;
    const int innerX = panelX + pad, innerW = panelW - 2 * pad;
    for (const Row& r : rows) {
        if (!r.header.empty()) {
            y -= headerH;
            headers.push_back({ r.header, innerX, y + 6 });
            continue;
        }
        y -= bh + gap;
        const int n = (int)r.actions.size();
        const int w = (innerW - (n - 1) * gap) / n;
        for (int i = 0; i < n; ++i) {
            Button b;
            b.action = r.actions[i];
            b.x = innerX + i * (w + gap);
            b.y = y;
            b.w = w;
            b.h = bh;
            buttons.push_back(b);
        }
    }
}

void update(float dt) {
    if (toastTimer > 0.0f) toastTimer -= dt;
    // close the "running" state of the benchmark automatically when done
}

void draw(int width, int height) {
    if (width != winW || height != winH) layout(width, height);

    // ---- switch to a 2D orthographic projection (like drawLightInfo in the lab) ----
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, width, 0.0, height);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    drawInfoPanel();
    drawChart();
    drawButtons();
    drawBanners();
    if (modal == Modal::Help) drawHelp();
    else if (modal == Modal::Benchmark) drawBenchmark();

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

bool isOverUI(int x, int y) {
    const int yUp = winH - y;
    if (modal != Modal::None) return true;
    if (x >= panelX && x < panelX + panelW && yUp >= panelY && yUp < panelY + panelH) return true;
    return false;
}

bool mouseDown(int x, int y) {
    if (modal != Modal::None) {
        if (!(modal == Modal::Benchmark && Simulation::benchmarkPending())) closeModal();
        return true;
    }
    const int yUp = winH - y;
    pressedButton = buttonAt(x, yUp);
    return pressedButton >= 0 || isOverUI(x, y);
}

bool mouseUp(int x, int y) {
    const int yUp = winH - y;
    const int b = buttonAt(x, yUp);
    const bool used = pressedButton >= 0;
    if (b >= 0 && b == pressedButton && isEnabled(buttons[b].action)) doAction(buttons[b].action);
    pressedButton = -1;
    return used;
}

void mouseMove(int x, int y) {
    hoverButton = (modal == Modal::None) ? buttonAt(x, winH - y) : -1;
}

void showToast(const std::string& t, float seconds) {
    toastText = t;
    toastTimer = seconds;
}

bool modalOpen() { return modal != Modal::None; }

void closeModal() {
    if (modal == Modal::Benchmark) Simulation::closeBenchmark();
    modal = Modal::None;
}

bool takeScreenshotRequest() {
    const bool r = screenshotRequested;
    screenshotRequested = false;
    return r;
}

void doAction(Action a) {
    switch (a) {
    case Action::ModeBasic:      Simulation::setMode(SearchMode::Basic); break;
    case Action::ModeSideways:   Simulation::setMode(SearchMode::Sideways); break;
    case Action::ModeRestart:    Simulation::setMode(SearchMode::RandomRestart); break;
    case Action::RandomBoard:    Simulation::randomizeBoard(); break;
    case Action::ClearBoard:     Simulation::clearBoard(); break;
    case Action::PresetLecture:  Simulation::loadPreset(0); showToast(Simulation::presetName(0), 1.5f); break;
    case Action::PresetLocalMin: Simulation::loadPreset(1); showToast(Simulation::presetName(1), 1.5f); break;
    case Action::Analyze:
        if (!Simulation::analyze()) showToast("Place all 8 queens first (one per column)");
        break;
    case Action::Next:
        if (Simulation::state() == AppState::Editing && !Simulation::analyze()) {
            showToast("Place all 8 queens first (one per column)"); break;
        }
        Simulation::next();
        break;
    case Action::PlayPause:
        if (Simulation::state() == AppState::Editing && !Simulation::analyze()) {
            showToast("Place all 8 queens first (one per column)"); break;
        }
        Simulation::togglePlay();
        break;
    case Action::Reset:          Simulation::reset(); break;
    case Action::End:            Simulation::finish(); break;
    case Action::Edit:           Simulation::edit(); break;
    case Action::SpeedDown:      Simulation::speedDown(); showToast(fmt("Speed %gx", Simulation::speed()), 1.0f); break;
    case Action::SpeedUp:        Simulation::speedUp();   showToast(fmt("Speed %gx", Simulation::speed()), 1.0f); break;
    case Action::Benchmark:      Simulation::requestBenchmark(); modal = Modal::Benchmark; break;
    case Action::ToggleHeatmap:  gView.heatmap = !gView.heatmap; break;
    case Action::ToggleAttacks:  gView.attacks = !gView.attacks; break;
    case Action::ToggleShadows:  gView.shadows = !gView.shadows; break;
    case Action::ToggleChart:    gView.chart = !gView.chart; break;
    case Action::LightMode:      Lighting::nextMode(); showToast(Lighting::modeName(), 1.2f); break;
    case Action::LightOrbit:     Lighting::toggleOrbit(); break;
    case Action::CameraReset:    Camera::reset(); break;
    case Action::Help:           modal = (modal == Modal::Help) ? Modal::None : Modal::Help; break;
    case Action::Screenshot:     screenshotRequested = true; break;
    case Action::Quit:           glutLeaveMainLoop(); break;
    }
}

} // namespace UI
