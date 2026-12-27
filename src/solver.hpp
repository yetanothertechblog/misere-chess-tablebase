#pragma once

#include "material.hpp"
#include "position.hpp"

#include <cstdint>
#include <vector>

namespace tb {

struct Result {
  Value value = Value::Unknown;
  // Plies until mate for a Win or Loss, otherwise 0.
  std::uint16_t distance = 0;

  bool operator==(const Result &) const = default;
};

using Table = std::vector<Result>; // one entry per index

// Labels every entry that needs no search: impossible positions, checkmates and
// stalemates. The rest stay Unknown.
[[nodiscard]] Table first_pass(const Material &material);

// Settles every Unknown entry whose mate is exactly `distance` plies away.
// Returns whether anything changed. Rounds must run in order, starting at 1.
bool solve_round(Table &table, const Material &material, int distance);

// Runs rounds until nothing changes, then marks the rest as draws.
// Throws std::invalid_argument for more than 3 pieces or any pawns, which are
// not supported yet.
[[nodiscard]] Table solve(const Material &material);

} // namespace tb
