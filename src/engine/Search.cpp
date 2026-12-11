#include "engine/Search.h"
#include "engine/MoveGen.h"

using namespace std;

constexpr int INF =  1000000;

Color turnActualNode;

int evaluate(const Board& board){
    //Checkmate is evaluated in negamax function

    int score = board.material + board.controlScore;
    return board.turn == Color::White ? score : -score;
}

int negamax(Board& board, int depth, int alph, int B){
    if(board.isRepetition()) return board.turn == turnActualNode ? -50 : 50;       //It is not 0 to penalise a little the 3 fold repetition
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
        int score = -negamax(board,depth-1,-B, -alph);
        best = max(best,score);
        board.unmakeMove(m);
        if(best > alph) alph = best;
        if(alph >= B) return alph;
    }
    return best;
}

Node findBestMove(Board& board, int depth) {
    const vector<Move> moves = generateLegalMoves(board);
    if (moves.empty()) return Node{};

    turnActualNode = board.turn;
    Node n = Node{-INF};
    for(const Move& m : moves){
        board.makeMove(m);
        int score = -negamax(board, depth,-INF,-n.score);
        if(score > n.score) n = Node{score,m};
        board.unmakeMove(m);
    }
    return n;
}


