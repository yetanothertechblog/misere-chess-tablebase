#pragma once

#include <chess.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace tb {

struct PlacedPiece {
  chess::Piece piece;
  chess::Square square;
};

// Result for the side to move. Unknown means "not solved yet".
enum class Value : std::uint8_t { Unknown, Invalid, Win, Loss, Draw };

// Builds a board, or returns nullopt if the position is impossible: two pieces
// on one square, not exactly one king each, a pawn on rank 1 or 8, or the side
// that just moved left in check. Boards have no castling or en passant rights.
[[nodiscard]] std::optional<chess::Board>
make_board(std::span<const PlacedPiece> pieces, chess::Color side_to_move);

// Value that needs no search, under misère rules: checkmated = Win, stalemated
// = Draw. Anything else is Unknown.
[[nodiscard]] Value terminal_value(const chess::Board &board);

// First pass of the solver for one position.
[[nodiscard]] Value initial_value(std::span<const PlacedPiece> pieces,
                                  chess::Color side_to_move);

// Number of legal moves that give checkmate. The board is left unchanged.
[[nodiscard]] int count_mating_moves(chess::Board &board);

// Terminal value, or Loss if every legal move gives checkmate. The board is
// left unchanged.
[[nodiscard]] Value value_after_one_round(chess::Board &board);

} // namespace tb
