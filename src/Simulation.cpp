// =====================================================================
//  File   : Simulation.cpp
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: State machine, playback timeline and queen animation.
// =====================================================================
#include "Simulation.h"

#include <algorithm>
#include <cmath>

// ---------------------------------------------------------------------
// QueenVisual: interpolation helpers
// ---------------------------------------------------------------------
float QueenVisual::eased() const {
    const float x = std::min(std::max(t, 0.0f), 1.0f);
    return x * x * (3.0f - 2.0f * x);              // smoothstep: slow-in, slow-out
}

float QueenVisual::row() const {
    return fromRow + (toRow - fromRow) * eased();  // linear interpolation (lerp)
}

float QueenVisual::lift() const {
    const float x = std::min(std::max(t, 0.0f), 1.0f);
    const float arc = hop * std::sin(Config::PI * x);     // parabola-like jump
    const float drop = dropFrom * (1.0f - eased());       // falling in
    return arc + drop;
}

float QueenVisual::tilt() const {
    if (!animating() || hop <= 0.0f) return 0.0f;
    const float dir = (toRow > fromRow) ? 1.0f : -1.0f;
    return dir * 14.0f * std::sin(Config::PI * t);        // lean into the motion
}

// ---------------------------------------------------------------------
// Module state
// ---------------------------------------------------------------------
namespace {
    AppState     appState = AppState::Editing;
    SearchMode   searchMode = SearchMode::Basic;
    Board        editBoard;        // the user's start board
    Board        shownBoard;       // logical board currently displayed
    QueenVisual  visuals[Config::N];
    SearchResult searchResult;
    std::vector<int> prefixMoves, prefixSideways, prefixRestarts;
    int   index = 0;
    bool  playing = false;
    float pauseTimer = 0.0f;
    int   speedLevel = Config::DEFAULT_SPEED_LEVEL;
    float globalTime = 0.0f;
    float restartFlashTimer = 0.0f;

    int   benchmarkCountdown = -1;   // >0 = frames to wait, 0 = run now
    BenchmarkResult benchmarkData;

    struct Preset { const char* name; Board board; };
    const Preset PRESETS[] = {
        { "Lecture board (h=17)",     { 4, 5, 6, 3, 4, 5, 6, 5 } },  // slide 10
        { "Local minimum (h=1)",      { 6, 2, 5, 1, 4, 0, 3, 3 } },  // slide 11
    };

    // ---- helpers --------------------------------------------------------
    void snapVisualsTo(const Board& b) {
        for (int c = 0; c < Config::N; ++c) {
            QueenVisual& v = visuals[c];
            v.visible = b[c] >= 0;
            v.fromRow = v.toRow = (float)std::max(b[c], 0);
            v.t = 1.0f;
            v.hop = 0.0f;
            v.dropFrom = 0.0f;
        }
    }

    void animateQueen(int col, int toRow, float duration, float hop, float dropFrom) {
        QueenVisual& v = visuals[col];
        v.fromRow = v.visible ? v.row() : (float)toRow;
        v.toRow = (float)toRow;
        v.visible = true;
        v.t = 0.0f;
        v.duration = std::max(duration, 0.01f);
        v.hop = hop;
        v.dropFrom = dropFrom;
    }

    bool anyAnimating() {
        for (const QueenVisual& v : visuals)
            if (v.visible && v.animating()) return true;
        return false;
    }

    void finishAnimations() {
        for (QueenVisual& v : visuals) v.t = 1.0f;
    }

    bool isTerminal(StepType t) {
        return t == StepType::Solved || t == StepType::Stuck || t == StepType::GaveUp;
    }

    void buildPrefixCounters() {
        const int n = (int)searchResult.steps.size();
        prefixMoves.assign(n, 0);
        prefixSideways.assign(n, 0);
        prefixRestarts.assign(n, 0);
        for (int i = 0; i < n; ++i) {
            const StepType t = searchResult.steps[i].type;
            const int pm = i ? prefixMoves[i - 1] : 0;
            const int ps = i ? prefixSideways[i - 1] : 0;
            const int pr = i ? prefixRestarts[i - 1] : 0;
            prefixMoves[i]    = pm + ((t == StepType::Move || t == StepType::Sideways) ? 1 : 0);
            prefixSideways[i] = ps + (t == StepType::Sideways ? 1 : 0);
            prefixRestarts[i] = pr + (t == StepType::Restart ? 1 : 0);
        }
    }

