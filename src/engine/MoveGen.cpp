#include "engine/MoveGen.h"

namespace {

constexpr PieceType PROMOTIONS[] = {PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight};

void addPawnMove(std::vector<Move>& moves, Square from, Square to, bool capture, bool promotion) {
    if (!promotion) {
        moves.push_back(Move{.from = from, .to = to, .isCapture = capture});
        return;
    }
    for (PieceType type : PROMOTIONS) {
        moves.push_back(Move{.from = from, .to = to, .promotion = type, .isCapture = capture});
    }
}

void generatePawnMoves(const Board& b, Square from, std::vector<Move>& moves) {
    const Color us = b.turn;
    const int dir = (us == Color::White) ? 1 : -1;
    const int startRank = (us == Color::White) ? 1 : 6;
    const int promoRank = (us == Color::White) ? 7 : 0;

    const int f = fileOf(from);
    const int r = rankOf(from);
    const int next = r + dir;
    if (!onBoard(f, next)) return;

    const bool promotion = (next == promoRank);
    const Square one = makeSquare(f, next);

    if (b.board[one].isEmpty()) {
        addPawnMove(moves, from, one, false, promotion);
        if (r == startRank) {
            const Square two = makeSquare(f, r + 2 * dir);
            if (b.board[two].isEmpty()) moves.push_back(Move{.from = from, .to = two});
        }
    }

    for (int df : {-1, 1}) {
        if (!onBoard(f + df, next)) continue;
        const Square to = makeSquare(f + df, next);
        const Piece& target = b.board[to];

        if (!target.isEmpty() && target.color != us) {
            addPawnMove(moves, from, to, true, promotion);
        } else if (target.isEmpty() && to == b.enPassant) {
            moves.push_back(Move{.from = from, .to = to, .isCapture = true, .isEnPassant = true});
        }
    }
}

void generateStepMoves(const Board& b, Square from, const auto& offsets, std::vector<Move>& moves) {
    const int f = fileOf(from);
    const int r = rankOf(from);

    for (const auto& o : offsets) {
        const int file = f + o[0];
        const int rank = r + o[1];
        if (!onBoard(file, rank)) continue;

        const Square to = makeSquare(file, rank);
        const Piece& target = b.board[to];
        if (target.isEmpty()) {
            moves.push_back(Move{.from = from, .to = to});
        } else if (target.color != b.turn) {
            moves.push_back(Move{.from = from, .to = to, .isCapture = true});
        }
    }
}

void generateSlidingMoves(const Board& b, Square from, const auto& dirs, std::vector<Move>& moves) {
    const int f = fileOf(from);
    const int r = rankOf(from);

    for (const auto& d : dirs) {
        int file = f + d[0];
        int rank = r + d[1];

        while (onBoard(file, rank)) {
            const Square to = makeSquare(file, rank);
            const Piece& target = b.board[to];

            if (target.isEmpty()) {
                moves.push_back(Move{.from = from, .to = to});
            } else {
                if (target.color != b.turn) moves.push_back(Move{.from = from, .to = to, .isCapture = true});
                break;
            }
            file += d[0];
            rank += d[1];
        }
    }
}

void generateCastling(const Board& b, std::vector<Move>& moves) {
    const Color us = b.turn;
    const Color them = opposite(us);
    const bool white = (us == Color::White);
    const Square king = white ? 4 : 60;

    const Piece& k = b.board[king];
    if (k.type != PieceType::King || k.color != us) return;

    const bool kingSide = white ? b.castleWK : b.castleBK;
    const bool queenSide = white ? b.castleWQ : b.castleBQ;
    if (!kingSide && !queenSide) return;
    if (b.isSquareAttacked(king, them)) return;

    auto isOwnRook = [&](Square sq) {
        return b.board[sq].type == PieceType::Rook && b.board[sq].color == us;
    };
    auto isEmpty = [&](Square sq) { return b.board[sq].isEmpty(); };
    auto isSafe = [&](Square sq) { return !b.isSquareAttacked(sq, them); };

    if (kingSide && isOwnRook(king + 3) && isEmpty(king + 1) && isEmpty(king + 2) &&
        isSafe(king + 1) && isSafe(king + 2)) {
        moves.push_back(Move{.from = king, .to = king + 2, .isCastle = true});
    }

    if (queenSide && isOwnRook(king - 4) && isEmpty(king - 1) && isEmpty(king - 2) && isEmpty(king - 3) &&
        isSafe(king - 1) && isSafe(king - 2)) {
        moves.push_back(Move{.from = king, .to = king - 2, .isCastle = true});
    }
}

}

void generatePseudoLegalMoves(const Board& b, std::vector<Move>& moves) {
    for (Square sq = 0; sq < NUM_SQUARES; sq++) {
        const Piece& p = b.board[sq];
        if (p.isEmpty() || p.color != b.turn) continue;

        switch (p.type) {
            case PieceType::Pawn:   generatePawnMoves(b, sq, moves); break;
            case PieceType::Knight: generateStepMoves(b, sq, KNIGHT_OFFSETS, moves); break;
            case PieceType::Bishop: generateSlidingMoves(b, sq, BISHOP_DIRS, moves); break;
            case PieceType::Rook:   generateSlidingMoves(b, sq, ROOK_DIRS, moves); break;
            case PieceType::Queen:
                generateSlidingMoves(b, sq, ROOK_DIRS, moves);
                generateSlidingMoves(b, sq, BISHOP_DIRS, moves);
                break;
            case PieceType::King:   generateStepMoves(b, sq, KING_OFFSETS, moves); break;
            case PieceType::None:   break;
        }
    }
    generateCastling(b, moves);
}

std::vector<Move> generateLegalMoves(Board& b) {
    std::vector<Move> pseudo;
    pseudo.reserve(64);
    generatePseudoLegalMoves(b, pseudo);

    std::vector<Move> legal;
    legal.reserve(pseudo.size());

    const Color us = b.turn;
    for (const Move& m : pseudo) {
        b.makeMove(m);
        if (!b.isSquareAttacked(b.kingSquare[colorIndex(us)], opposite(us))) legal.push_back(m);
        b.unmakeMove(m);
    }
    return legal;
}
