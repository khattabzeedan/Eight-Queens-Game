// Search.cpp - Khattab Zeedan (202310229): the search runs fully and every state is recorded
#include "Search.h"
#include <cstdlib>

bool attacks(int c1, int r1, int c2, int r2) {           // same row or same diagonal
    return r1 == r2 || std::abs(r1 - r2) == std::abs(c1 - c2);
}

int attackingPairs(const Board& b) {                       // h = number of attacking pairs
    int h = 0;
    for (int i = 0; i < N; i++)
        for (int j = i + 1; j < N; j++)
            if (b.row[i] >= 0 && b.row[j] >= 0 && attacks(i, b.row[i], j, b.row[j])) h++;
    return h;
}

Board randomBoard() {
    Board b; for (int c = 0; c < N; c++) b.row[c] = std::rand() % N; return b;
}

// Best of the 56 successors (one queen moves inside its column); random choice among ties.
static int bestSuccessor(const Board& cur, Board& best) {
    int bestH = 1000, ties = 0;
    Board b = cur;
    for (int c = 0; c < N; c++, b = cur)
        for (int r = 0; r < N; r++) {
            if (r == cur.row[c]) continue;
            b.row[c] = r;
            int h = attackingPairs(b);
            if (h < bestH) { bestH = h; ties = 0; }
            if (h == bestH && std::rand() % ++ties == 0) best = b;   // every tie equally likely
        }
    return bestH;
}

std::vector<Step> hillClimbing(const Board& start, bool developed) {
    std::vector<Step> steps{{start, attackingPairs(start), START}};
    Board cur = start, next;
    int h = steps[0].h, sideways = 0, restarts = 0;
    while (h > 0) {                                        // goal: h = 0 (global minimum)
        int nh = bestSuccessor(cur, next);
        StepType type = MOVE;
        if (nh < h) sideways = 0;                          // downhill: always take it
        else if (developed && nh == h && sideways < SIDEWAYS_LIMIT) { sideways++; type = SIDEWAYS; }
        else if (developed && restarts++ < MAX_RESTARTS) { next = randomBoard(); nh = attackingPairs(next); sideways = 0; type = RESTART; }
        else break;                                        // Basic: local minimum -> stop
        cur = next; h = nh;
        steps.push_back({cur, h, type});
    }
    return steps;
}
