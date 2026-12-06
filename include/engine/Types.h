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

constexpr int PIECE_VALUE[] = {0, 100, 320, 330, 500, 900, 0};
constexpr int signedValue(Piece p) {
    const int v = PIECE_VALUE[static_cast<int>(p.type)];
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
