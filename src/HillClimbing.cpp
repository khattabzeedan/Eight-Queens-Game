// =====================================================================
//  File   : HillClimbing.cpp
//  Owner  : Khattab Zeedan (202310229) - Member 2: Algorithm & Interaction
//  Purpose: Steepest-ascent hill climbing with optional sideways moves
//           and random restarts (lecture: Local Search and Optimization).
//
//  Lecture pseudo-code (slide 6):
//      current <- MAKE-NODE(INITIAL-STATE[problem])
//      loop do
//          neighbor <- a highest valued successor of current
//          if VALUE[neighbor] <= VALUE[current] then return STATE[current]
//          current <- neighbor
//  Here VALUE = -h, so "highest valued successor" = successor with lowest h.
// =====================================================================
#include "HillClimbing.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace {
    std::mt19937 rng;   // one random generator for the whole program

    int randomInt(int lo, int hi) {   // inclusive range
        std::uniform_int_distribution<int> dist(lo, hi);
        return dist(rng);
    }

    // A candidate move: put the queen of column 'col' on row 'row'
    struct Move { int col; int row; };

    // Find the lowest h among all successors (8 columns x 7 other rows = 56).
    // All successors with that value are returned in 'best' (ties).
    int bestSuccessors(const Board& b, std::vector<Move>& best) {
        best.clear();
        int bestH = 1 << 30;
        Board next = b;
        for (int c = 0; c < Config::N; ++c) {
            const int originalRow = b[c];
            for (int r = 0; r < Config::N; ++r) {
                if (r == originalRow) continue;
                next[c] = r;
                const int h = HillClimbing::computeH(next);
                if (h < bestH) {
                    bestH = h;
                    best.clear();
                    best.push_back({ c, r });
                } else if (h == bestH) {
                    best.push_back({ c, r });
                }
            }
            next[c] = originalRow;
        }
        return bestH;
    }

    Move chooseMove(const std::vector<Move>& best) {
        if (!Config::TIE_BREAK_RANDOM || best.size() == 1) return best.front();
        return best[randomInt(0, (int)best.size() - 1)];  // slide 7: random among the best
    }
}

