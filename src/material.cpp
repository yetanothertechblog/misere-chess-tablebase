#include "material.hpp"

namespace tb {
namespace {

bool append_side(std::string_view side, chess::Color color,
                 Material &material) {
  if (side.empty() || side.front() != 'K')
    return false;
  if (side.substr(1).find_first_not_of("QRBNP") != std::string_view::npos)
    return false;

  for (const char letter : side)
    material.emplace_back(chess::PieceType(std::string_view(&letter, 1)),
                          color);
  return true;
}

} // namespace

std::optional<Material> parse_material(std::string_view name) {
  const auto separator = name.find('v');
  if (separator == std::string_view::npos)
    return std::nullopt;

  Material material;
  if (!append_side(name.substr(0, separator), chess::Color::WHITE, material) ||
      !append_side(name.substr(separator + 1), chess::Color::BLACK, material))
    return std::nullopt;
  if (material.size() > kMaxPieces)
    return std::nullopt;
  return material;
}

std::string material_name(const Material &material) {
  std::string white;
  std::string black;
  for (const auto &piece : material) {
    auto &side = piece.color() == chess::Color::WHITE ? white : black;
    // White pieces print in uppercase, which table names use for both sides.
    side += static_cast<std::string>(
        chess::Piece(piece.type(), chess::Color::WHITE));
  }
  return white + 'v' + black;
}

} // namespace tb
