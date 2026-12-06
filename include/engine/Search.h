#pragma once
#include "engine/Board.h"

constexpr int MATE = 30000;

struct Node {
    int score = 0;
    Move move;
};

Node findBestMove(Board& board, int depth);
