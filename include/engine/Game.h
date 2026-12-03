#pragma once
#include <string>
#include <vector>
#include "engine/Board.h"

enum class GameStatus {
    Ongoing,
    Checkmate,
    Stalemate,
    FiftyMoveRule,
    ThreefoldRepetition,
    InsufficientMaterial
};

class Game {
public:
    Game();
    explicit Game(const std::string& fen);

    void reset(const std::string& fen = START_FEN);

    bool play(const Move& move);
    bool play(const std::string& uci);
    bool undo();

    std::vector<Move> legalMoves();
    GameStatus status();

    const Board& board() const { return board_; }
    const std::vector<Move>& moves() const { return moves_; }

private:
    Board board_;
    std::vector<Move> moves_;
    std::vector<std::string> positions_;

    int repetitionCount() const;
    bool hasInsufficientMaterial() const;
};

std::string statusToString(GameStatus status);
