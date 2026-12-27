#include "material.hpp"
#include "solver.hpp"

#include <algorithm>
#include <exception>
#include <iostream>

int main(int argc, char **argv) {
  const auto material = argc == 2 ? tb::parse_material(argv[1]) : std::nullopt;
  if (!material) {
    std::cerr << "usage: solve <table, e.g. KvK>\n";
    return 2;
  }

  try {
    const auto table = tb::solve(*material);
    const auto count = [&](tb::Value value) {
      return std::ranges::count(table, value, &tb::Result::value);
    };
    std::cout << "wins:   " << count(tb::Value::Win) << '\n'
              << "losses: " << count(tb::Value::Loss) << '\n'
              << "draws:  " << count(tb::Value::Draw) << '\n';
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
