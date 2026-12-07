#include "engine/Search.h"
#include "engine/MoveGen.h"

using namespace std;

constexpr int INF =  1000000;

int evaluate(const Board& board){
    //Checkmate is evaluated in negamax function

    int score = board.material + board.controlScore;
    return board.turn == Color::White ? score : -score;
}

int negamax(Board& board, int depth){
    if(board.isRepetition()) return 0;
    vector<Move> moves;
    if(depth==0){
        if(board.inCheck()){
            moves = generateLegalMoves(board);
            if(moves.empty()) return -MATE-depth;   //Check for checkmate
        }
        return evaluate(board);
    }
    
    moves = generateLegalMoves(board);
    if(moves.empty()) return board.inCheck() ? -MATE-depth:0;   //Check for checkmate

    int best = -INF;
    for(const Move& m : moves){
        board.makeMove(m);
        int score = -negamax(board,depth-1);
        best = max(best,score);
        board.unmakeMove(m);
    }
    return best;
}

Node findBestMove(Board& board, int depth) {
    const vector<Move> moves = generateLegalMoves(board);
    if (moves.empty()) return Node{};

    Node n = Node{-INF};
    for(const Move& m : moves){
        board.makeMove(m);
        int score = -negamax(board, depth);
        if(score > n.score) n = Node{score,m};
        board.unmakeMove(m);
    }
    return n;
}


