#include <iostream>
#include <sstream>
#include <string>
#include "engine/Game.h"
#include "engine/Search.h"

constexpr int DEPTH = 4;

namespace {

void setPosition(Game& game, std::istringstream& input) {
    std::string token;
    input >> token;

    if (token == "startpos") {
        game.reset(START_FEN);
        input >> token;
    } else if (token == "fen") {
        std::string fen;
        while (input >> token && token != "moves") {
            fen += (fen.empty() ? "" : " ") + token;
        }
        game.reset(fen);
    }

    if (token != "moves") return;
    while (input >> token) {
        if (!game.play(token)) {
            std::cout << "info string illegal move " << token << std::endl;
            return;
        }
    }
}

void search(Game& game) {
    Board board = game.board();
    if (game.legalMoves().empty()) {
        std::cout << "bestmove 0000" << std::endl;
        return;
    }

    const Node result = findBestMove(board, DEPTH-1);
    std::cout << "info score cp " << result.score << std::endl;
    std::cout << "bestmove " << moveToString(result.move) << std::endl;
}

}

int main() {
    std::ios::sync_with_stdio(false);
    Game game;
    std::string line;

    while (std::getline(std::cin, line)) {
        std::istringstream input(line);
        std::string command;
        input >> command;

        if (command == "uci") {
            std::cout << "id name ChessEngine\n";
            std::cout << "uciok" << std::endl;
        } else if (command == "isready") {
            std::cout << "readyok" << std::endl;
        } else if (command == "ucinewgame") {
            game.reset(START_FEN);
        } else if (command == "position") {
            setPosition(game, input);
        } else if (command == "go") {
            search(game);
        } else if (command == "d") {
            game.board().print();
            std::cout << "Fen: " << game.board().toFEN() << std::endl;
        } else if (command == "quit") {
            break;
        }
    }
    return 0;
}
