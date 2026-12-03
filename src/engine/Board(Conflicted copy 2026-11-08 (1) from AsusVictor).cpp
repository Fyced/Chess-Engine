#include "engine/Board.h"
#include <iostream>

constexpr int NUM_SQUARES = 64;

Board::Board(){
    loadFEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

Board:: Board(const string& fen){
    loadFEN(fen);
}

Piece charToPiece(const char& c){
    Piece res;
    switch(c){
        case 'r': res.type = PieceType::Rook;
                    break;
        case 'n': res.type = PieceType::Knight;
                    break;
        case 'b': res.type = PieceType::Bishop;
                    break;
        case 'q': res.type = PieceType::Queen;
                    break;
        case 'k': res.type = PieceType::King;
                    break;
        case 'p': res.type = PieceType::Pawn;
                    break;
        default: res.type = PieceType::None;
    }
    if(c-'A' < 0) res.color = Color::Black;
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

Color charToColor(const char& c){
    if(c == 'w') return Color::White;
    return Color::Black;
}

void Board::loadFEN(const std::string& fen){
    int j = NUM_SQUARES;
    int blank = 0;
    for(int i = 0; i < fen.length(); i++){
        if(j <= 63){
            if(fen[i] -'0' <= 9 && fen[i] -'0' >= 0){
                for(int e = 0; e < 8; e++) board[j+e] = Piece{};
                j+= 7;
            }else{
                board[j] = charToPiece(fen[i]);
            }
        }else if(blank == 1 && fen[i] != ' '){
            turn = charToColor(fen[i]);
        }else if(blank == 2 && fen[i] != ' '){
            switch(fen[i]){
                case 'K': castleWK = true;
                            break;
                case 'Q': castleWQ = true;
                            break;
                case 'k': castleBK = true;
                            break;
                case 'q': castleBQ = true;
                            break;
            }
        }else if(blank == 3 && fen[i]!=' '){
            if(fen[i] != '-') enPassant = fen[i]-'0';
        }else if(blank == 4 && fen[i]!=' '){
            halfmoveClock = fen[i]-'0';
        }else if(blank == 5 && fen[i]!=' '){
            fullMoveNumber = fen[i]-'0';
        }else{
            blank++;
        }
       
    }
}

void Board::print() const{
    for(int i = NUM_SQUARES-1; i >= 0; i--){
        std::cout << pieceToChar(board[i]) << " ";
        if(i%8==0) std::cout << "\n";
    }
}