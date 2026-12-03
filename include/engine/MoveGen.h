#pragma once
#include <vector>
#include "engine/Board.h"

void generatePseudoLegalMoves(const Board& board, std::vector<Move>& moves);
std::vector<Move> generateLegalMoves(Board& board);
