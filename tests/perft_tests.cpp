#include <chrono>
#include <iostream>
#include <string>
#include <vector>
#include "engine/Board.h"
#include "engine/MoveGen.h"
#include "engine/Zobrist.h"

long long perft(Board& board, int depth) {
    if (depth == 0) return 1;

    const std::vector<Move> moves = generateLegalMoves(board);
    if (depth == 1) return static_cast<long long>(moves.size());

    long long count = 0;
    for (const Move& m : moves) {
        board.makeMove(m);
        count += perft(board, depth - 1);
        board.unmakeMove(m);
    }
    return count;
}

void perftDivide(Board& board, int depth) {
    long long total = 0;
    for (const Move& m : generateLegalMoves(board)) {
        board.makeMove(m);
        const long long count = perft(board, depth - 1);
        board.unmakeMove(m);
        std::cout << moveToString(m) << ": " << count << '\n';
        total += count;
    }
    std::cout << "Total: " << total << '\n';
}

struct PerftCase {
    std::string name;
    std::string fen;
    std::vector<long long> expected;
};

int computeMaterial(const Board& board) {
    int total = 0;
    for (Square sq = 0; sq < NUM_SQUARES; sq++) total += signedValue(board.board[sq]);
    return total;
}

int computeControlScore(const Board& board) {
    int total = 0;
    for (Square sq = 0; sq < NUM_SQUARES; sq++) total += signedPst(board.board[sq], sq);
    return total;
}

bool isConsistent(const Board& board) {
    const int material = computeMaterial(board);
    const int control = computeControlScore(board);
    const uint64_t hash = computeHash(board);

    if (board.material == material && board.controlScore == control && board.hash == hash) return true;

    std::cout << "  Mismatch in " << board.toFEN() << '\n';
    if (board.material != material)
        std::cout << "    material: incremental " << board.material << ", recomputed " << material << '\n';
    if (board.controlScore != control)
        std::cout << "    controlScore: incremental " << board.controlScore << ", recomputed " << control << '\n';
    if (board.hash != hash)
        std::cout << "    hash: incremental " << board.hash << ", recomputed " << hash << '\n';
    return false;
}

bool checkIncremental(Board& board, int depth) {
    if (!isConsistent(board)) return false;
    if (depth == 0) return true;

    for (const Move& m : generateLegalMoves(board)) {
        board.makeMove(m);
        const bool ok = checkIncremental(board, depth - 1);
        board.unmakeMove(m);

        if (!ok) {
            std::cout << "  after " << moveToString(m) << '\n';
            return false;
        }
        if (!isConsistent(board)) {
            std::cout << "  after undoing " << moveToString(m) << '\n';
            return false;
        }
    }
    return true;
}

int main() {
    const std::vector<PerftCase> cases = {
        {"Start position", START_FEN,
         {20, 400, 8902, 197281, 4865609}},
        {"Kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
         {48, 2039, 97862, 4085603}},
        {"Position 3", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
         {14, 191, 2812, 43238, 674624}},
        {"Position 4", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
         {6, 264, 9467, 422333}},
        {"Position 5", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
         {44, 1486, 62379, 2103487}},
        {"Position 6", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
         {46, 2079, 89890, 3894594}},
    };

    int failures = 0;
    const auto start = std::chrono::steady_clock::now();

    for (const PerftCase& c : cases) {
        Board board(c.fen);
        std::cout << c.name << '\n';

        for (size_t i = 0; i < c.expected.size(); i++) {
            const int depth = static_cast<int>(i) + 1;
            const long long result = perft(board, depth);
            const bool ok = (result == c.expected[i]);
            if (!ok) failures++;

            std::cout << "  depth " << depth << ": " << result
                      << (ok ? "  OK" : "  FAIL (expected " + std::to_string(c.expected[i]) + ")") << '\n';
        }
    }

    std::cout << "\nIncremental state consistency\n";
    for (const PerftCase& c : cases) {
        Board board(c.fen);
        const bool ok = checkIncremental(board, 3);
        if (!ok) failures++;
        std::cout << "  " << c.name << (ok ? ": OK" : ": FAIL") << '\n';
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();

    std::cout << '\n' << (failures == 0 ? "All tests passed" : std::to_string(failures) + " test(s) failed")
              << " in " << elapsed << " ms\n";
    return failures == 0 ? 0 : 1;
}
