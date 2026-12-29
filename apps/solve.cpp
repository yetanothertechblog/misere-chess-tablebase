#include "index.hpp"
#include "material.hpp"
#include "solver.hpp"

#include <exception>
#include <iostream>
#include <string_view>

namespace {

void print(std::string_view label, const tb::Table &table, tb::Value value,
           const tb::Material &material) {
  std::uint64_t count = 0;
  std::uint64_t longest = 0;
  for (std::uint64_t i = 0; i < table.size(); ++i) {
    if (table[i].value != value)
      continue;
    if (count == 0 || table[i].distance > table[longest].distance)
      longest = i;
    ++count;
  }
  std::cout << label << count;
  if (count > 0 && value != tb::Value::Draw)
    std::cout << ", longest " << table[longest].distance
              << " plies: " << tb::board_at(longest, material)->getFen();
  std::cout << '\n';
}

} // namespace

int main(int argc, char **argv) {
  const bool normal = argc == 3 && std::string_view(argv[2]) == "--normal";
  const auto material = argc >= 2 ? tb::parse_material(argv[1]) : std::nullopt;
  if (!material || (argc != 2 && !normal)) {
    std::cerr << "usage: solve <table, e.g. KQvKR> [--normal]\n";
    return 2;
  }

  try {
    tb::Tables solved;
    const auto &table =
        tb::solve(*material, solved,
                  normal ? tb::Rules::Normal : tb::Rules::Misere, "tables");
    std::cout << "Results are for the side to move. Rotated and mirrored "
                 "positions count once.\n";
    print("wins:   ", table, tb::Value::Win, *material);
    print("losses: ", table, tb::Value::Loss, *material);
    print("draws:  ", table, tb::Value::Draw, *material);
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
