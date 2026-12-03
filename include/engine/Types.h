#pragma once

constexpr int NUM_SQUARES = 64;

enum class Color { White, Black };
enum class PieceType { None, Pawn, Knight, Bishop, Rook, Queen, King };

struct Piece {
    PieceType type = PieceType::None;
    Color color = Color::White;

    bool isEmpty() const { return type == PieceType::None; }
};

using Square = int;

struct Move {
    Square from = 0;
    Square to = 0;
    PieceType promotion = PieceType::None;
    bool isCapture = false;
    bool isEnPassant = false;
    bool isCastle = false;
};