    // Show step 'i' with an animation from the previous step.
    void enterStep(int i, bool animate) {
        index = i;
        const SearchStep& s = searchResult.steps[i];
        const float spd = Config::SPEED_LEVELS[speedLevel];
        shownBoard = s.board;

        if (!animate) { snapVisualsTo(s.board); return; }

        switch (s.type) {
        case StepType::Move:
        case StepType::Sideways:
            animateQueen(s.col, s.toRow, Config::STEP_DURATION / spd, Config::HOP_HEIGHT, 0.0f);
            break;
        case StepType::Restart:
            // every queen jumps to its new random row at the same time
            for (int c = 0; c < Config::N; ++c)
                animateQueen(c, s.board[c], Config::RESTART_DURATION / spd,
                             Config::HOP_HEIGHT * 1.6f, 0.0f);
            restartFlashTimer = 1.2f;
            break;
        default:
            break;   // Start / terminal steps have nothing to animate
        }
    }

    // Terminal steps (Solved / Stuck) are shown automatically after the last move.
    void autoAdvanceToTerminal() {
        const int n = (int)searchResult.steps.size();
        if (index + 1 < n && isTerminal(searchResult.steps[index + 1].type))
            enterStep(index + 1, false);
    }

    void startPlayback() {
        buildPrefixCounters();
        appState = AppState::Playback;
        playing = false;
        pauseTimer = 0.0f;
        enterStep(0, false);
        autoAdvanceToTerminal();
    }
}

