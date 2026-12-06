#pragma once
#include <string>

constexpr int NUM_SQUARES = 64;
inline constexpr const char* START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

enum class Color { White, Black };
enum class PieceType { None, Pawn, Knight, Bishop, Rook, Queen, King };

struct Piece {
    PieceType type = PieceType::None;
    Color color = Color::White;

    bool isEmpty() const { return type == PieceType::None; }
};

using Square = int;
constexpr Square NO_SQUARE = -1;

struct Move {
    Square from = 0;
    Square to = 0;
    PieceType promotion = PieceType::None;
    bool isCapture = false;
    bool isEnPassant = false;
    bool isCastle = false;

    bool operator==(const Move&) const = default;
};


constexpr int PAWN_TABLE[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
     50,  50,  50,  50,  50,  50,  50,  50,
     10,  10,  20,  30,  30,  20,  10,  10,
      5,   5,  10,  25,  25,  10,   5,   5,
      0,   0,   0,  20,  20,   0,   0,   0,
      5,  -5, -10,   0,   0, -10,  -5,   5,
      5,  10,  10, -20, -20,  10,  10,   5,
      0,   0,   0,   0,   0,   0,   0,   0
};

constexpr int KNIGHT_TABLE[64] = {
    -50, -40, -30, -30, -30, -30, -40, -50,
    -40, -20,   0,   0,   0,   0, -20, -40,
    -30,   0,  10,  15,  15,  10,   0, -30,
    -30,   5,  15,  20,  20,  15,   5, -30,
    -30,   0,  15,  20,  20,  15,   0, -30,
    -30,   5,  10,  15,  15,  10,   5, -30,
    -40, -20,   0,   5,   5,   0, -20, -40,
    -50, -40, -30, -30, -30, -30, -40, -50
};

constexpr int BISHOP_TABLE[64] = {
    -20, -10, -10, -10, -10, -10, -10, -20,
    -10,   0,   0,   0,   0,   0,   0, -10,
    -10,   0,   5,  10,  10,   5,   0, -10,
    -10,   5,   5,  10,  10,   5,   5, -10,
    -10,   0,  10,  10,  10,  10,   0, -10,
    -10,  10,  10,  10,  10,  10,  10, -10,
    -10,   5,   0,   0,   0,   0,   5, -10,
    -20, -10, -10, -10, -10, -10, -10, -20
};

constexpr int ROOK_TABLE[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
      5,  10,  10,  10,  10,  10,  10,   5,
     -5,   0,   0,   0,   0,   0,   0,  -5,
     -5,   0,   0,   0,   0,   0,   0,  -5,
     -5,   0,   0,   0,   0,   0,   0,  -5,
     -5,   0,   0,   0,   0,   0,   0,  -5,
     -5,   0,   0,   0,   0,   0,   0,  -5,
      0,   0,   0,   5,   5,   0,   0,   0
};

constexpr int QUEEN_TABLE[64] = {
    -20, -10, -10,  -5,  -5, -10, -10, -20,
    -10,   0,   0,   0,   0,   0,   0, -10,
    -10,   0,   5,   5,   5,   5,   0, -10,
     -5,   0,   5,   5,   5,   5,   0,  -5,
      0,   0,   5,   5,   5,   5,   0,  -5,
    -10,   5,   5,   5,   5,   5,   0, -10,
    -10,   0,   5,   0,   0,   0,   0, -10,
    -20, -10, -10,  -5,  -5, -10, -10, -20
};

constexpr int KING_MIDDLEGAME_TABLE[64] = {
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -20, -30, -30, -40, -40, -30, -30, -20,
    -10, -20, -20, -20, -20, -20, -20, -10,
     20,  20,   0,   0,   0,   0,  20,  20,
     20,  30,  10,   0,   0,  10,  30,  20
};

constexpr int KING_ENDGAME_TABLE[64] = {
    -50, -40, -30, -20, -20, -30, -40, -50,
    -30, -20, -10,   0,   0, -10, -20, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -30,   0,   0,   0,   0, -30, -30,
    -50, -30, -30, -30, -30, -30, -30, -50
};

constexpr const int* PIECE_SQUARE_TABLES[7] = {
    nullptr,                 // None
    PAWN_TABLE,              // Pawn
    KNIGHT_TABLE,            // Knight
    BISHOP_TABLE,            // Bishop
    ROOK_TABLE,              // Rook
    QUEEN_TABLE,             // Queen
    KING_MIDDLEGAME_TABLE    // King
};

constexpr int PIECE_VALUE[] = {0, 100, 320, 330, 500, 900, 0};
constexpr int signedValue(Piece p) {
    const int v = PIECE_VALUE[static_cast<int>(p.type)];
    return p.color == Color::White ? v : -v;
}
constexpr int signedPst(Piece p, Square sq) {
    if (p.isEmpty()) return 0;
    const int v = PIECE_SQUARE_TABLES[static_cast<int>(p.type)][p.color == Color::White ? sq ^ 56 : sq];
    return p.color == Color::White ? v : -v;
}

constexpr Color opposite(Color c) { return c == Color::White ? Color::Black : Color::White; }
constexpr int colorIndex(Color c) { return static_cast<int>(c); }

constexpr int fileOf(Square s) { return s % 8; }
constexpr int rankOf(Square s) { return s / 8; }
constexpr Square makeSquare(int file, int rank) { return rank * 8 + file; }
constexpr bool onBoard(int file, int rank) { return file >= 0 && file < 8 && rank >= 0 && rank < 8; }

inline constexpr int KNIGHT_OFFSETS[8][2] = {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}};
inline constexpr int KING_OFFSETS[8][2]   = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
inline constexpr int ROOK_DIRS[4][2]      = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
inline constexpr int BISHOP_DIRS[4][2]    = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};

inline std::string squareToString(Square s) {
    return {static_cast<char>('a' + fileOf(s)), static_cast<char>('1' + rankOf(s))};
}

inline Square stringToSquare(const std::string& s) {
    if (s.size() != 2 || s[0] < 'a' || s[0] > 'h' || s[1] < '1' || s[1] > '8') return NO_SQUARE;
    return makeSquare(s[0] - 'a', s[1] - '1');
}

inline std::string moveToString(const Move& m) {
    std::string res = squareToString(m.from) + squareToString(m.to);
    switch (m.promotion) {
        case PieceType::Knight: res += 'n'; break;
        case PieceType::Bishop: res += 'b'; break;
        case PieceType::Rook:   res += 'r'; break;
        case PieceType::Queen:  res += 'q'; break;
        default: break;
    }
    return res;
}
