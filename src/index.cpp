#include "index.hpp"

#include "position.hpp"

#include <cassert>

namespace tb {
namespace {

using Squares = std::array<int, kMaxPieces>;

bool has_pawns(const Material &material) {
  return std::ranges::any_of(material, [](const chess::Piece &piece) {
    return piece.type() == chess::PieceType::PAWN;
  });
}

// Puts identical pieces in order, then converts to an index.
std::uint64_t ordered_index(int side, Squares squares, const Material &material,
                            bool pawns) {
  for (std::size_t begin = 0; begin < material.size();) {
    std::size_t end = begin + 1;
    while (end < material.size() && material[end] == material[begin])
      ++end;
    std::ranges::sort(std::span(squares).subspan(begin, end - begin));
    begin = end;
  }
  return to_index(side, std::span(squares).first(material.size()), pawns);
}

// The one index shared by all versions of a position.
std::uint64_t shared_index(int side, Squares squares,
                           const Material &material) {
  const bool pawns = has_pawns(material);
  const int &king = squares[0];

  if (file_of(king) >= 4)
    std::ranges::transform(squares, squares.begin(), flip_files);
  if (pawns)
    return ordered_index(side, squares, material, pawns);

  if (rank_of(king) >= 4)
    std::ranges::transform(squares, squares.begin(), flip_ranks);
  if (rank_of(king) > file_of(king))
    std::ranges::transform(squares, squares.begin(), flip_diagonal);

  auto index = ordered_index(side, squares, material, pawns);
  // On the diagonal, the last flip leaves the king in place, so either version
  // fits. Use the lower one.
  if (rank_of(king) == file_of(king)) {
    std::ranges::transform(squares, squares.begin(), flip_diagonal);
    index = std::min(index, ordered_index(side, squares, material, pawns));
  }
  return index;
}

} // namespace

std::uint64_t table_size(const Material &material) {
  return table_size(material.size(), has_pawns(material));
}

std::uint64_t index_of(const chess::Board &board, const Material &material) {
  assert(static_cast<std::size_t>(board.occ().count()) == material.size());

  Squares squares{};
  auto remaining = board.occ();
  for (std::size_t i = 0; i < material.size(); ++i) {
    const auto candidates =
        remaining & board.pieces(material[i].type(), material[i].color());
    assert(!candidates.empty());
    squares[i] = candidates.lsb();
    remaining.clear(squares[i]);
  }
  const int side = board.sideToMove() == chess::Color::WHITE ? 0 : 1;
  return shared_index(side, squares, material);
}

std::optional<chess::Board> board_at(std::uint64_t index,
                                     const Material &material) {
  assert(index < table_size(material));

  Squares squares{};
  const int side = from_index(index, std::span(squares).first(material.size()),
                              has_pawns(material));
  if (shared_index(side, squares, material) != index)
    return std::nullopt;

  std::vector<PlacedPiece> pieces;
  pieces.reserve(material.size());
  for (std::size_t i = 0; i < material.size(); ++i)
    pieces.push_back({material[i], chess::Square(squares[i])});
  return make_board(pieces,
                    side == 0 ? chess::Color::WHITE : chess::Color::BLACK);
}

} // namespace tb
