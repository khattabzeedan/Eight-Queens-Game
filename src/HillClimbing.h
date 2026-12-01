// =====================================================================
//  File   : HillClimbing.h
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: The real local-search algorithm for the Eight Queens problem
//           (Russell & Norvig, Chapter 4 - Local Search, as taught in the
//           AI lecture). The search is executed completely and every
//           state is recorded, so the graphics part can replay it.
//
//  State  : board[c] = row of the queen in column c (one queen per column),
//           -1 means "no queen placed yet" (only while editing).
//  h(n)   : number of pairs of queens attacking each other
//           (same row or same diagonal, directly or indirectly).
//  Goal   : h = 0. We MINIMIZE h, so a "local maximum" of the objective
//           (-h) is a "local minimum" of h.
// =====================================================================
#pragma once

#include <array>
#include <random>
#include <string>
#include <vector>
#include "Config.h"

using Board = std::array<int, Config::N>;

// ---------------------------------------------------------------------
// The three algorithm variants shown in the simulation
// ---------------------------------------------------------------------
enum class SearchMode {
    Basic = 0,      // steepest-ascent: stop when no neighbor is strictly better
    Sideways = 1,   // + allow up to SIDEWAYS_LIMIT moves on a plateau
    RandomRestart = 2  // + restart from a random board when stuck
};

const char* searchModeName(SearchMode mode);

// ---------------------------------------------------------------------
// One recorded event of the search (one "frame" of the replay)
// ---------------------------------------------------------------------
enum class StepType {
    Start,      // initial board
    Move,       // downhill move (h decreased)
    Sideways,   // sideways move (h unchanged, plateau)
    Restart,    // random restart (new random board)
    Solved,     // terminal: h = 0
    Stuck,      // terminal: local minimum / plateau limit reached
    GaveUp      // terminal: MAX_RESTARTS reached (practically never)
};

struct SearchStep {
    StepType type = StepType::Start;
    Board board{};       // board AFTER this step
    int h = 0;           // h of that board
    int col = -1;        // moved column (Move / Sideways)
    int fromRow = -1;
    int toRow = -1;
    int attempt = 0;     // 0 = first climb, k = after k restarts
    int stuckH = 0;      // for Restart: h of the local minimum we left
    int sidewaysUsed = 0;// consecutive sideways moves at this point
};

struct SearchResult {
    SearchMode mode = SearchMode::Basic;
    std::vector<SearchStep> steps;  // steps[0] is always Start
    bool solved = false;
    int  finalH = 0;
    int  moves = 0;          // all queen moves (downhill + sideways)
    int  sidewaysMoves = 0;
    int  restarts = 0;
    int  movesLastClimb = 0; // moves of the successful (last) climb
};

// ---------------------------------------------------------------------
// Benchmark (reproduces the numbers of slides 13, 14 and 17)
// ---------------------------------------------------------------------
struct BenchmarkRow {
    SearchMode mode = SearchMode::Basic;
    int   runs = 0;
    int   solved = 0;
    float successRate = 0.0f;   // p
    float avgStepsSuccess = 0;  // s
    float avgStepsFailure = 0;  // f
    float expectedSteps = 0;    // s + (1/p - 1) * f   (slide 17)
    float avgRestarts = 0;      // random-restart mode only
    float avgTotalMoves = 0;    // random-restart mode only
};

struct BenchmarkResult {
    bool valid = false;
    BenchmarkRow rows[3];
    double elapsedMs = 0.0;
};

// ---------------------------------------------------------------------
// API
// ---------------------------------------------------------------------
namespace HillClimbing {

    void seedRandom(unsigned int seed);   // 0 = seed from the clock

    Board emptyBoard();
    Board randomBoard();
    bool  isComplete(const Board& b);     // all 8 queens placed?

    // h(n): number of attacking pairs (ignores empty columns)
    int computeH(const Board& b);

    // true if queens (c1,r1) and (c2,r2) attack each other
    bool attacks(int c1, int r1, int c2, int r2);

    // For the heat-map: hTable[c][r] = h if the queen of column c moved to row r
    void successorTable(const Board& b, int hTable[Config::N][Config::N]);

    // Run the full search from 'start' and record every state.
    SearchResult run(const Board& start, SearchMode mode, bool recordSteps = true);

    // Run 'runs' random boards for every mode.
    BenchmarkResult benchmark(int runs);

    std::string boardToString(const Board& b);   // "[5 6 7 4 5 6 7 6]" (1-based rows)
}
