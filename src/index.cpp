#include "index.hpp"

#include "position.hpp"

#include <array>
#include <cassert>

namespace tb {

std::uint64_t index_of(const chess::Board &board, const Material &material) {
  assert(static_cast<std::size_t>(board.occ().count()) == material.size());

  std::array<int, kMaxPieces> squares{};
  auto remaining = board.occ();
  for (std::size_t i = 0; i < material.size(); ++i) {
    // Lowest square first, so identical pieces always get the same order.
    const auto candidates =
        remaining & board.pieces(material[i].type(), material[i].color());
    assert(!candidates.empty());
    squares[i] = candidates.lsb();
    remaining.clear(squares[i]);
  }
  const int side = board.sideToMove() == chess::Color::WHITE ? 0 : 1;
  return to_index(side, std::span(squares).first(material.size()));
}

std::optional<chess::Board> board_at(std::uint64_t index,
                                     const Material &material) {
  assert(index < table_size(material.size()));

  std::array<int, kMaxPieces> squares{};
  const int side = from_index(index, std::span(squares).first(material.size()));

  std::vector<PlacedPiece> pieces;
  pieces.reserve(material.size());
  for (std::size_t i = 0; i < material.size(); ++i)
    pieces.push_back({material[i], chess::Square(squares[i])});
  return make_board(pieces,
                    side == 0 ? chess::Color::WHITE : chess::Color::BLACK);
}

} // namespace tb
