#include "check.hpp"
#include "index.hpp"
#include "material.hpp"
#include "position.hpp"

#include <array>

namespace {

using tb::Value;

// These run while compiling.
constexpr std::array kSquares{9, 17, 36}; // b2 b3 e5
static_assert(tb::table_size(3, false) == 2 * 10 * 64 * 64);
static_assert(tb::table_size(3, true) == 2 * 32 * 64 * 64);
// b2 is entry 4 of the triangle, and entry 5 of files a to d.
static_assert(tb::to_index(1, kSquares, false) ==
              ((10 + 4) * 64 + 17) * 64 + 36);
static_assert(tb::to_index(1, kSquares, true) ==
              ((32 + 5) * 64 + 17) * 64 + 36);
constexpr bool round_trip(bool has_pawns) {
  std::array<int, 3> squares{};
  const auto index = tb::to_index(1, kSquares, has_pawns);
  return tb::from_index(index, squares, has_pawns) == 1 && squares == kSquares;
}
static_assert(round_trip(false) && round_trip(true));
static_assert(tb::flip_files(17) == 22);    // b3 -> g3
static_assert(tb::flip_ranks(17) == 41);    // b3 -> b6
static_assert(tb::flip_diagonal(17) == 10); // b3 -> c2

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

void test_symmetry() {
  const auto index = [](std::string_view name, std::string_view fen) {
    return tb::index_of(chess::Board(fen), tb::parse_material(name).value());
  };

  // White king g6, queen b3, black king e8, then the other 7 versions.
  const auto expected =
      tb::to_index(0, std::array{10, 53, 24}, false); // c2 f7 a4
  for (const auto fen :
       {"4k3/8/6K1/8/8/1Q6/8/8 w - - 0 1", "3k4/8/1K6/8/8/6Q1/8/8 w - - 0 1",
        "8/8/1Q6/8/8/6K1/8/4k3 w - - 0 1", "8/8/6Q1/8/8/1K6/8/3k4 w - - 0 1",
        "8/5K2/8/7k/8/8/2Q5/8 w - - 0 1", "8/2K5/8/k7/8/8/5Q2/8 w - - 0 1",
        "8/2Q5/8/8/7k/8/5K2/8 w - - 0 1", "8/5Q2/8/8/k7/8/2K5/8 w - - 0 1"})
    check(index("KQvK", fen) == expected, fen);

  // On the diagonal, the queen decides: b3 and c2 are the same position.
  check(index("KQvK", "8/8/8/4k3/8/1Q6/8/K7 b - - 0 1") ==
            index("KQvK", "8/8/8/4k3/8/8/2Q5/K7 b - - 0 1"),
        "king on the diagonal: mirrored versions share an index");

  // Pawns only allow swapping left and right.
  const std::string_view pawn = "8/8/4k3/8/8/8/1P6/K7 w - - 0 1";
  check(index("KPvK", pawn) == index("KPvK", "8/8/3k4/8/8/8/6P1/7K w - - 0 1"),
        "pawns: left-right mirror shares an index");
  check(index("KPvK", pawn) != index("KPvK", "K7/1P6/8/8/8/4k3/8/8 w - - 0 1"),
        "pawns: upside down is a different position");
}

struct Counts {
  int invalid = 0; // includes unused entries
  int wins = 0;
  int draws = 0;
  int unknown = 0;
  bool operator==(const Counts &) const = default;
};

// Visits every entry of a table.
void test_whole_table(std::string_view name, const Counts &expected) {
  const auto material = tb::parse_material(name).value();
  Counts counts;
  bool round_trip = true;
  for (std::uint64_t i = 0; i < tb::table_size(material); ++i) {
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
  const auto low = tb::to_index(1, std::array{1, 17, 40, 36}, false);
  const auto high = tb::to_index(1, std::array{1, 40, 17, 36}, false);
  const auto board = tb::board_at(low, material);
  check(board && tb::index_of(*board, material) == low,
        "identical queens: lower index is used");
  check(!tb::board_at(high, material), "identical queens: other one is unused");
}

} // namespace

int main() {
  test_material();
  test_standard_order();
  test_symmetry();
  test_identical_pieces();
  // Each position counts once, however it is rotated or mirrored. The counts
  // were confirmed with python-chess.
  test_whole_table("KvK", {.invalid = 356, .unknown = 924});
  test_whole_table(
      "KQvK", {.invalid = 35'783, .wins = 46, .draws = 109, .unknown = 45'982});
  test_whole_table("KPvK",
                   {.invalid = 96'468, .draws = 11, .unknown = 165'665});
  return failures == 0 ? 0 : 1;
}
