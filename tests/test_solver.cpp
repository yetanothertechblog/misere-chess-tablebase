#include "check.hpp"
#include "index.hpp"
#include "material.hpp"
#include "solver.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

using tb::Result;
using tb::Table;
using tb::Value;

auto count(const Table &table, Value value) {
  return std::ranges::count(table, value, &Result::value);
}

void test_first_pass() {
  const auto table = tb::first_pass(tb::parse_material("KQvK").value());
  check(count(table, Value::Invalid) == 35'783, "KQvK: invalid");
  check(count(table, Value::Win) == 46, "KQvK: checkmates");
  check(count(table, Value::Draw) == 109, "KQvK: stalemates");
  check(count(table, Value::Unknown) == 45'982, "KQvK: still to solve");
  check(count(table, Value::Loss) == 0, "KQvK: no losses before round 1");
}

void test_kings_only() {
  tb::Tables solved;
  const auto &table = tb::solve(tb::parse_material("KvK").value(), solved);
  check(count(table, Value::Draw) == 924, "KvK: every position is a draw");
  check(count(table, Value::Invalid) == 356, "KvK: invalid");
}

// KvK has no real wins, so plant one and watch it spread:
//   White, on h8 with Black on f7, can only play Kh7. Call that a win for
//   Black. Round 1: White is lost there. Round 2: Black wins from any square
//   that can reach f7.
void test_results_spread() {
  const auto material = tb::parse_material("KvK").value();
  const auto at = [&](std::string_view fen) {
    return tb::index_of(chess::Board(fen), material);
  };
  auto table = tb::first_pass(material);
  table[at("8/5k1K/8/8/8/8/8/8 b - - 0 1")] = {Value::Win, 0};

  check(tb::solve_round(table, material, {}, 1), "round 1 changes something");
  check(table[at("7K/5k2/8/8/8/8/8/8 w - - 0 1")] == Result{Value::Loss, 1},
        "only move leads to a win for the opponent: loss in 1");
  check(count(table, Value::Loss) == 1 && count(table, Value::Win) == 1,
        "round 1 ignores results from the same round");

  check(tb::solve_round(table, material, {}, 2), "round 2 changes something");
  for (const auto fen :
       {"4k2K/8/8/8/8/8/8/8 b - - 0 1", "5k1K/8/8/8/8/8/8/8 b - - 0 1",
        "7K/4k3/8/8/8/8/8/8 b - - 0 1", "7K/8/4k3/8/8/8/8/8 b - - 0 1",
        "7K/8/5k2/8/8/8/8/8 b - - 0 1", "7K/8/6k1/8/8/8/8/8 b - - 0 1"})
    check(table[at(fen)] == Result{Value::Win, 2}, fen);
  check(count(table, Value::Win) == 7, "round 2 finds exactly those wins");
}

void test_three_pieces() {
  // Misère has no forced wins here, only positions that are already checkmate.
  tb::Tables solved;
  const auto &table = tb::solve(tb::parse_material("KQvK").value(), solved);
  check(count(table, Value::Win) == 46, "KQvK: only checkmates are won");
  check(count(table, Value::Loss) == 0, "KQvK: no losses");
  check(count(table, Value::Draw) == 46'091, "KQvK: the rest are draws");
}

void test_solve_order() {
  const auto names = [](std::string_view name) {
    std::string result;
    for (const auto &material :
         tb::solve_order(tb::parse_material(name).value()))
      result += tb::material_name(material) + ' ';
    return result;
  };
  check(names("KQvK") == "KQvK ", "order: KQvK needs nothing else");
  check(names("KQvKR") == "KQvK KvKR KQvKR ", "order: KQvKR");
  check(names("KQQvK") == "KQvK KQQvK ", "order: identical pieces");
  check(names("KQRvKB") == "KQvK KRvK KvKB KQRvK KQvKB KRvKB KQRvKB ",
        "order: fewest pieces first");
  check(names("KPvK") == "KNvK KBvK KRvK KQvK KPvK ",
        "order: promotions before the pawn");
  check(names("KNPvK").ends_with("KQNvK KNPvK "),
        "order: promoted piece is in its standard place");

  // Every table must come after all of its dependencies.
  for (const auto name : {"KPvKR", "KPPvK", "KPvKP", "KQPvKR"}) {
    std::vector<tb::Material> done;
    bool ordered = true;
    for (const auto &next : tb::solve_order(tb::parse_material(name).value())) {
      for (const auto &needed : tb::dependencies(next))
        ordered &= std::ranges::find(done, needed) != done.end();
      done.push_back(next);
    }
    check(ordered, std::string("order: dependencies first for ") + name);
  }

  std::string direct;
  for (const auto &next : tb::dependencies(tb::parse_material("KPvKR").value()))
    direct += tb::material_name(next) + ' ';
  check(direct == "KvKR KQvKR KQvK KRvKR KRvK KBvKR KBvK KNvKR KNvK KPvK ",
        "KPvKR depends on 10 tables");

  bool rejected = false;
  try {
    (void)tb::solve_table(tb::parse_material("KQvKR").value(), {});
  } catch (const std::logic_error &) {
    rejected = true;
  }
  check(rejected, "a missing smaller table is an error");
}

// A capture must use the other table, and wait for the round after its result.
void test_capture_into_other_table() {
  const auto small = tb::parse_material("KQvK").value();
  const auto big = tb::parse_material("KQvKR").value();
  const chess::Board before("8/8/8/4k3/8/8/8/K2Q3r w - - 0 1");
  const chess::Board after("8/8/8/4k3/8/8/8/K6Q b - - 0 1"); // Qxh1

  // Pretend the position after the capture is lost in 9.
  tb::Tables solved;
  auto &child = solved["KQvK"];
  child.assign(tb::table_size(small), {Value::Draw, 0});
  child[tb::index_of(after, small)] = {Value::Loss, 9};

  // Only one entry is open, so each round looks at just that position.
  Table table(tb::table_size(big), {Value::Invalid, 0});
  auto &entry = table[tb::index_of(before, big)];
  entry = {};

  check(!tb::solve_round(table, big, solved, 9) && entry == Result{},
        "capture into a loss in 9: too early in round 9");
  check(tb::solve_round(table, big, solved, 10) &&
            entry == Result{Value::Win, 10},
        "capture into a loss in 9: win in 10");
}

// White plays e2-e4, and Black may answer dxe3. `stored` is the table's result
// for Black after e2-e4, and `capture` the result for White after dxe3.
// Returns what White's position before e2-e4 gets in the given round.
Result after_double_push(Result stored, Result capture, int round) {
  const auto small = tb::parse_material("KvKP").value();
  const auto big = tb::parse_material("KPvKP").value();
  tb::Tables solved;
  solved["KvKP"].assign(tb::table_size(small), {Value::Draw, 0});
  solved["KPvK"].assign(tb::table_size(tb::parse_material("KPvK").value()),
                        {Value::Draw, 0});
  const chess::Board after_capture("4k3/8/8/8/8/4p3/8/4K3 w - - 0 1");
  solved["KvKP"][tb::index_of(after_capture, small)] = capture;

  // Only one entry is open, and only e2-e4 can win.
  static Table table;
  table.assign(tb::table_size(big), {Value::Invalid, 0});
  const chess::Board before("4k3/8/8/8/3p4/8/4P3/4K3 w - - 0 1");
  const chess::Board after("4k3/8/8/8/3pP3/8/8/4K3 b - - 0 1");
  auto &entry = table[tb::index_of(before, big)];
  entry = {};
  table[tb::index_of(after, big)] = stored;
  tb::solve_round(table, big, solved, round);
  return entry;
}

void test_en_passant() {
  const Result unknown;
  const Result draw{Value::Draw, 0};
  const auto win = [](std::uint16_t distance) {
    return Result{Value::Win, distance};
  };
  const auto loss = [](std::uint16_t distance) {
    return Result{Value::Loss, distance};
  };

  check(after_double_push(loss(8), draw, 20) == unknown,
        "en passant saves a draw, so the push doesn't win");
  check(after_double_push(loss(8), loss(2), 20) == unknown,
        "en passant wins, so the push doesn't win");
  check(after_double_push(loss(8), win(3), 9) == win(9),
        "en passant loses sooner, so it isn't played");
  check(after_double_push(loss(8), win(11), 12) == unknown &&
            after_double_push(loss(8), win(11), 13) == win(13),
        "en passant loses later, so it is played");
  check(after_double_push(unknown, win(3), 20) == unknown,
        "other moves aren't settled yet, so wait");
}

// Normal chess has well-known answers, so it is a stronger test of the rounds.
// This looks up every position, including all rotated and mirrored versions.
void test_normal_chess(std::string_view name, int wins, int longest_win,
                       int losses, int longest_loss) {
  const auto material = tb::parse_material(name).value();
  tb::Tables solved;
  const auto &table = tb::solve(material, solved, tb::Rules::Normal);

  int win_count = 0;
  int loss_count = 0;
  int win = 0;
  int loss = 0;
  for (int i = 0; i < 64 * 64 * 64; ++i) {
    const std::array<tb::PlacedPiece, 3> pieces{
        {{material[0], chess::Square(i / 4096)},
         {material[1], chess::Square(i / 64 % 64)},
         {material[2], chess::Square(i % 64)}}};
    for (const auto side : {chess::Color::WHITE, chess::Color::BLACK}) {
      const auto board = tb::make_board(pieces, side);
      if (!board)
        continue;
      const auto [value, distance] = table[tb::index_of(*board, material)];
      if (value == Value::Win) {
        ++win_count;
        win = std::max<int>(win, distance);
      } else if (value == Value::Loss) {
        ++loss_count;
        loss = std::max<int>(loss, distance);
      }
    }
  }
  check(win_count == wins && win == longest_win,
        std::string(name) + " in normal chess: wins");
  check(loss_count == losses && loss == longest_loss,
        std::string(name) + " in normal chess: losses");
}

} // namespace

int main() {
  test_first_pass();
  test_kings_only();
  test_results_spread();
  test_three_pieces();
  test_solve_order();
  test_capture_into_other_table();
  test_en_passant();
  test_normal_chess("KQvK", 144'508, 19, 200'896, 20);
  test_normal_chess("KRvK", 175'168, 31, 201'700, 32);
  test_normal_chess("KPvK", 124'960, 55, 97'604, 56);
  return failures == 0 ? 0 : 1;
}
