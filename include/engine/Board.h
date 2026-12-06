#pragma once
#include <string>
#include <vector>
#include "engine/Types.h"

class Board {
public:
    Board();
    explicit Board(const std::string& fen);

    void loadFEN(const std::string& fen);
    std::string toFEN() const;
    std::string positionKey() const;

    void makeMove(const Move& m);
    void unmakeMove(const Move& m);

    bool isSquareAttacked(Square sq, Color by) const;
    bool inCheck() const;

    void print() const;

    Piece board[NUM_SQUARES];
    Color turn = Color::White;
    bool castleWK = false, castleWQ = false, castleBK = false, castleBQ = false;
    Square enPassant = NO_SQUARE;
    int halfmoveClock = 0;
    int fullMoveNumber = 1;
    Square kingSquare[2] = {NO_SQUARE, NO_SQUARE};
    int material = 0;
    int controlScore = 0;

private:
    struct UndoInfo {
        Piece captured;
        bool castleWK, castleWQ, castleBK, castleBQ;
        Square enPassant;
        int halfmoveClock;
        int material;
        int controlScore;
    };
    std::vector<UndoInfo> history;

    void updateCastlingRights(Square sq);
};
