#include "engine/Board.h"
#include "engine/Zobrist.h"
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

static uint64_t castlingKey(const Board& b) {
    uint64_t key = 0;
    if (b.castleWK) key ^= ZOBRIST.castling[0];
    if (b.castleWQ) key ^= ZOBRIST.castling[1];
    if (b.castleBK) key ^= ZOBRIST.castling[2];
    if (b.castleBQ) key ^= ZOBRIST.castling[3];
    return key;
}

static uint64_t enPassantKey(Square sq) {
    return sq == NO_SQUARE ? 0 : ZOBRIST.enPassantFile[fileOf(sq)];
}

static Square castlingRookFrom(Square kingTo) {
    switch (kingTo) {
        case 6:  return 7;
        case 2:  return 0;
        case 62: return 63;
        case 58: return 56;
    }
    return NO_SQUARE;
}

static Square castlingRookTo(Square kingTo) {
    switch (kingTo) {
        case 6:  return 5;
        case 2:  return 3;
        case 62: return 61;
        case 58: return 59;
    }
    return NO_SQUARE;
}

Board::Board() {
    loadFEN(START_FEN);
}

Board::Board(const std::string& fen) {
    loadFEN(fen);
}

void Board::loadFEN(const std::string& fen) {
    for (Piece& p : board) p = Piece{};
    turn = Color::White;
    castleWK = castleWQ = castleBK = castleBQ = false;
    enPassant = NO_SQUARE;
    halfmoveClock = 0;
    fullMoveNumber = 0;
    kingSquare[0] = kingSquare[1] = NO_SQUARE;
    history.clear();

    int sq = 56;
    int field = 0;

    for (char c : fen) {
        if (c == ' ') { field++; continue; }

        switch (field) {
            case 0:
                if (c == '/') {
                    sq -= 16;
                } else if (std::isdigit(static_cast<unsigned char>(c))) {
                    sq += c - '0';
                } else {
                    board[sq] = charToPiece(c);
                    if (board[sq].type == PieceType::King) kingSquare[colorIndex(board[sq].color)] = sq;
                    sq++;
                }
                break;
            case 1:
                turn = (c == 'w') ? Color::White : Color::Black;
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

    sq = 0;
    material = 0;
    controlScore = 0;
    for(Piece p : board) {
        material += signedValue(p); 
        controlScore += signedPst(p,sq); 
        sq++;
    }
    hash = computeHash(*this);
}

std::string Board::toFEN() const {
    std::string fen;
    for (int rank = 7; rank >= 0; rank--) {
        int empty = 0;
        for (int file = 0; file < 8; file++) {
            const Piece& p = board[makeSquare(file, rank)];
            if (p.isEmpty()) {
                empty++;
                continue;
            }
            if (empty > 0) fen += static_cast<char>('0' + empty);
            empty = 0;
            fen += pieceToChar(p);
        }
        if (empty > 0) fen += static_cast<char>('0' + empty);
        if (rank > 0) fen += '/';
    }

    fen += (turn == Color::White) ? " w " : " b ";

    std::string castling;
    if (castleWK) castling += 'K';
    if (castleWQ) castling += 'Q';
    if (castleBK) castling += 'k';
    if (castleBQ) castling += 'q';
    fen += castling.empty() ? "-" : castling;

    fen += ' ';
    fen += (enPassant == NO_SQUARE) ? "-" : squareToString(enPassant);
    fen += ' ' + std::to_string(halfmoveClock) + ' ' + std::to_string(fullMoveNumber);
    return fen;
}

std::string Board::positionKey() const {
    const std::string fen = toFEN();
    int spaces = 0;
    for (size_t i = 0; i < fen.size(); i++) {
        if (fen[i] == ' ' && ++spaces == 4) return fen.substr(0, i);
    }
    return fen;
}

void Board::updateCastlingRights(Square sq) {
    switch (sq) {
        case 4:  castleWK = castleWQ = false; break;
        case 0:  castleWQ = false; break;
        case 7:  castleWK = false; break;
        case 60: castleBK = castleBQ = false; break;
        case 56: castleBQ = false; break;
        case 63: castleBK = false; break;
    }
}

void Board::makeMove(const Move& m) {
    const Piece moving = board[m.from];
    const Square captureSq = m.isEnPassant ? m.to + (turn == Color::White ? -8 : 8) : m.to;

    history.push_back({board[captureSq], castleWK, castleWQ, castleBK, castleBQ, enPassant, halfmoveClock, material, controlScore, hash});

    hash ^= castlingKey(*this);
    hash ^= enPassantKey(enPassant);
    hash ^= pieceKey(board[captureSq], captureSq);
    hash ^= pieceKey(moving, m.from);

    material -= signedValue(board[captureSq]);
    controlScore -= signedPst(board[captureSq], captureSq);
    board[captureSq] = Piece{};
    board[m.to] = moving;
    board[m.from] = Piece{};

    if (m.promotion != PieceType::None) {
        board[m.to].type = m.promotion;
        material += signedValue(board[m.to]) - signedValue(moving);
        controlScore += signedPst(board[m.to], m.to) - signedPst(moving, m.to);
    }

    hash ^= pieceKey(board[m.to], m.to);

    if (m.isCastle) {
        const Square rookFrom = castlingRookFrom(m.to);
        hash ^= pieceKey(board[rookFrom], rookFrom) ^ pieceKey(board[rookFrom], castlingRookTo(m.to));
        board[castlingRookTo(m.to)] = board[rookFrom];
        controlScore += signedPst(board[rookFrom], castlingRookTo(m.to)) - signedPst(board[rookFrom], rookFrom);
        board[rookFrom] = Piece{};
    }

    if (moving.type == PieceType::King) kingSquare[colorIndex(turn)] = m.to;

    controlScore -= signedPst(moving, m.from);
    controlScore += signedPst(moving, m.to);

    const bool isCapture = !history.back().captured.isEmpty();
    halfmoveClock = (moving.type == PieceType::Pawn || isCapture) ? 0 : halfmoveClock + 1;

    enPassant = NO_SQUARE;
    if (moving.type == PieceType::Pawn && (m.to - m.from == 16 || m.from - m.to == 16)) {
        enPassant = (m.from + m.to) / 2;
    }

    updateCastlingRights(m.from);
    updateCastlingRights(m.to);

    hash ^= castlingKey(*this);
    hash ^= enPassantKey(enPassant);
    hash ^= ZOBRIST.blackToMove;

    if (turn == Color::Black) fullMoveNumber++;
    turn = opposite(turn);
}

void Board::unmakeMove(const Move& m) {
    turn = opposite(turn);
    if (turn == Color::Black) fullMoveNumber--;

    const UndoInfo undo = history.back();
    history.pop_back();

    Piece moved = board[m.to];
    if (m.promotion != PieceType::None) moved.type = PieceType::Pawn;

    board[m.from] = moved;
    board[m.to] = Piece{};

    const Square captureSq = m.isEnPassant ? m.to + (turn == Color::White ? -8 : 8) : m.to;
    board[captureSq] = undo.captured;

    if (m.isCastle) {
        const Square rookTo = castlingRookTo(m.to);
        board[castlingRookFrom(m.to)] = board[rookTo];
        board[rookTo] = Piece{};
    }

    if (moved.type == PieceType::King) kingSquare[colorIndex(turn)] = m.from;

    castleWK = undo.castleWK;
    castleWQ = undo.castleWQ;
    castleBK = undo.castleBK;
    castleBQ = undo.castleBQ;
    enPassant = undo.enPassant;
    halfmoveClock = undo.halfmoveClock;
    material = undo.material;
    controlScore = undo.controlScore;
    hash = undo.hash;
}

bool Board::isSquareAttacked(Square sq, Color by) const {
    const int f = fileOf(sq);
    const int r = rankOf(sq);

    auto hasPiece = [&](int file, int rank, PieceType type) {
        if (!onBoard(file, rank)) return false;
        const Piece& p = board[makeSquare(file, rank)];
        return p.type == type && p.color == by;
    };

    const int pawnRank = (by == Color::White) ? r - 1 : r + 1;
    if (hasPiece(f - 1, pawnRank, PieceType::Pawn) || hasPiece(f + 1, pawnRank, PieceType::Pawn)) return true;

    for (const auto& o : KNIGHT_OFFSETS) {
        if (hasPiece(f + o[0], r + o[1], PieceType::Knight)) return true;
    }

    for (const auto& o : KING_OFFSETS) {
        if (hasPiece(f + o[0], r + o[1], PieceType::King)) return true;
    }

    auto slides = [&](const auto& dirs, PieceType slider) {
        for (const auto& d : dirs) {
            int file = f + d[0];
            int rank = r + d[1];
            while (onBoard(file, rank)) {
                const Piece& p = board[makeSquare(file, rank)];
                if (!p.isEmpty()) {
                    if (p.color == by && (p.type == slider || p.type == PieceType::Queen)) return true;
                    break;
                }
                file += d[0];
                rank += d[1];
            }
        }
        return false;
    };

    return slides(ROOK_DIRS, PieceType::Rook) || slides(BISHOP_DIRS, PieceType::Bishop);
}

bool Board::inCheck() const {
    return isSquareAttacked(kingSquare[colorIndex(turn)], opposite(turn));
}

bool Board::isRepetition() const{
    if(halfmoveClock < 4) return false;
    for(int i = 2; i <= history.size() && i <= halfmoveClock; i+=2){
        if(hash == history[history.size()-i].hash) return true;
    }
    return false;
}

void Board::print() const {
    for (int rank = 7; rank >= 0; rank--) {
        std::cout << rank + 1 << "  ";
        for (int file = 0; file < 8; file++) {
            std::cout << pieceToChar(board[makeSquare(file, rank)]) << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "\n   a b c d e f g h\n";
}
