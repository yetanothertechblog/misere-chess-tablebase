#pragma once

#include "material.hpp"
#include "position.hpp"

#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace tb {

struct Result {
  Value value = Value::Unknown;
  // Plies until mate for a Win or Loss, otherwise 0.
  std::uint16_t distance = 0;

  bool operator==(const Result &) const = default;
};

using Table = std::vector<Result>;           // one entry per index
using Tables = std::map<std::string, Table>; // finished tables by name

// Normal chess is for testing the solver, because its results are well known.
enum class Rules { Misere, Normal };

// Labels every entry that needs no search: impossible positions, checkmates and
// stalemates. The rest stay Unknown.
[[nodiscard]] Table first_pass(const Material &material,
                               Rules rules = Rules::Misere);

// Settles every Unknown entry whose mate is exactly `distance` plies away.
// Returns whether anything changed. Rounds must run in order, starting at 1.
// `solved` must hold every table in dependencies(material).
bool solve_round(Table &table, const Material &material, const Tables &solved,
                 int distance);

// Tables that a single capture or promotion can lead to. KvK is left out, since
// it is always a draw.
[[nodiscard]] std::vector<Material> dependencies(const Material &material);

// Every table needed to solve this one, itself last. Fewest pieces first, then
// fewest pawns.
[[nodiscard]] std::vector<Material> solve_order(const Material &material);

// Solves one table. Throws std::logic_error unless all of its dependencies are
// already in `solved`.
// Throws std::invalid_argument if both sides have pawns, because en passant is
// not supported yet.
[[nodiscard]] Table solve_table(const Material &material, const Tables &solved,
                                Rules rules = Rules::Misere);

// Solves everything in solve_order, skipping tables already in `solved`. Those
// must have been solved with the same rules. With a directory, tables are
// loaded from there when possible, and saved there after solving.
const Table &solve(const Material &material, Tables &solved,
                   Rules rules = Rules::Misere,
                   const std::filesystem::path &directory = {});

} // namespace tb
