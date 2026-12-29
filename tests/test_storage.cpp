#include "check.hpp"
#include "material.hpp"
#include "solver.hpp"
#include "storage.hpp"

#include <filesystem>
#include <fstream>

int main() {
  const auto directory =
      std::filesystem::temp_directory_path() / "misere_tablebase_test";
  std::filesystem::remove_all(directory);
  const auto material = tb::parse_material("KQvK").value();
  const auto file = directory / "normal" / "KQvK.tb";

  tb::Tables solved;
  const auto &table = tb::solve(material, solved, tb::Rules::Normal, directory);
  check(std::filesystem::file_size(file) == 48 + 2 * table.size(),
        "solving saves the table, 2 bytes per entry");
  check(tb::load_table(directory, material, tb::Rules::Normal) == table,
        "loaded table is identical");
  check(!tb::load_table(directory, material, tb::Rules::Misere),
        "other rules are kept apart");

  // Change a stored result to something the solver would never produce. If it
  // comes back, the table was loaded and not solved again.
  auto marked = table;
  marked[0] = {tb::Value::Win, 1234};
  tb::save_table(directory, material, tb::Rules::Normal, marked);
  tb::Tables fresh;
  check(tb::solve(material, fresh, tb::Rules::Normal, directory) == marked,
        "solve reuses a saved table");

  {
    std::fstream damaged(file, std::ios::binary | std::ios::in | std::ios::out);
    damaged.seekp(5000);
    damaged.put('\x55');
  }
  check(!tb::load_table(directory, material, tb::Rules::Normal),
        "damaged file is rejected");
  tb::save_table(directory, material, tb::Rules::Normal, table);
  std::filesystem::resize_file(file, 5000);
  check(!tb::load_table(directory, material, tb::Rules::Normal),
        "incomplete file is rejected");

  std::filesystem::remove_all(directory);
  return failures == 0 ? 0 : 1;
}
