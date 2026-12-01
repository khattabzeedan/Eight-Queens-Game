// Search.h - Khattab Zeedan (202310229): Hill Climbing for the 8-Queens problem
#pragma once
#include <vector>

const int N = 8, SIDEWAYS_LIMIT = 100, MAX_RESTARTS = 500;     // board size, max equal-h moves in a row
struct Board { int row[N]; };                                    // row[c] = row of the queen in column c (-1 = empty)
enum StepType { START, MOVE, SIDEWAYS, RESTART };
struct Step { Board b; int h; StepType type; };

bool attacks(int c1, int r1, int c2, int r2);
int  attackingPairs(const Board& b);                             // h(n)
Board randomBoard();
std::vector<Step> hillClimbing(const Board& start, bool developed);   // false: Basic | true: Random Restart + Sideways
