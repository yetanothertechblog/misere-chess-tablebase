#include "solver.hpp"

#include "index.hpp"
#include "storage.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace tb {

// first pass -> check all positions and label terminal/invalid positions
Table first_pass(const Material &material, Rules rules) {
  Table table(table_size(material));
  for (std::uint64_t i = 0; i < table.size(); ++i) {
    const auto board = board_at(i, material);
    auto value = board ? terminal_value(*board) : Value::Invalid;
    // terminal_value uses misère rules, where the checkmated side wins.
    if (rules == Rules::Normal && value == Value::Win)
      value = Value::Loss;
    table[i].value = value;
  }
  return table;
}

namespace {

// Result of a position reached by a capture or promotion.
Result look_up(const chess::Board &board, const Tables &solved) {
  // Two bare kings can never give mate.
  if (board.occ().count() == 2)
    return {Value::Draw, 0};
  const auto material = material_of(board);
  return solved.at(material_name(material))[index_of(board, material)];
}

// How good a value is for the side to move. Unknown beats Draw and Loss,
// because it may still turn out to be a Win.
int rank(Value value) {
  switch (value) {
  case Value::Win:
    return 3;
  case Value::Unknown:
    return 2;
  case Value::Draw:
    return 1;
  default:
    return 0;
  }
}

// The one the side to move would pick: win sooner, or lose later.
Result better(const Result &a, const Result &b) {
  if (a.value != b.value)
    return rank(a.value) > rank(b.value) ? a : b;
  const bool a_is_shorter = a.distance < b.distance;
  return a_is_shorter == (a.value == Value::Win) ? a : b;
}

// Tables assume that en passant is never possible. If it is possible here, the
// side to move has an extra option, so the stored result may be too low.
Result with_en_passant(chess::Board &board, const Result &stored,
                       const Tables &solved) {
  chess::Movelist moves;
  chess::movegen::legalmoves(moves, board);
  // The library also flags en passant when the capture isn't legal, for example
  // because the pawn is pinned. So look for the actual move.
  const auto count =
      std::ranges::count(moves, chess::Move::ENPASSANT, &chess::Move::typeOf);
  if (count == 0)
    return stored;

  // If there is no other move, the table has a checkmate or stalemate here,
  // which is wrong. Start from the worst result instead.
  Result best = count == moves.size() ? Result{Value::Loss, 0} : stored;
  for (const auto &move : moves) {
    if (move.typeOf() != chess::Move::ENPASSANT)
      continue;
    board.makeMove(move);
    // This is a capture, so it leads to a finished table.
    const Result reply = look_up(board, solved);
    board.unmakeMove(move);

    const auto distance = static_cast<std::uint16_t>(reply.distance + 1);
    if (reply.value == Value::Loss)
      best = better(best, {Value::Win, distance});
    else if (reply.value == Value::Win)
      best = better(best, {Value::Loss, distance});
    else
      best = better(best, {Value::Draw, 0});
  }
  return best;
}

Result resolve(chess::Board &board, const Table &table,
               const Material &material, const Tables &solved, int distance) {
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
    // Both change the pieces on the board, so they lead to another table.
    const bool leaves_table =
        board.isCapture(move) || move.typeOf() == chess::Move::PROMOTION;
    board.makeMove(move);
    Result child = leaves_table ? look_up(board, solved)
                                : table[index_of(board, material)];
    // Only set after a double push.
    if (board.enpassantSq() != chess::Square::NO_SQ)
      child = with_en_passant(board, child, solved);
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
bool solve_round(Table &table, const Material &material, const Tables &solved,
                 int distance) {
  bool changed = false;
  for (std::uint64_t i = 0; i < table.size(); ++i) {
    if (table[i].value != Value::Unknown)
      continue;
    auto board = board_at(i, material).value();
    table[i] = resolve(board, table, material, solved, distance);
    changed |= table[i].value != Value::Unknown;
  }
  return changed;
}

std::vector<Material> dependencies(const Material &material) {
  std::vector<Material> result;
  const auto add = [&](const Material &next) {
    if (next.size() == 2)
      return; // only kings left
    // Going through the name puts a promoted piece in its standard place.
    auto ordered = parse_material(material_name(next)).value();
    if (std::ranges::find(result, ordered) == result.end())
      result.push_back(std::move(ordered));
  };
  const auto without = [](Material pieces, std::size_t index) {
    pieces.erase(pieces.begin() + static_cast<std::ptrdiff_t>(index));
    return pieces;
  };

  for (std::size_t i = 0; i < material.size(); ++i) {
    const auto piece = material[i];
    if (piece.type() == chess::PieceType::KING)
      continue;
    add(without(material, i)); // this piece is captured
    if (piece.type() != chess::PieceType::PAWN)
      continue;

    for (const chess::PieceType type :
         {chess::PieceType::QUEEN, chess::PieceType::ROOK,
          chess::PieceType::BISHOP, chess::PieceType::KNIGHT}) {
      auto promoted = material;
      promoted[i] = chess::Piece(type, piece.color());
      add(promoted);
      // The pawn can also promote while capturing. The captured piece is on the
      // last rank, so it can't be a pawn.
      for (std::size_t j = 0; j < material.size(); ++j)
        if (material[j].color() != piece.color() &&
            material[j].type() != chess::PieceType::KING &&
            material[j].type() != chess::PieceType::PAWN)
          add(without(promoted, j));
    }
  }
  return result;
}

std::vector<Material> solve_order(const Material &material) {
  std::vector<Material> order{material};
  for (std::size_t i = 0; i < order.size(); ++i)
    for (auto &next : dependencies(order[i]))
      if (std::ranges::find(order, next) == order.end())
        order.push_back(std::move(next));

  // A capture leaves fewer pieces. A promotion leaves as many pieces but fewer
  // pawns. So every table comes after the ones it depends on.
  std::ranges::reverse(order);
  std::ranges::stable_sort(order, {}, [](const Material &pieces) {
    const auto pawns = std::ranges::count_if(pieces, [](chess::Piece piece) {
      return piece.type() == chess::PieceType::PAWN;
    });
    return std::pair(pieces.size(), pawns);
  });
  return order;
}

Table solve_table(const Material &material, const Tables &solved, Rules rules) {
  const auto has = [&](chess::Piece piece) {
    return std::ranges::find(material, piece) != material.end();
  };
  const bool en_passant =
      has(chess::Piece::WHITEPAWN) && has(chess::Piece::BLACKPAWN);

  int longest_child = 0;
  for (const auto &child : dependencies(material)) {
    const auto name = material_name(child);
    // Not an assert, because release builds remove those.
    if (!solved.contains(name))
      throw std::logic_error(material_name(material) + " needs " + name +
                             " to be solved first");
    for (const auto &entry : solved.at(name))
      longest_child = std::max<int>(longest_child, entry.distance);
  }

  Table table = first_pass(material, rules);
  // A child at distance d is first used in round d + 1, so a round without
  // changes doesn't mean we are done until all children have been used. After
  // an en passant capture it is one move further away.
  const int last_child_round = longest_child + (en_passant ? 2 : 1);
  bool changed = true;
  for (int distance = 1; changed || distance <= last_child_round; ++distance)
    changed = solve_round(table, material, solved, distance);

  for (auto &entry : table)
    if (entry.value == Value::Unknown)
      entry.value = Value::Draw;
  return table;
}

const Table &solve(const Material &material, Tables &solved, Rules rules,
                   const std::filesystem::path &directory) {
  const auto load = [&](const Material &wanted) {
    if (directory.empty())
      return false;
    auto table = load_table(directory, wanted, rules);
    if (table)
      solved.emplace(material_name(wanted), std::move(*table));
    return table.has_value();
  };

  // If this table is already saved, the smaller ones aren't needed.
  const auto target = material_name(material);
  if (solved.contains(target) || load(material))
    return solved.at(target);

  for (const auto &next : solve_order(material)) {
    const auto name = material_name(next);
    if (solved.contains(name) || load(next))
      continue;
    const auto &table =
        solved.emplace(name, solve_table(next, solved, rules)).first->second;
    if (!directory.empty())
      save_table(directory, next, rules, table);
  }
  return solved.at(target);
}

} // namespace tb
