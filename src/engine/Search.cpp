#include "engine/Search.h"
#include "engine/MoveGen.h"
#include <random>

Move findBestMove(Board& board) {
    // TODO: replace with Negamax search
    const std::vector<Move> moves = generateLegalMoves(board);
    if (moves.empty()) return Move{};

    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<size_t> dist(0, moves.size() - 1);
    return moves[dist(rng)];
}

int negamax(Board& board, int depth){
   if(depth==0){return evaluate(board);}

}

int evaluate(Board board){
    
}
