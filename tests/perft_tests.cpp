#include <iostream>
#include "engine/Board.h"
#include "engine/MoveGen.h"

long long perft(Board& board, int depth) {
    if (depth == 0) return 1;

    long long count = 0;
    for (const Move& m : generateLegalMoves(board)) {
        board.makeMove(m);
        count += perft(board, depth - 1);
        board.unmakeMove(m);
    }
    return count;
}

int main() {
    Board board;
    std::cout << "perft(1) = " << perft(board, 1) << " (expected 20)\n";
    return 0;
}
