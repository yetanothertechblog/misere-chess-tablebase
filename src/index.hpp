#pragma once

#include "material.hpp"

#include <chess.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace tb {

// base 64 repr -> 0 to 63 squares. (6 bits)
// (row, col)  ->   row * width + col (a1 = 0 b1 = 1 etc)
// For example KQvK, white to move -> 0 <Whitekingpos> <WhiteQueenPos>
// <BlackKingPos>
// 3 * 6 = 18 bits, plus 1 for the side to move
// No symmetry is used yet, so mirrored positions have separate entries. Two
// identical pieces can also be listed in either order, which gives the same
// position two entries; index_of always returns the lower one.

[[nodiscard]] constexpr std::uint64_t table_size(std::size_t piece_count) {
  return std::uint64_t{2} << (6 * piece_count);
}

[[nodiscard]] constexpr std::uint64_t to_index(int side,
                                               std::span<const int> squares) {
  // input is 0/1 for the side, square 1, square 2, etc (depending on tablebase
  // KQvK for example would have (K, Q, k)) in the squares span converting to a
  // number
  auto index = static_cast<std::uint64_t>(side);
  for (const int square : squares)
    index = index << 6 | static_cast<std::uint64_t>(square);
  return index;
}

// Fills in the squares and returns the side to move.
// reverse operation of what is done before number to <list> and side
constexpr int from_index(std::uint64_t index, std::span<int> squares) {
  for (std::size_t i = squares.size(); i-- > 0;) {
    squares[i] = static_cast<int>(index & 63);
    index >>= 6;
  }
  return static_cast<int>(index);
}

// The board must contain exactly the pieces in `material`.
[[nodiscard]] std::uint64_t index_of(const chess::Board &board,
                                     const Material &material);

// Returns nullopt if the entry is an impossible position.
[[nodiscard]] std::optional<chess::Board> board_at(std::uint64_t index,
                                                   const Material &material);

} // namespace tb