namespace Simulation {

void init() {
    HillClimbing::seedRandom(Config::RANDOM_SEED);
    editBoard = HillClimbing::emptyBoard();
    shownBoard = editBoard;
    snapVisualsTo(editBoard);
}

void update(float dt) {
    globalTime += dt;
    if (restartFlashTimer > 0.0f) restartFlashTimer -= dt;

    // ---- advance every queen animation ----
    for (QueenVisual& v : visuals)
        if (v.animating()) v.t = std::min(1.0f, v.t + dt / v.duration);

    // ---- benchmark (deferred so that "Running..." is drawn first) ----
    if (benchmarkCountdown > 0) {
        --benchmarkCountdown;
    } else if (benchmarkCountdown == 0) {
        benchmarkData = HillClimbing::benchmark(Config::BENCHMARK_RUNS);
        benchmarkCountdown = -1;
    }

    if (appState != AppState::Playback) return;

    if (!anyAnimating()) autoAdvanceToTerminal();

    // ---- automatic playback ----
    if (playing && !anyAnimating()) {
        if (isFinished()) { playing = false; return; }
        pauseTimer += dt;
        if (pauseTimer >= Config::STEP_PAUSE / Config::SPEED_LEVELS[speedLevel]) {
            pauseTimer = 0.0f;
            next();
        }
    }
}

AppState state() { return appState; }
float    time()  { return globalTime; }

// ---------------------------------------------------------------------
// Editing
// ---------------------------------------------------------------------
void placeQueen(int col, int row) {
    if (appState != AppState::Editing) return;
    if (col < 0 || col >= Config::N || row < 0 || row >= Config::N) return;

    if (editBoard[col] == row) {           // click on the queen again: remove it
        editBoard[col] = -1;
        visuals[col].visible = false;
    } else if (editBoard[col] < 0) {       // empty column: drop a new queen
        editBoard[col] = row;
        visuals[col].visible = false;
        animateQueen(col, row, 0.35f, 0.0f, Config::DROP_HEIGHT);
    } else {                               // move the queen inside its column
        editBoard[col] = row;
        animateQueen(col, row, Config::EDIT_MOVE_DURATION, Config::HOP_HEIGHT * 0.5f, 0.0f);
    }
    shownBoard = editBoard;
}

void randomizeBoard() {
    if (appState != AppState::Editing) edit();
    const Board b = HillClimbing::randomBoard();
    for (int c = 0; c < Config::N; ++c) {
        const bool wasVisible = visuals[c].visible;
        editBoard[c] = b[c];
        if (wasVisible) animateQueen(c, b[c], 0.45f, Config::HOP_HEIGHT * 0.8f, 0.0f);
        else            animateQueen(c, b[c], 0.40f + 0.05f * c, 0.0f, Config::DROP_HEIGHT);
    }
    shownBoard = editBoard;
}

void clearBoard() {
    if (appState != AppState::Editing) edit();
    editBoard = HillClimbing::emptyBoard();
    shownBoard = editBoard;
    snapVisualsTo(editBoard);
}

void loadPreset(int i) {
    if (i < 0 || i >= presetCount()) return;
    clearBoard();
    for (int c = 0; c < Config::N; ++c) {
        editBoard[c] = PRESETS[i].board[c];
        animateQueen(c, editBoard[c], 0.40f + 0.05f * c, 0.0f, Config::DROP_HEIGHT);
    }
    shownBoard = editBoard;
}

const char* presetName(int i) { return PRESETS[i].name; }
int presetCount() { return (int)(sizeof(PRESETS) / sizeof(PRESETS[0])); }

// ---------------------------------------------------------------------
// Algorithm
// ---------------------------------------------------------------------
SearchMode mode() { return searchMode; }

void setMode(SearchMode m) {
    searchMode = m;
    if (appState == AppState::Playback) analyze();   // same start board, new mode
}

bool analyze() {
    if (!HillClimbing::isComplete(editBoard)) return false;
    finishAnimations();
    searchResult = HillClimbing::run(editBoard, searchMode, true);
    startPlayback();
    return true;
}

void rerun() { analyze(); }

// ---------------------------------------------------------------------
// Playback controls
// ---------------------------------------------------------------------
void next() {
    if (appState != AppState::Playback) return;
    if (anyAnimating()) finishAnimations();          // "Next" completes the current move first
    if (index + 1 < (int)searchResult.steps.size())
        enterStep(index + 1, true);
}

void togglePlay() {
    if (appState != AppState::Playback) return;
    if (isFinished()) { reset(); playing = true; return; }  // replay from the beginning
    playing = !playing;
    pauseTimer = 0.0f;
}

void reset() {
    if (appState != AppState::Playback) return;
    playing = false;
    restartFlashTimer = 0.0f;
    enterStep(0, false);
    autoAdvanceToTerminal();
}

void finish() {
    if (appState != AppState::Playback) return;
    playing = false;
    enterStep((int)searchResult.steps.size() - 1, false);
}

void edit() {
    appState = AppState::Editing;
    playing = false;
    restartFlashTimer = 0.0f;
    shownBoard = editBoard;
    snapVisualsTo(editBoard);
}

void speedUp()   { speedLevel = std::min(speedLevel + 1, Config::SPEED_LEVEL_COUNT - 1); }
void speedDown() { speedLevel = std::max(speedLevel - 1, 0); }
float speed()    { return Config::SPEED_LEVELS[speedLevel]; }

// ---------------------------------------------------------------------
// Queries
// ---------------------------------------------------------------------
const Board& board()      { return shownBoard; }
const Board& startBoard() { return editBoard; }
const QueenVisual& queen(int c) { return visuals[c]; }
int currentH() { return HillClimbing::computeH(shownBoard); }
const SearchResult& result() { return searchResult; }
const SearchStep& currentStep() { return searchResult.steps[index]; }
int stepIndex() { return index; }
int stepCount() { return (int)searchResult.steps.size(); }

int movesSoFar()    { return prefixMoves.empty()    ? 0 : prefixMoves[index]; }
int sidewaysSoFar() { return prefixSideways.empty() ? 0 : prefixSideways[index]; }
int restartsSoFar() { return prefixRestarts.empty() ? 0 : prefixRestarts[index]; }
int remainingMoves()    { return prefixMoves.empty()    ? 0 : prefixMoves.back() - prefixMoves[index]; }
int remainingRestarts() { return prefixRestarts.empty() ? 0 : prefixRestarts.back() - prefixRestarts[index]; }

bool isPlaying()   { return playing; }
bool isAnimating() { return anyAnimating(); }

bool isFinished() {
    return appState == AppState::Playback && !searchResult.steps.empty() &&
           isTerminal(searchResult.steps[index].type);
}

int movingColumn() {
    if (appState != AppState::Playback || !anyAnimating()) return -1;
    const SearchStep& s = searchResult.steps[index];
    return (s.type == StepType::Move || s.type == StepType::Sideways) ? s.col : -1;
}

bool restartFlash(float& strength) {
    strength = std::max(0.0f, restartFlashTimer / 1.2f);
    return restartFlashTimer > 0.0f;
}

// ---------------------------------------------------------------------
// Benchmark
// ---------------------------------------------------------------------
void requestBenchmark() {
    benchmarkData.valid = false;
    benchmarkCountdown = 2;
}
bool benchmarkPending() { return benchmarkCountdown >= 0; }
const BenchmarkResult& benchmarkResult() { return benchmarkData; }
void closeBenchmark() { benchmarkData.valid = false; }

} // namespace Simulation
