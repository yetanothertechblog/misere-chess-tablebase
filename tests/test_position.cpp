#include "position.hpp"

#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <string>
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

void test_count_mating_moves() {
    const auto count = [](std::string_view fen) {
        Board board(fen);
        const int mating = tb::count_mating_moves(board);
        check(board.getFen() == fen, "board is unchanged after counting");
        return mating;
    };
    check(count(chess::constants::STARTPOS) == 0, "start position: no mates");
    check(count("rnbqkbnr/pppp1ppp/8/4p3/6P1/5P2/PPPPP2P/RNBQKBNR b KQkq - 0 2") == 1,
          "fool's mate: one mate");
    check(count("k7/7Q/1K6/8/8/8/8/8 w - - 0 1") == 4, "queen and king: four mates");
    check(count("6k1/6Q1/6K1/8/8/8/8/8 b - - 0 1") == 0, "already checkmated: no moves");
    check(count("7k/3b1Kqn/7P/8/8/8/8/8 w - - 7 91") == 1, "only legal move gives mate");
}

void test_value_after_one_round() {
    const auto value = [](std::string_view fen) {
        Board board(fen);
        const Value result = tb::value_after_one_round(board);
        check(board.getFen() == fen, "board is unchanged after one round");
        return result;
    };
    check(value("7k/3b1Kqn/7P/8/8/8/8/8 w - - 7 91") == Value::Loss, "forced to give mate: loss");
    check(value("k7/7Q/1K6/8/8/8/8/8 w - - 0 1") == Value::Unknown, "mate can be avoided: unknown");
    check(value("6k1/6Q1/6K1/8/8/8/8/8 b - - 0 1") == Value::Win, "already checkmated: win");
    check(value("k7/2Q5/1K6/8/8/8/8/8 b - - 0 1") == Value::Draw, "stalemate is not a loss");
}

// The early exit must agree with counting every mating move.
void test_one_round_matches_count() {
    int losses = 0;
    int mismatches = 0;
    // Every KQQvKQ position with the kings on h8 and f8.
    for (int first = 0; first < 64; ++first) {
        for (int second = first + 1; second < 64; ++second) {
            for (int third = 0; third < 64; ++third) {
                const std::vector<PlacedPiece> pieces{{Piece::WHITEKING, Square("h8")},
                                                      {Piece::BLACKKING, Square("f8")},
                                                      {Piece::WHITEQUEEN, Square(first)},
                                                      {Piece::WHITEQUEEN, Square(second)},
                                                      {Piece::BLACKQUEEN, Square(third)}};
                for (const auto side : {Color::WHITE, Color::BLACK}) {
                    auto board = tb::make_board(pieces, side);
                    if (!board) continue;
                    chess::Movelist moves;
                    chess::movegen::legalmoves(moves, *board);
                    const int mating = tb::count_mating_moves(*board);
                    const bool expected = !moves.empty() && mating == static_cast<int>(moves.size());
                    const bool actual = tb::value_after_one_round(*board) == Value::Loss;
                    losses += actual;
                    mismatches += expected != actual;
                }
            }
        }
    }
    check(losses > 0 && mismatches == 0,
          "one round agrees with counting mates (" + std::to_string(losses) + " losses)");
}

}  // namespace

int main() {
    test_move_generation();
    test_initial_values();
    test_make_board();
    test_count_mating_moves();
    test_value_after_one_round();
    test_one_round_matches_count();
    return failures == 0 ? 0 : 1;
}
