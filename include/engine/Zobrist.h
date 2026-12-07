#pragma once
#include <cstdint>
#include "engine/Board.h"

struct ZobristKeys {
    uint64_t pieces[2][7][64]{};
    uint64_t blackToMove = 0;
    uint64_t castling[4]{};
    uint64_t enPassantFile[8]{};
};

constexpr uint64_t splitMix64(uint64_t& state) {
    uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

constexpr ZobristKeys makeZobristKeys() {
    ZobristKeys keys{};
    uint64_t state = 0x2545F4914F6CDD1DULL;

    for (int color = 0; color < 2; color++)
        for (int type = 1; type < 7; type++)
            for (int sq = 0; sq < NUM_SQUARES; sq++)
                keys.pieces[color][type][sq] = splitMix64(state);

    keys.blackToMove = splitMix64(state);
    for (uint64_t& k : keys.castling) k = splitMix64(state);
    for (uint64_t& k : keys.enPassantFile) k = splitMix64(state);
    return keys;
}

inline constexpr ZobristKeys ZOBRIST = makeZobristKeys();

constexpr uint64_t pieceKey(Piece p, Square sq) {
    if (p.type == PieceType::None) return 0;
    return ZOBRIST.pieces[colorIndex(p.color)][static_cast<int>(p.type)][sq];
}

inline uint64_t computeHash(const Board& board) {
    uint64_t hash = 0;

    for (Square sq = 0; sq < NUM_SQUARES; sq++) hash ^= pieceKey(board.board[sq], sq);

    if (board.turn == Color::Black) hash ^= ZOBRIST.blackToMove;
    if (board.castleWK) hash ^= ZOBRIST.castling[0];
    if (board.castleWQ) hash ^= ZOBRIST.castling[1];
    if (board.castleBK) hash ^= ZOBRIST.castling[2];
    if (board.castleBQ) hash ^= ZOBRIST.castling[3];
    if (board.enPassant != NO_SQUARE) hash ^= ZOBRIST.enPassantFile[fileOf(board.enPassant)];

    return hash;
}