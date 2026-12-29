#pragma once

#include "material.hpp"
#include "solver.hpp"

#include <filesystem>
#include <optional>

namespace tb {

// Finished tables are stored one per file, for example misere/KQvKR.tb: a
// header followed by 2 bytes per entry, in index order.

// Throws std::runtime_error if the file can't be written.
void save_table(const std::filesystem::path &directory,
                const Material &material, Rules rules, const Table &table);

// Returns nullopt if there is no file, or if it can't be trusted: it is
// damaged, or was written for another format version, table or set of rules.
[[nodiscard]] std::optional<Table>
load_table(const std::filesystem::path &directory, const Material &material,
           Rules rules);

} // namespace tb
