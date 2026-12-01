// =====================================================================
//  File   : Simulation.h
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: Application state machine and playback of the recorded search.
//
//   EDITING  : the user places / moves queens with the mouse.
//   PLAYBACK : the search was executed and recorded; the user steps
//              through it with Next / Play / Pause / Reset / speed.
//
//  It also owns the animation of every queen (smooth glide + hop arc).
// =====================================================================
#pragma once

#include "HillClimbing.h"

enum class AppState { Editing, Playback };

// Animation track of one queen (one per column).
struct QueenVisual {
    bool  visible  = false;
    float fromRow  = 0.0f;
    float toRow    = 0.0f;
    float t        = 1.0f;   // 0..1 progress, 1 = finished
    float duration = 0.3f;   // seconds
    float hop      = 0.0f;   // height of the jump arc
    float dropFrom = 0.0f;   // start height when a queen is placed

    float eased() const;     // smoothstep(t)
    float row() const;       // current (fractional) row
    float lift() const;      // current height above the board
    float tilt() const;      // lean angle in degrees while jumping
    bool  animating() const { return t < 1.0f; }
};

namespace Simulation {

    void init();
    void update(float dt);

    AppState state();
    float    time();          // seconds since start (for idle animations)

    // ---- editing ------------------------------------------------------
    void placeQueen(int col, int row);   // click: place / move / remove
    void randomizeBoard();
    void clearBoard();
    void loadPreset(int index);          // 0 = lecture h=17, 1 = local min h=1
    const char* presetName(int index);
    int  presetCount();

    // ---- algorithm ----------------------------------------------------
    SearchMode mode();
    void setMode(SearchMode m);          // re-runs from the same start board
    bool analyze();                      // false if the board is incomplete
    void rerun();                        // same board, new random tie-breaks

    // ---- playback controls -------------------------------------------
    void next();
    void togglePlay();
    void reset();
    void finish();
    void edit();
    void speedUp();
    void speedDown();
    float speed();

    // ---- queries for rendering / UI ------------------------------------
    const Board&        board();         // logical board of the shown step
    const Board&        startBoard();
    const QueenVisual&  queen(int col);
    int                 currentH();
    const SearchResult& result();
    const SearchStep&   currentStep();
    int  stepIndex();
    int  stepCount();
    int  movesSoFar();
    int  sidewaysSoFar();
    int  restartsSoFar();
    int  remainingMoves();
    int  remainingRestarts();
    bool isPlaying();
    bool isAnimating();
    bool isFinished();                   // terminal step reached
    int  movingColumn();                 // column being animated, -1 if none
    bool restartFlash(float& strength);  // true shortly after a restart

    // ---- benchmark ----------------------------------------------------
    void requestBenchmark();             // runs on the next update (after one frame)
    bool benchmarkPending();
    const BenchmarkResult& benchmarkResult();
    void closeBenchmark();
}
