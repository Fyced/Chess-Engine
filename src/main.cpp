#include <iostream>
#include <string>
#include "engine/Game.h"

int main() {
    Game game;
    std::string input;

    std::cout << "Commands: <move> (e2e4, e7e8q), moves, undo, fen, quit\n\n";

    while (true) {
        game.board().print();

        const GameStatus status = game.status();
        if (status != GameStatus::Ongoing) {
            std::cout << '\n' << statusToString(status);
            if (status == GameStatus::Checkmate) {
                std::cout << " - " << (game.board().turn == Color::White ? "Black" : "White") << " wins";
            }
            std::cout << '\n';
            break;
        }

        if (game.board().inCheck()) std::cout << "\nCheck!";
        std::cout << '\n' << (game.board().turn == Color::White ? "White" : "Black") << " to move: ";

        if (!std::getline(std::cin, input) || input == "quit") break;

        if (input == "undo") {
            if (!game.undo()) std::cout << "Nothing to undo\n";
        } else if (input == "moves") {
            for (const Move& m : game.legalMoves()) std::cout << moveToString(m) << ' ';
            std::cout << '\n';
        } else if (input == "fen") {
            std::cout << game.board().toFEN() << '\n';
        } else if (!game.play(input)) {
            std::cout << "Illegal move: " << input << '\n';
        }
        std::cout << '\n';
    }
    return 0;
}
