#include "position.hpp"

#include <array>
#include <chess.hpp>
#include <string>

namespace tb {
namespace {

using Squares = std::array<chess::Piece, 64>;

std::string to_fen(const Squares &squares, chess::Color side_to_move) {
  std::string fen;
  for (int rank = 7; rank >= 0; --rank) {
    int empty = 0;
    for (int file = 0; file < 8; ++file) {
      const chess::Piece piece =
          squares[static_cast<std::size_t>(rank * 8 + file)];
      if (piece == chess::Piece::NONE) {
        ++empty;
        continue;
      }
      if (empty > 0)
        fen += std::to_string(empty);
      empty = 0;
      fen += static_cast<std::string>(piece);
    }
    if (empty > 0)
      fen += std::to_string(empty);
    if (rank > 0)
      fen += '/';
  }
  fen += side_to_move == chess::Color::WHITE ? " w - - 0 1" : " b - - 0 1";
  return fen;
}

} // namespace

std::optional<chess::Board> make_board(std::span<const PlacedPiece> pieces,
                                       chess::Color side_to_move) {
  Squares squares;
  squares.fill(chess::Piece::NONE);
  int white_kings = 0;
  int black_kings = 0;

  for (const auto &[piece, square] : pieces) {
    auto &target = squares[static_cast<std::size_t>(square.index())];
    if (target != chess::Piece::NONE)
      return std::nullopt;

    // no pawns on 1st and 8th rank
    const auto rank = square.rank();
    if (piece.type() == chess::PieceType::PAWN &&
        (rank == chess::Rank::RANK_1 || rank == chess::Rank::RANK_8)) {
      return std::nullopt;
    }

    // only 1 king of each color
    white_kings += piece == chess::Piece::WHITEKING;
    black_kings += piece == chess::Piece::BLACKKING;
    target = piece;
  }
  if (white_kings != 1 || black_kings != 1)
    return std::nullopt;

  chess::Board board(to_fen(squares, side_to_move));
  // opposite sides king should not be in check
  if (board.isAttacked(board.kingSq(~side_to_move), side_to_move))
    return std::nullopt;
  return board;
}

Value terminal_value(const chess::Board &board) {
  if (chess::movegen::anylegalmoves(board))
    return Value::Unknown;
  return board.inCheck() ? Value::Win : Value::Draw;
}

Value initial_value(std::span<const PlacedPiece> pieces,
                    chess::Color side_to_move) {
  const auto board = make_board(pieces, side_to_move);
  return board ? terminal_value(*board) : Value::Invalid;
}

int count_mating_moves(chess::Board &board) {
  chess::Movelist moves;
  chess::movegen::legalmoves(moves, board);

  int count = 0;
  for (const auto &move : moves) {
    board.makeMove(move);
    // The value is for the opponent, who wins by being mated.
    if (terminal_value(board) == Value::Win)
      ++count;
    board.unmakeMove(move);
  }
  return count;
}

Value value_after_one_round(chess::Board &board) {
  // Also covers positions with no legal moves, which are never a Loss.
  const Value terminal = terminal_value(board);
  if (terminal != Value::Unknown)
    return terminal;

  chess::Movelist moves;
  chess::movegen::legalmoves(moves, board);
  for (const auto &move : moves) {
    // A move that isn't check can't be mate, and one safe move is enough.
    if (board.givesCheck(move) == chess::CheckType::NO_CHECK)
      return Value::Unknown;

    board.makeMove(move);
    const bool is_mate = terminal_value(board) == Value::Win;
    board.unmakeMove(move);
    if (!is_mate)
      return Value::Unknown;
  }
  return Value::Loss;
}

} // namespace tb
