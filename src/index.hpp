#pragma once

#include "material.hpp"

#include <chess.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace tb {

// base 64 repr -> 0 to 63 squares. (6 bits)
// (row, col)  ->   row * width + col (a1 = 0 b1 = 1 etc)
// For example KQvK, white to move -> 0 <Whitekingpos> <WhiteQueenPos>
// <BlackKingPos>
//
// Symmetry: rotating or mirroring the board doesn't change the result, so all
// 8 versions share one entry. The white king picks the version: the board is
// flipped until that king is in the a1-d1-d4 triangle (10 squares, not 64).
// Pawns have a direction, so with pawns only left and right can be swapped, and
// the white king ends up on files a to d (32 squares).
//
// Some positions could still be written in two ways: when the white king is on
// the a1-d4 diagonal, or when two pieces are identical. The lower index is
// used, and the other entry stays unused.

[[nodiscard]] constexpr int file_of(int square) { return square & 7; }
[[nodiscard]] constexpr int rank_of(int square) { return square >> 3; }

[[nodiscard]] constexpr int flip_files(int square) { return square ^ 7; }
[[nodiscard]] constexpr int flip_ranks(int square) { return square ^ 56; }
// Swaps file and rank, so b3 becomes c2.
[[nodiscard]] constexpr int flip_diagonal(int square) {
  return file_of(square) * 8 + rank_of(square);
}

// a1 b1 c1 d1, b2 c2 d2, c3 d3, d4
inline constexpr std::array<int, 10> kTriangle{0,  1,  2,  3,  9,
                                               10, 11, 18, 19, 27};

// Squares the white king can be on after flipping.
[[nodiscard]] constexpr int king_square_count(bool has_pawns) {
  return has_pawns ? 32 : static_cast<int>(kTriangle.size());
}

[[nodiscard]] constexpr std::uint64_t table_size(std::size_t piece_count,
                                                 bool has_pawns) {
  const auto kings = static_cast<std::uint64_t>(king_square_count(has_pawns));
  return 2 * kings << (6 * (piece_count - 1));
}

[[nodiscard]] std::uint64_t table_size(const Material &material);

// input is 0/1 for the side, square 1, square 2, etc (depending on tablebase
// KQvK for example would have (K, Q, k)) in the squares span converting to a
// number. The first square is the white king, already flipped into place.
[[nodiscard]] constexpr std::uint64_t
to_index(int side, std::span<const int> squares, bool has_pawns) {
  const int king = squares[0];
  int king_index = rank_of(king) * 4 + file_of(king);
  if (!has_pawns)
    king_index = static_cast<int>(std::ranges::find(kTriangle, king) -
                                  kTriangle.begin());

  auto index = static_cast<std::uint64_t>(side * king_square_count(has_pawns) +
                                          king_index);
  for (const int square : squares.subspan(1))
    index = index << 6 | static_cast<std::uint64_t>(square);
  return index;
}

// Fills in the squares and returns the side to move.
// reverse operation of what is done before number to <list> and side
constexpr int from_index(std::uint64_t index, std::span<int> squares,
                         bool has_pawns) {
  for (std::size_t i = squares.size(); i-- > 1;) {
    squares[i] = static_cast<int>(index & 63);
    index >>= 6;
  }
  const int kings = king_square_count(has_pawns);
  const int king_index = static_cast<int>(index) % kings;
  squares[0] = has_pawns ? king_index / 4 * 8 + king_index % 4
                         : kTriangle[static_cast<std::size_t>(king_index)];
  return static_cast<int>(index) / kings;
}

// The board must contain exactly the pieces in `material`. Every rotated or
// mirrored version of a position gives the same index.
[[nodiscard]] std::uint64_t index_of(const chess::Board &board,
                                     const Material &material);

// Returns nullopt if the entry is unused: an impossible position, or one that
// is stored under a lower index.
[[nodiscard]] std::optional<chess::Board> board_at(std::uint64_t index,
                                                   const Material &material);

} // namespace tb
