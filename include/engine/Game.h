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
    const std::vector<std::string>& sanMoves() const { return sanMoves_; }

private:
    Board board_;
    std::vector<Move> moves_;
    std::vector<std::string> positions_;
    std::vector<std::string> sanMoves_;

    std::string toSan(const Move& move, const std::vector<Move>& legal);

    int repetitionCount() const;
    bool hasInsufficientMaterial() const;
};

std::string statusToString(GameStatus status);
