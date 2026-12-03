#pragma once
#include <string>
#include <vector>
#include "engine/Types.h"

class Board {
public:
    Board();
    explicit Board(const std::string& fen);

    void loadFEN(const std::string& fen);
    void makeMove(const Move& m);
    void unmakeMove(const Move& m);
    void print() const;

    Piece board[NUM_SQUARES];
    Color turn = Color::White;
    bool castleWK = false, castleWQ = false, castleBK = false, castleBQ = false;
    Square enPassant = -1;
    int halfmoveClock = 0;
    int fullMoveNumber = 1;

private:
    struct UndoInfo {
        Piece captured;
        bool castleWK, castleWQ, castleBK, castleBQ;
        Square enPassant;
        int halfmoveClock;
    };
    std::vector<UndoInfo> history;
};
