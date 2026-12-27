#pragma once

#include <chess.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace tb {

// The pieces of one table: white then black, each side in the order KQRBNP.
// "KQvKR" is {white king, white queen, black king, black rook}.
using Material = std::vector<chess::Piece>;

inline constexpr std::size_t kMaxPieces = 7;

// Returns nullopt unless the name is two sides separated by 'v', each one a K
// followed by any of Q, R, B, N, P, with at most kMaxPieces pieces in total.
// The pieces are put in standard order, so "KNBvK" becomes "KBNvK".
[[nodiscard]] std::optional<Material> parse_material(std::string_view name);

[[nodiscard]] Material material_of(const chess::Board &board);

[[nodiscard]] std::string material_name(const Material &material);

} // namespace tb
