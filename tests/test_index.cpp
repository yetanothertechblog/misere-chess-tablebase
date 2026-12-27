#include "check.hpp"
#include "index.hpp"
#include "material.hpp"
#include "position.hpp"

#include <array>

namespace {

using tb::Value;

// These run while compiling.
constexpr std::array kSquares{0, 9, 36};
static_assert(tb::table_size(3) == 524'288);
static_assert(tb::to_index(1, kSquares) == ((1 * 64 + 0) * 64 + 9) * 64 + 36);
static_assert([] {
  std::array<int, 3> squares{};
  const int side = tb::from_index(tb::to_index(1, kSquares), squares);
  return side == 1 && squares == kSquares;
}());

void test_material() {
  for (const auto name : {"KvK", "KQvKR", "KQQvKQ", "KRRvKP", "KBNvK"}) {
    const auto material = tb::parse_material(name);
    check(material && tb::material_name(*material) == name, name);
  }
  for (const auto name :
       {"", "KQ", "QvK", "KvQ", "KKvK", "KXvK", "KQvKvK", "kqvk", "KQQQvKQQQ"})
    check(!tb::parse_material(name), std::string("rejects '") + name + "'");
}

void test_standard_order() {
  const auto unordered = tb::parse_material("KNBvK");
  check(unordered && tb::material_name(*unordered) == "KBNvK",
        "pieces are put in standard order");
  const chess::Board board("8/8/8/4k3/8/1Q6/8/K6r w - - 0 1");
  check(tb::material_of(board) == tb::parse_material("KQvKR"),
        "material of a board");
}

void test_known_position() {
  const auto material = tb::parse_material("KQvKR").value();
  const chess::Board board("8/8/8/4k3/8/1Q6/8/K6r w - - 0 1");
  // a1 = 0, b3 = 17, e5 = 36, h1 = 7.
  const std::array squares{0, 17, 36, 7};
  const auto index = tb::index_of(board, material);
  check(index == tb::to_index(0, squares), "position to index");
  const auto decoded = tb::board_at(index, material);
  check(decoded && decoded->getFen() == board.getFen(), "index to position");
}

struct Counts {
  int invalid = 0;
  int wins = 0;
  int draws = 0;
  int unknown = 0;
  bool operator==(const Counts &) const = default;
};

// Visits every entry of a table without identical pieces.
void test_whole_table(std::string_view name, const Counts &expected) {
  const auto material = tb::parse_material(name).value();
  Counts counts;
  bool round_trip = true;
  for (std::uint64_t i = 0; i < tb::table_size(material.size()); ++i) {
    const auto board = tb::board_at(i, material);
    if (!board) {
      ++counts.invalid;
      continue;
    }
    round_trip &= tb::index_of(*board, material) == i;

    const auto value = tb::terminal_value(*board);
    counts.wins += value == Value::Win;
    counts.draws += value == Value::Draw;
    counts.unknown += value == Value::Unknown;
  }
  check(round_trip, std::string(name) + ": index round trip");
  check(counts == expected, std::string(name) + ": position counts");
}

void test_identical_pieces() {
  const auto material = tb::parse_material("KQQvK").value();
  const std::array low_first{0, 17, 40, 36};
  const std::array high_first{0, 40, 17, 36};
  const auto low = tb::to_index(1, low_first);
  const auto high = tb::to_index(1, high_first);

  const auto a = tb::board_at(low, material);
  const auto b = tb::board_at(high, material);
  check(a && b && a->getFen() == b->getFen(), "swapped queens: same position");
  check(a && b && tb::index_of(*a, material) == low &&
            tb::index_of(*b, material) == low,
        "swapped queens: one index");
}

} // namespace

int main() {
  test_material();
  test_standard_order();
  test_known_position();
  test_identical_pieces();
  // Expected counts were confirmed with python-chess.
  test_whole_table("KvK", {.invalid = 968, .unknown = 7'224});
  test_whole_table(
      "KQvK",
      {.invalid = 155'836, .wins = 364, .draws = 872, .unknown = 367'216});
  test_whole_table("KPvK",
                   {.invalid = 192'936, .draws = 22, .unknown = 331'330});
  return failures == 0 ? 0 : 1;
}
