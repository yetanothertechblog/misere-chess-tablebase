#include "solver.hpp"

#include "index.hpp"

#include <stdexcept>

namespace tb {

// first pass -> check all positions and label terminal/invalid positions
Table first_pass(const Material &material) {
  Table table(table_size(material.size()));
  for (std::uint64_t i = 0; i < table.size(); ++i) {
    const auto board = board_at(i, material);
    table[i].value = board ? terminal_value(*board) : Value::Invalid;
  }
  return table;
}

namespace {

Result resolve(chess::Board &board, const Table &table,
               const Material &material, int distance) {
  chess::Movelist moves;
  chess::movegen::legalmoves(moves, board);

  // For all legal moves ->
  // Check if one of the children is a loss = this is a win
  // If all of the children are wins -> this is a loss
  // only update unknown nodes ofc
  // distance is how "far" from a terminal node. We make sure to use children
  // with lower distance

  bool all_known_wins = true;
  for (const auto &move : moves) {
    const bool is_capture = board.isCapture(move);
    board.makeMove(move);
    // With 3 pieces, any capture leaves only the kings, which is always a draw.
    const Result child =
        is_capture ? Result{Value::Draw, 0} : table[index_of(board, material)];
    board.unmakeMove(move);

    // only use solutions from earlier rounds, distance is incremented each
    // round
    const bool ready = child.distance < distance;
    // any one of the children is a loss = this position is a win
    if (ready && child.value == Value::Loss)
      return {Value::Win, static_cast<std::uint16_t>(distance)};
    if (!ready || child.value != Value::Win)
      all_known_wins = false;
  }
  // if ALL children are Wins, this is a Loss
  if (all_known_wins)
    return {Value::Loss, static_cast<std::uint16_t>(distance)};
  return {};
}

} // namespace

// if no changes, then we are ok to consider the unknown positions drawn
bool solve_round(Table &table, const Material &material, int distance) {
  bool changed = false;
  for (std::uint64_t i = 0; i < table.size(); ++i) {
    if (table[i].value != Value::Unknown)
      continue;
    auto board = board_at(i, material).value();
    table[i] = resolve(board, table, material, distance);
    changed |= table[i].value != Value::Unknown;
  }
  return changed;
}

Table solve(const Material &material) {
  if (material.size() > 3)
    throw std::invalid_argument("more than 3 pieces are not supported yet");
  for (const auto &piece : material)
    if (piece.type() == chess::PieceType::PAWN)
      throw std::invalid_argument("pawns are not supported yet");

  Table table = first_pass(material);
  int distance = 1;
  while (solve_round(table, material, distance))
    ++distance;

  for (auto &entry : table)
    if (entry.value == Value::Unknown)
      entry.value = Value::Draw;
  return table;
}

} // namespace tb
