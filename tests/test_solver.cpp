#include "check.hpp"
#include "index.hpp"
#include "material.hpp"
#include "solver.hpp"

#include <algorithm>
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
  const auto table = tb::solve(tb::parse_material("KvK").value());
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

  check(tb::solve_round(table, material, 1), "round 1 changes something");
  check(table[at("7K/5k2/8/8/8/8/8/8 w - - 0 1")] == Result{Value::Loss, 1},
        "only move leads to a win for the opponent: loss in 1");
  check(count(table, Value::Loss) == 1 && count(table, Value::Win) == 1,
        "round 1 ignores results from the same round");

  check(tb::solve_round(table, material, 2), "round 2 changes something");
  for (const auto fen :
       {"4k2K/8/8/8/8/8/8/8 b - - 0 1", "5k1K/8/8/8/8/8/8/8 b - - 0 1",
        "7K/4k3/8/8/8/8/8/8 b - - 0 1", "7K/8/4k3/8/8/8/8/8 b - - 0 1",
        "7K/8/5k2/8/8/8/8/8 b - - 0 1", "7K/8/6k1/8/8/8/8/8 b - - 0 1"})
    check(table[at(fen)] == Result{Value::Win, 2}, fen);
  check(count(table, Value::Win) == 7, "round 2 finds exactly those wins");
}

} // namespace

int main() {
  test_first_pass();
  test_kings_only();
  test_results_spread();
  return failures == 0 ? 0 : 1;
}