namespace HillClimbing {

const char* const MODE_NAMES[] = { "Basic Steepest-Ascent", "+ Sideways Moves", "+ Random Restart" };

void seedRandom(unsigned int seed) {
    if (seed == 0)
        seed = (unsigned int)std::chrono::steady_clock::now().time_since_epoch().count();
    rng.seed(seed);
}

Board emptyBoard() {
    Board b;
    b.fill(-1);
    return b;
}

Board randomBoard() {
    Board b;
    for (int c = 0; c < Config::N; ++c) b[c] = randomInt(0, Config::N - 1);
    return b;
}

bool isComplete(const Board& b) {
    for (int c = 0; c < Config::N; ++c)
        if (b[c] < 0) return false;
    return true;
}

bool attacks(int c1, int r1, int c2, int r2) {
    return r1 == r2 || std::abs(r1 - r2) == std::abs(c1 - c2);
}

int computeH(const Board& b) {
    int h = 0;
    for (int i = 0; i < Config::N; ++i) {
        if (b[i] < 0) continue;
        for (int j = i + 1; j < Config::N; ++j) {
            if (b[j] < 0) continue;
            if (attacks(i, b[i], j, b[j])) ++h;
        }
    }
    return h;
}

void successorTable(const Board& b, int hTable[Config::N][Config::N]) {
    Board next = b;
    for (int c = 0; c < Config::N; ++c) {
        for (int r = 0; r < Config::N; ++r) {
            next[c] = r;
            hTable[c][r] = computeH(next);
        }
        next[c] = b[c];
    }
}

SearchResult run(const Board& start, SearchMode mode, bool recordSteps) {
    SearchResult result;
    result.mode = mode;

    const bool allowSideways = (mode == SearchMode::Sideways) ||
                               (mode == SearchMode::RandomRestart && Config::RESTART_USES_SIDEWAYS);
    const bool allowRestart  = (mode == SearchMode::RandomRestart);

    Board current = start;
    int   h = computeH(current);
    int   sidewaysInRow = 0;
    int   attempt = 0;
    int   movesThisClimb = 0;

    auto record = [&](SearchStep s) {
        if (recordSteps) result.steps.push_back(s);
    };

    SearchStep first;
    first.type = StepType::Start;
    first.board = current;
    first.h = h;
    record(first);

    std::vector<Move> best;
    best.reserve(64);

    while (true) {
        // ---- goal test -------------------------------------------------
        if (h == 0) {
            SearchStep s;
            s.type = StepType::Solved;
            s.board = current; s.h = 0; s.attempt = attempt;
            record(s);
            result.solved = true;
            break;
        }

        // ---- look at all 56 neighbors ----------------------------------
        const int bestH = bestSuccessors(current, best);

        StepType moveType;
        if (bestH < h) {
            moveType = StepType::Move;                 // strictly better: go downhill
            sidewaysInRow = 0;
        } else if (allowSideways && bestH == h && sidewaysInRow < Config::SIDEWAYS_LIMIT) {
            moveType = StepType::Sideways;             // plateau: try a sideways move
            ++sidewaysInRow;
        } else {
            // ---- stuck in a local minimum (or plateau limit reached) ----
            if (allowRestart && result.restarts < Config::MAX_RESTARTS) {
                const int stuckH = h;
                current = randomBoard();
                h = computeH(current);
                ++attempt;
                ++result.restarts;
                sidewaysInRow = 0;
                movesThisClimb = 0;

                SearchStep s;
                s.type = StepType::Restart;
                s.board = current; s.h = h;
                s.attempt = attempt; s.stuckH = stuckH;
                record(s);
                continue;
            }
            SearchStep s;
            s.type = allowRestart ? StepType::GaveUp : StepType::Stuck;
            s.board = current; s.h = h; s.attempt = attempt;
            s.sidewaysUsed = sidewaysInRow;
            record(s);
            break;
        }

        // ---- apply the chosen move --------------------------------------
        const Move m = chooseMove(best);
        SearchStep s;
        s.type = moveType;
        s.col = m.col;
        s.fromRow = current[m.col];
        s.toRow = m.row;
        current[m.col] = m.row;
        h = bestH;
        s.board = current;
        s.h = h;
        s.attempt = attempt;
        s.sidewaysUsed = sidewaysInRow;
        record(s);

        ++result.moves;
        ++movesThisClimb;
        if (moveType == StepType::Sideways) ++result.sidewaysMoves;
    }

    result.finalH = h;
    result.movesLastClimb = movesThisClimb;
    return result;
}

BenchmarkResult benchmark(int runs) {
    BenchmarkResult out;
    const auto t0 = std::chrono::steady_clock::now();

    for (int m = 0; m < 3; ++m) {
        BenchmarkRow& row = out.rows[m];
        row.mode = (SearchMode)m;
        row.runs = runs;

        long long stepsSuccess = 0, stepsFailure = 0, restarts = 0, totalMoves = 0;
        for (int i = 0; i < runs; ++i) {
            const SearchResult r = run(randomBoard(), row.mode, false);
            if (r.solved) { ++row.solved; stepsSuccess += r.moves; }
            else          { stepsFailure += r.moves; }
            restarts   += r.restarts;
            totalMoves += r.moves;
        }
        const int failed = runs - row.solved;
        row.successRate     = runs > 0 ? (float)row.solved / runs : 0.0f;
        row.avgStepsSuccess = row.solved > 0 ? (float)stepsSuccess / row.solved : 0.0f;
        row.avgStepsFailure = failed > 0 ? (float)stepsFailure / failed : 0.0f;
        // slide 17: expected steps = 1*s + (1/p - 1)*f
        row.expectedSteps   = row.successRate > 0.0f
            ? row.avgStepsSuccess + (1.0f / row.successRate - 1.0f) * row.avgStepsFailure
            : 0.0f;
        row.avgRestarts     = runs > 0 ? (float)restarts / runs : 0.0f;
        row.avgTotalMoves   = runs > 0 ? (float)totalMoves / runs : 0.0f;
    }

    out.elapsedMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - t0).count();
    out.valid = true;
    return out;
}

std::string boardToString(const Board& b) {
    std::string s = "[";
    for (int c = 0; c < Config::N; ++c) {
        if (c) s += ' ';
        s += (b[c] < 0) ? std::string("-") : std::to_string(b[c] + 1);
    }
    return s + "]";
}

} // namespace HillClimbing

const char* searchModeName(SearchMode mode) {
    return HillClimbing::MODE_NAMES[(int)mode];
}
