#include "engine/Game.h"
#include "engine/MoveGen.h"
#include <algorithm>

Game::Game() {
    reset();
}

Game::Game(const std::string& fen) {
    reset(fen);
}

void Game::reset(const std::string& fen) {
    board_.loadFEN(fen);
    moves_.clear();
    positions_.clear();
    sanMoves_.clear();
    positions_.push_back(board_.positionKey());
}

std::vector<Move> Game::legalMoves() {
    return generateLegalMoves(board_);
}

bool Game::play(const Move& move) {
    const std::vector<Move> legalList = legalMoves();
    for (const Move& legal : legalList) {
        if (legal.from == move.from && legal.to == move.to && legal.promotion == move.promotion) {
            sanMoves_.push_back(toSan(legal, legalList));
            board_.makeMove(legal);
            moves_.push_back(legal);
            positions_.push_back(board_.positionKey());
            return true;
        }
    }
    return false;
}

bool Game::play(const std::string& uci) {
    if (uci.size() != 4 && uci.size() != 5) return false;

    Move move;
    move.from = stringToSquare(uci.substr(0, 2));
    move.to = stringToSquare(uci.substr(2, 2));
    if (move.from == NO_SQUARE || move.to == NO_SQUARE) return false;

    if (uci.size() == 5) {
        switch (uci[4]) {
            case 'q': move.promotion = PieceType::Queen;  break;
            case 'r': move.promotion = PieceType::Rook;   break;
            case 'b': move.promotion = PieceType::Bishop; break;
            case 'n': move.promotion = PieceType::Knight; break;
            default: return false;
        }
    }
    return play(move);
}

bool Game::undo() {
    if (moves_.empty()) return false;
    board_.unmakeMove(moves_.back());
    moves_.pop_back();
    positions_.pop_back();
    sanMoves_.pop_back();
    return true;
}

std::string Game::toSan(const Move& move, const std::vector<Move>& legal) {
    std::string san;
    const Piece piece = board_.board[move.from];

    if (move.isCastle) {
        san = (move.to > move.from) ? "O-O" : "O-O-O";
    } else if (piece.type == PieceType::Pawn) {
        if (move.isCapture) {
            san += static_cast<char>('a' + fileOf(move.from));
            san += 'x';
        }
        san += squareToString(move.to);
        switch (move.promotion) {
            case PieceType::Queen:  san += "=Q"; break;
            case PieceType::Rook:   san += "=R"; break;
            case PieceType::Bishop: san += "=B"; break;
            case PieceType::Knight: san += "=N"; break;
            default: break;
        }
    } else {
        switch (piece.type) {
            case PieceType::Knight: san += 'N'; break;
            case PieceType::Bishop: san += 'B'; break;
            case PieceType::Rook:   san += 'R'; break;
            case PieceType::Queen:  san += 'Q'; break;
            case PieceType::King:   san += 'K'; break;
            default: break;
        }

        bool ambiguous = false, sameFile = false, sameRank = false;
        for (const Move& other : legal) {
            if (other.to != move.to || other.from == move.from) continue;
            if (board_.board[other.from].type != piece.type) continue;
            ambiguous = true;
            if (fileOf(other.from) == fileOf(move.from)) sameFile = true;
            if (rankOf(other.from) == rankOf(move.from)) sameRank = true;
        }
        if (ambiguous) {
            if (!sameFile)      san += static_cast<char>('a' + fileOf(move.from));
            else if (!sameRank) san += static_cast<char>('1' + rankOf(move.from));
            else                san += squareToString(move.from);
        }

        if (move.isCapture) san += 'x';
        san += squareToString(move.to);
    }

    board_.makeMove(move);
    if (board_.inCheck()) san += generateLegalMoves(board_).empty() ? '#' : '+';
    board_.unmakeMove(move);
    return san;
}

GameStatus Game::status() {
    if (legalMoves().empty()) {
        return board_.inCheck() ? GameStatus::Checkmate : GameStatus::Stalemate;
    }
    if (board_.halfmoveClock >= 100) return GameStatus::FiftyMoveRule;
    if (repetitionCount() >= 3) return GameStatus::ThreefoldRepetition;
    if (hasInsufficientMaterial()) return GameStatus::InsufficientMaterial;
    return GameStatus::Ongoing;
}

int Game::repetitionCount() const {
    return static_cast<int>(std::count(positions_.begin(), positions_.end(), positions_.back()));
}

bool Game::hasInsufficientMaterial() const {
    int minors = 0;
    int bishopSquareColors[2] = {0, 0};

    for (Square sq = 0; sq < NUM_SQUARES; sq++) {
        switch (board_.board[sq].type) {
            case PieceType::Pawn:
            case PieceType::Rook:
            case PieceType::Queen:
                return false;
            case PieceType::Knight:
                minors++;
                break;
            case PieceType::Bishop:
                minors++;
                bishopSquareColors[(fileOf(sq) + rankOf(sq)) % 2]++;
                break;
            default:
                break;
        }
    }

    if (minors <= 1) return true;

    const int bishops = bishopSquareColors[0] + bishopSquareColors[1];
    return bishops == minors && (bishopSquareColors[0] == 0 || bishopSquareColors[1] == 0);
}

std::string statusToString(GameStatus status) {
    switch (status) {
        case GameStatus::Ongoing:              return "Ongoing";
        case GameStatus::Checkmate:            return "Checkmate";
        case GameStatus::Stalemate:            return "Stalemate";
        case GameStatus::FiftyMoveRule:        return "Draw by fifty-move rule";
        case GameStatus::ThreefoldRepetition:  return "Draw by threefold repetition";
        case GameStatus::InsufficientMaterial: return "Draw by insufficient material";
    }
    return "";
}
