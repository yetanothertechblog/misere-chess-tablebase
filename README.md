# Misère chess tablebase

Endgame tables for misère chess: normal rules, but the player who gets checkmated wins.

## Build and test

Needs CMake 3.20+ and a C++20 compiler.

```sh
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Layout

- `src/position.*`: builds and validates positions, and gives the values that need no search
- `third_party/chess/`: [chess-library](https://github.com/Disservin/chess-library) 0.9.13 (MIT), for move generation, check detection and FEN
