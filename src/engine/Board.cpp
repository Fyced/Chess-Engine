#include "engine/Board.h"
#include <iostream>
#include <cctype>

static Piece charToPiece(char c) {
    Piece res;
    switch (std::tolower(c)) {
        case 'p': res.type = PieceType::Pawn;   break;
        case 'n': res.type = PieceType::Knight; break;
        case 'b': res.type = PieceType::Bishop; break;
        case 'r': res.type = PieceType::Rook;   break;
        case 'q': res.type = PieceType::Queen;  break;
        case 'k': res.type = PieceType::King;   break;
    }
    res.color = std::islower(c) ? Color::Black : Color::White;
    return res;
}

static char pieceToChar(Piece p) {
    char c = '.';
    switch (p.type) {
        case PieceType::Pawn:   c = 'p'; break;
        case PieceType::Knight: c = 'n'; break;
        case PieceType::Bishop: c = 'b'; break;
        case PieceType::Rook:   c = 'r'; break;
        case PieceType::Queen:  c = 'q'; break;
        case PieceType::King:   c = 'k'; break;
        case PieceType::None:   return '.';
    }
    return p.color == Color::White ? static_cast<char>(std::toupper(c)) : c;
}

static Color charToColor(char c) {
    return (c == 'w') ? Color::White : Color::Black;
}

Board::Board() {
    loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

Board::Board(const std::string& fen) {
    loadFEN(fen);
}

void Board::loadFEN(const std::string& fen) {
    for (Piece& p : board) p = Piece{};
    castleWK = castleWQ = castleBK = castleBQ = false;
    enPassant = -1;
    halfmoveClock = 0;
    fullMoveNumber = 0;
    history.clear();

    int sq = 56;
    int field = 0;

    for (char c : fen) {
        if (c == ' ') { field++; continue; }

        switch (field) {
            case 0:
                if (c == '/')             sq -= 16;
                else if (std::isdigit(c)) sq += c - '0';
                else                      board[sq++] = charToPiece(c);
                break;
            case 1:
                turn = charToColor(c);
                break;
            case 2:
                if (c == 'K') castleWK = true;
                if (c == 'Q') castleWQ = true;
                if (c == 'k') castleBK = true;
                if (c == 'q') castleBQ = true;
                break;
            case 3:
                if (c >= 'a' && c <= 'h')      enPassant = c - 'a';
                else if (c >= '1' && c <= '8') enPassant += (c - '1') * 8;
                break;
            case 4:
                halfmoveClock = halfmoveClock * 10 + (c - '0');
                break;
            case 5:
                fullMoveNumber = fullMoveNumber * 10 + (c - '0');
                break;
        }
    }

    if (fullMoveNumber == 0) fullMoveNumber = 1;
}

void Board::makeMove(const Move& m) {
    // TODO
}

void Board::unmakeMove(const Move& m) {
    // TODO
}

void Board::print() const {
    for (int rank = 7; rank >= 0; rank--) {
        std::cout << rank + 1 << "  ";
        for (int file = 0; file < 8; file++) {
            std::cout << pieceToChar(board[rank * 8 + file]) << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "\n   a b c d e f g h\n";
}
