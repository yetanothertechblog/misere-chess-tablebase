#include "position.hpp"

#include <array>
#include <string>

namespace tb {
namespace {

using Squares = std::array<chess::Piece, 64>;

std::string to_fen(const Squares& squares, chess::Color side_to_move) {
    std::string fen;
    for (int rank = 7; rank >= 0; --rank) {
        int empty = 0;
        for (int file = 0; file < 8; ++file) {
            const chess::Piece piece = squares[static_cast<std::size_t>(rank * 8 + file)];
            if (piece == chess::Piece::NONE) {
                ++empty;
                continue;
            }
            if (empty > 0) fen += std::to_string(empty);
            empty = 0;
            fen += static_cast<std::string>(piece);
        }
        if (empty > 0) fen += std::to_string(empty);
        if (rank > 0) fen += '/';
    }
    fen += side_to_move == chess::Color::WHITE ? " w - - 0 1" : " b - - 0 1";
    return fen;
}

}  // namespace

std::optional<chess::Board> make_board(std::span<const PlacedPiece> pieces,
                                       chess::Color side_to_move) {
    Squares squares;
    squares.fill(chess::Piece::NONE);
    int white_kings = 0;
    int black_kings = 0;

    for (const auto& [piece, square] : pieces) {
        auto& target = squares[static_cast<std::size_t>(square.index())];
        if (target != chess::Piece::NONE) return std::nullopt;

        const auto rank = square.rank();
        if (piece.type() == chess::PieceType::PAWN &&
            (rank == chess::Rank::RANK_1 || rank == chess::Rank::RANK_8)) {
            return std::nullopt;
        }
        white_kings += piece == chess::Piece::WHITEKING;
        black_kings += piece == chess::Piece::BLACKKING;
        target = piece;
    }
    if (white_kings != 1 || black_kings != 1) return std::nullopt;

    chess::Board board(to_fen(squares, side_to_move));
    // Also rejects adjacent kings, since a king attacks the squares around it.
    if (board.isAttacked(board.kingSq(~side_to_move), side_to_move)) return std::nullopt;
    return board;
}

Value terminal_value(const chess::Board& board) {
    if (chess::movegen::anylegalmoves(board)) return Value::Unknown;
    return board.inCheck() ? Value::Win : Value::Draw;
}

Value initial_value(std::span<const PlacedPiece> pieces, chess::Color side_to_move) {
    const auto board = make_board(pieces, side_to_move);
    return board ? terminal_value(*board) : Value::Invalid;
}

}  // namespace tb
