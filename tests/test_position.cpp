#include "position.hpp"

#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <string_view>
#include <vector>

namespace {

using chess::Board;
using chess::Color;
using chess::Piece;
using chess::Square;
using tb::PlacedPiece;
using tb::Value;

int failures = 0;

void check(bool ok, std::string_view name) {
    std::cout << (ok ? "ok    " : "FAIL  ") << name << '\n';
    failures += !ok;
}

std::uint64_t perft(Board& board, int depth) {
    if (depth == 0) return 1;
    chess::Movelist moves;
    chess::movegen::legalmoves(moves, board);
    std::uint64_t nodes = 0;
    for (const auto& move : moves) {
        board.makeMove(move);
        nodes += perft(board, depth - 1);
        board.unmakeMove(move);
    }
    return nodes;
}

struct Placement {
    std::string_view piece;
    std::string_view square;
};

Value value(std::initializer_list<Placement> placements, Color side_to_move) {
    std::vector<PlacedPiece> pieces;
    for (const auto& [piece, square] : placements) pieces.push_back({Piece(piece), Square(square)});
    return tb::initial_value(pieces, side_to_move);
}

void test_move_generation() {
    // Published perft counts: https://www.chessprogramming.org/Perft_Results
    Board start;
    check(perft(start, 4) == 197'281, "perft: start position, depth 4");
    Board kiwipete("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    check(perft(kiwipete, 3) == 97'862, "perft: kiwipete, depth 3");
    Board endgame("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1");
    check(perft(endgame, 5) == 674'624, "perft: rook endgame, depth 5");
}

void test_initial_values() {
    const auto w = Color::WHITE;
    const auto b = Color::BLACK;

    check(value({{"K", "g6"}, {"Q", "g7"}, {"k", "g8"}}, b) == Value::Win, "checkmated side wins");
    check(value({{"K", "b6"}, {"Q", "c7"}, {"k", "a8"}}, b) == Value::Draw, "stalemate is a draw");
    check(value({{"K", "a1"}, {"Q", "b3"}, {"k", "e5"}, {"r", "h1"}}, w) == Value::Unknown,
          "side to move may be in check");

    check(value({{"K", "a1"}, {"Q", "b2"}, {"k", "e5"}, {"r", "h1"}}, w) == Value::Invalid,
          "side not to move in check");
    check(value({{"K", "a1"}, {"k", "a2"}}, w) == Value::Invalid, "adjacent kings");
    check(value({{"K", "a1"}, {"Q", "c3"}, {"k", "c3"}}, w) == Value::Invalid, "shared square");
    check(value({{"K", "a1"}, {"k", "e5"}, {"P", "h8"}}, w) == Value::Invalid, "pawn on last rank");
    check(value({{"K", "a1"}, {"Q", "c3"}}, w) == Value::Invalid, "missing king");
}

void test_make_board() {
    const std::vector<PlacedPiece> pieces{{Piece::WHITEKING, Square("a1")},
                                          {Piece::WHITEQUEEN, Square("b3")},
                                          {Piece::BLACKKING, Square("e5")},
                                          {Piece::BLACKROOK, Square("h1")}};
    const auto board = tb::make_board(pieces, Color::WHITE);
    check(board && board->getFen() == "8/8/8/4k3/8/1Q6/8/K6r w - - 0 1", "board matches FEN");
}

}  // namespace

int main() {
    test_move_generation();
    test_initial_values();
    test_make_board();
    return failures == 0 ? 0 : 1;
}
