#pragma once

#include "material.hpp"

#include <chess.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace tb {

// An index is the side to move (0 = white) followed by each piece's square
// (a1 = 0 ... h8 = 63), 6 bits per square, in the order Material lists them.
//
// No symmetry is used yet, so mirrored positions have separate entries. Two
// identical pieces can also be listed in either order, which gives the same
// position two entries; index_of always returns the lower one.

[[nodiscard]] constexpr std::uint64_t table_size(std::size_t piece_count) {
  return std::uint64_t{2} << (6 * piece_count);
}

[[nodiscard]] constexpr std::uint64_t to_index(int side,
                                               std::span<const int> squares) {
  auto index = static_cast<std::uint64_t>(side);
  for (const int square : squares)
    index = index << 6 | static_cast<std::uint64_t>(square);
  return index;
}

// Fills in the squares and returns the side to move.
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
