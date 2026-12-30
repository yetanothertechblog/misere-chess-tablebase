# Misère chess tablebase

Endgame tables for misère chess: normal rules, but the player who gets checkmated wins.

## Build and test

Needs CMake 3.20+ and a C++20 compiler.

```sh
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Solve a table

```sh
./build/solve KQvKR            # misère rules
./build/solve KQvK --normal    # normal chess, for checking the solver
```

Rotated and mirrored positions share one entry, so the totals count each of them
once. Entries assume that castling and en passant are not possible in that
position. En passant on later moves is taken into account.

Solved tables are saved in `tables/`, in the folder you run it from, and reused
next time. Delete that folder to solve everything again.

## Layout

- `src/position.*`: builds and validates positions, and gives the values that need no search
- `src/material.*`: reads table names such as `KQvKR`
- `src/index.*`: converts between a position and its entry number in a table
- `src/solver.*`: solves a table round by round
- `src/storage.*`: saves tables to files and loads them
- `apps/solve.cpp`: command-line program that solves a table and prints the totals
- `third_party/chess/`: [chess-library](https://github.com/Disservin/chess-library) 0.9.13 (MIT), for move generation, check detection and FEN
