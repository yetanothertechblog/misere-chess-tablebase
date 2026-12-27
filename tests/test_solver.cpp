#include "check.hpp"
#include "index.hpp"
#include "material.hpp"
#include "solver.hpp"

#include <algorithm>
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
  check(count(table, Value::Invalid) == 155'836, "KQvK: invalid");
  check(count(table, Value::Win) == 364, "KQvK: checkmates");
  check(count(table, Value::Draw) == 872, "KQvK: stalemates");
  check(count(table, Value::Unknown) == 367'216, "KQvK: still to solve");
  check(count(table, Value::Loss) == 0, "KQvK: no losses before round 1");
}

void test_kings_only() {
  tb::Tables solved;
  const auto &table = tb::solve(tb::parse_material("KvK").value(), solved);
  check(count(table, Value::Draw) == 7'224, "KvK: every position is a draw");
  check(count(table, Value::Invalid) == 968, "KvK: invalid");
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
  check(count(table, Value::Win) == 364, "KQvK: only checkmates are won");
  check(count(table, Value::Loss) == 0, "KQvK: no losses");
  check(count(table, Value::Draw) == 368'088, "KQvK: the rest are draws");

  bool rejected = false;
  try {
    tb::solve(tb::parse_material("KPvK").value(), solved);
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  check(rejected, "KPvK is rejected");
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
  child.assign(tb::table_size(small.size()), {Value::Draw, 0});
  child[tb::index_of(after, small)] = {Value::Loss, 9};

  // Only one entry is open, so each round looks at just that position.
  Table table(tb::table_size(big.size()), {Value::Invalid, 0});
  auto &entry = table[tb::index_of(before, big)];
  entry = {};

  check(!tb::solve_round(table, big, solved, 9) && entry == Result{},
        "capture into a loss in 9: too early in round 9");
  check(tb::solve_round(table, big, solved, 10) &&
            entry == Result{Value::Win, 10},
        "capture into a loss in 9: win in 10");
}

// Normal chess has well-known answers, so it is a stronger test of the rounds.
void test_normal_chess(std::string_view name, long wins, int longest_win,
                       long losses, int longest_loss) {
  tb::Tables solved;
  const auto &table =
      tb::solve(tb::parse_material(name).value(), solved, tb::Rules::Normal);

  int win = 0;
  int loss = 0;
  for (const auto &entry : table) {
    if (entry.value == Value::Win)
      win = std::max<int>(win, entry.distance);
    if (entry.value == Value::Loss)
      loss = std::max<int>(loss, entry.distance);
  }
  check(count(table, Value::Win) == wins && win == longest_win,
        std::string(name) + " in normal chess: wins");
  check(count(table, Value::Loss) == losses && loss == longest_loss,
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
  test_normal_chess("KQvK", 144'508, 19, 200'896, 20);
  test_normal_chess("KRvK", 175'168, 31, 201'700, 32);
  return failures == 0 ? 0 : 1;
}
