# Chess Engine & Position Analyzer

A chess engine written from scratch in C++20, with a Qt 6 graphical interface and support for the UCI protocol.

My goal with this project is to understand and implement myself the search algorithms used by chess engines: Negamax, alpha-beta pruning and the optimizations that build on them. I don't rely on any existing engine; Stockfish is only a reference for comparison.

## Features

- **Complete rules**: all legal moves, including castling, en passant and promotion; check, checkmate, stalemate, threefold repetition, the fifty-move rule and insufficient material.
- **Negamax search with alpha-beta pruning**, with mate detection (preferring the fastest mate) and repetition detection.
- **Incremental evaluation**: material and piece-square tables, updated on every move without scanning the board.
- **Zobrist hashing** to identify positions in constant time.
- **Contempt**: a penalty for draws by repetition, so the engine doesn't settle for a draw when it shouldn't.
- **Graphical interface** with drag and drop, legal move highlighting, move history in algebraic notation, FEN loading and copying, and games against the engine with either color.
- **UCI protocol**, to use the engine in other interfaces (Cute Chess, Arena, En Croissant) and play it against other engines.

## Project structure

```
ChessEngine/
├── include/
│   ├── engine/
│   │   ├── Types.h        Basic types, piece values and piece-square tables
│   │   ├── Board.h        Position state, FEN, making and unmaking moves
│   │   ├── MoveGen.h      Legal move generation
│   │   ├── Game.h         Full game: history, notation and game-end detection
│   │   ├── Search.h       Best move search
│   │   └── Zobrist.h      Position hashing
│   └── gui/               Main window and board widget (Qt)
├── src/
│   ├── engine/            Engine implementation
│   ├── gui/               Interface implementation
│   ├── uci/main.cpp       UCI executable
│   └── main.cpp           Console game
└── tests/
    └── perft_tests.cpp    Move generator and incremental state validation
```

The engine is built as a standalone library (`engine`) shared by the graphical interface, the UCI executable and the tests. The interface knows nothing about how the engine works internally: it only asks it for the best move.

## How it works

**Representation.** The board is an array of 64 squares. Besides the pieces, the position stores the side to move, castling rights, the en passant square and the move counters. To undo a move, each `makeMove` pushes onto a stack whatever can't be deduced from the move itself (captured piece, castling rights, etc.).

**Move generation.** I first generate the pseudo-legal moves for each piece and then discard those that leave the king in check. I validated it with **perft**, which counts every position reachable at a given depth and compares the result with known reference values.

**Search.** I use Negamax, a formulation of Minimax for zero-sum games that always evaluates from the point of view of the side to move. Alpha-beta pruning discards branches that cannot change the result; in my tests it reduces the number of explored nodes by a factor of 10 to 100 without changing the chosen move.

**Evaluation.** It adds up material (pawn 100, knight 320, bishop 330, rook 500, queen 900) and each piece's positional value according to its square. Both are updated incrementally in `makeMove`, so evaluating a position is instant.

## Building

You need a C++20 compiler, CMake 3.20 or later and, for the graphical interface, Qt 6. On Windows, with MSYS2 (UCRT64 terminal):

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base
```

Then, from the project folder:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

If CMake can't find Qt 6, it still builds the other executables and skips the graphical interface.

| Executable | Description |
|---|---|
| `chess_gui` | Graphical interface |
| `chess_uci` | Engine in UCI mode |
| `chess` | Console game (moves in `e2e4` format) |
| `perft_tests` | Validation tests |

## Tests

`perft_tests` checks the move generator on six reference positions, including the starting position (up to depth 5) and *Kiwipete* (up to depth 4), a position designed to include castling, en passant captures and promotions. All values match the published ones.

It also walks the move tree of those positions and checks, at every node, that the material, the positional score and the hash computed incrementally match the ones computed from scratch.

## Strength testing

I measure each improvement by playing the new version against the previous one with `cutechess-cli`, using an opening book so that each game starts from a different position and each opening is played with both colors.

| Match | Games | Result | Estimated difference |
|---|---|---|---|
| v2 (alpha-beta, piece-square tables, contempt) vs v1.2 | 30 | +28 −1 =1 | ≈ +500 Elo |

## Roadmap

- [ ] Move ordering (captures first, MVV-LVA)
- [ ] Quiescence search, to remove the horizon effect
- [ ] Iterative deepening and time management
- [ ] Transposition table
- [ ] Tapered evaluation, passed pawns and king safety
- [ ] Bitboards
- [ ] Lichess bot

## Technologies

C++20 · Qt 6 · CMake · Git