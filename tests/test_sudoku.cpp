#include <cstddef>
#include <cstdint>
#include <random>
#include <string>

#include "sudoku/generator.hpp"
#include "sudoku/solver.hpp"
#include "test_runner.hpp"

using sudoku::Board;
using sudoku::Difficulty;

namespace {

const std::string kKnownPuzzle =
    "53..7....6..195....98....6.8...6...34..8.3..17...2...6.6....28....419..5....8..79";
const std::string kKnownSolution =
    "534678912672195348198342567859761423426853791713924856961537284287419635345286179";
// Arto Inkala, 2012.
const std::string kHardPuzzle =
    "8..........36......7..9.2...5...7.......457.....1...3...1....68..85...1..9....4..";
const std::string kHardSolution =
    "812753649943682175675491283154237896369845721287169534521974368438526917796318452";

Board board_from(const std::string& text) {
    return Board::parse(text).value_or(Board{});
}

bool is_solved(const Board& board) {
    return board.clue_count() == 81 && board.is_valid();
}

bool extends(const Board& solution, const Board& clues) {
    for (std::size_t i = 0; i < sudoku::kCells; ++i) {
        if (clues[i] != 0 && clues[i] != solution[i]) {
            return false;
        }
    }
    return true;
}

// Deliberately naive row-major backtracking, independent of the library solver.
int naive_count(Board& board, std::size_t index, int limit) {
    while (index < sudoku::kCells && board[index] != 0) {
        ++index;
    }
    if (index == sudoku::kCells) {
        return 1;
    }
    int found = 0;
    for (int digit = 1; digit <= 9 && found < limit; ++digit) {
        board.set(index, digit);
        if (board.is_valid()) {
            found += naive_count(board, index + 1, limit - found);
        }
    }
    board.set(index, 0);
    return found;
}

void check_generated(Difficulty difficulty, bool cross_check) {
    std::mt19937_64 rng(1234);
    for (int n = 0; n < 100; ++n) {
        const auto puzzle = sudoku::generate(difficulty, rng);
        CHECK(is_solved(puzzle.solution));
        CHECK(extends(puzzle.solution, puzzle.clues));
        CHECK(puzzle.clues.clue_count() >= sudoku::target_clues(difficulty));
        CHECK(sudoku::count_solutions(puzzle.clues, 2) == 1);
        const auto solved = sudoku::solve(puzzle.clues);
        REQUIRE(solved.has_value());
        CHECK(*solved == puzzle.solution);
        if (cross_check) {
            Board copy = puzzle.clues;
            CHECK(naive_count(copy, 0, 2) == 1);
        }
    }
}

}  // namespace

TEST_CASE(parse_round_trip) {
    const auto board = Board::parse(kKnownPuzzle);
    REQUIRE(board.has_value());
    CHECK(board->to_string() == kKnownPuzzle);
    CHECK(board->clue_count() == 30);

    std::string zeros = kKnownPuzzle;
    for (char& c : zeros) {
        c = c == '.' ? '0' : c;
    }
    CHECK(Board::parse(zeros) == board);
}

TEST_CASE(parse_rejects_bad_input) {
    CHECK(!Board::parse(""));
    CHECK(!Board::parse(std::string(80, '.')));
    CHECK(!Board::parse(std::string(82, '.')));
    CHECK(!Board::parse(std::string(80, '.') + "x"));
    CHECK(!Board::parse(std::string(80, '.') + " "));
}

TEST_CASE(set_rejects_out_of_range) {
    Board board;
    CHECK(!board.set(81, 1));
    CHECK(!board.set(0, 10));
    CHECK(!board.set(0, -1));
    CHECK(board == Board{});
}

TEST_CASE(pretty_print_layout) {
    const std::string text = board_from(kKnownPuzzle).pretty();
    CHECK(text.rfind("5 3 . | . 7 . | . . .\n", 0) == 0);
    CHECK(text.find("------+-------+------\n") != std::string::npos);
}

TEST_CASE(solves_known_puzzle) {
    const auto solution = sudoku::solve(board_from(kKnownPuzzle));
    REQUIRE(solution.has_value());
    CHECK(solution->to_string() == kKnownSolution);
    CHECK(sudoku::count_solutions(board_from(kKnownPuzzle), 2) == 1);
}

TEST_CASE(solves_hard_puzzle) {
    sudoku::SolveStats stats;
    const auto solution = sudoku::solve(board_from(kHardPuzzle), &stats);
    REQUIRE(solution.has_value());
    CHECK(solution->to_string() == kHardSolution);
    CHECK(stats.nodes > 0);
    CHECK(sudoku::count_solutions(board_from(kHardPuzzle), 2) == 1);
}

TEST_CASE(conflicting_board_has_no_solution) {
    for (const std::string& text :
         {"55" + std::string(79, '.'),                                // same row
          "5" + std::string(8, '.') + "5" + std::string(71, '.'),     // same column
          "5" + std::string(9, '.') + "5" + std::string(70, '.')}) {  // same box
        const auto board = Board::parse(text);
        REQUIRE(board.has_value());
        CHECK(!board->is_valid());
        CHECK(!sudoku::solve(*board));
        CHECK(sudoku::count_solutions(*board, 2) == 0);
    }
}

TEST_CASE(unsolvable_board_without_direct_conflict) {
    // The last cell of the first row needs a 9, but column 9 already has one.
    const Board board = board_from(
        "12345678."
        "........9" +
        std::string(63, '.'));
    CHECK(board.is_valid());
    CHECK(!sudoku::solve(board));
    CHECK(sudoku::count_solutions(board, 2) == 0);
}

TEST_CASE(hard_to_refute_board_is_pruned) {
    const Board board = board_from(
        ".....5.8....6.1.43..........1.5........1.6...3.......553.....61........4.........");
    CHECK(board.is_valid());
    sudoku::SolveStats stats;
    CHECK(!sudoku::solve(board, &stats));
    CHECK(stats.nodes < 500000);
}

TEST_CASE(solution_counts_match_naive_solver) {
    constexpr int kLimit = 50;
    std::mt19937_64 rng(99);
    int exact_multiple = 0;
    int capped = 0;
    for (int n = 0; n < 60; ++n) {
        const auto puzzle = sudoku::generate(Difficulty::easy, rng);
        // Drop 6 to 15 more clues so the boards range from a few solutions to many.
        Board board = puzzle.clues;
        int to_drop = 6 + n % 10;
        while (to_drop > 0) {
            const auto cell = static_cast<std::size_t>(rng() % sudoku::kCells);
            if (board[cell] != 0) {
                board.set(cell, 0);
                --to_drop;
            }
        }
        Board copy = board;
        const int expected = naive_count(copy, 0, kLimit);
        CHECK(sudoku::count_solutions(board, kLimit) == expected);
        exact_multiple += expected > 1 && expected < kLimit ? 1 : 0;
        capped += expected == kLimit ? 1 : 0;
    }
    CHECK(exact_multiple >= 10);
    CHECK(capped >= 1);
}

TEST_CASE(multiple_solutions_hit_the_limit) {
    CHECK(sudoku::count_solutions(Board{}, 5) == 5);
    CHECK(sudoku::count_solutions(Board{}, 0) == 0);

    // Blanking two digits that swap across a rectangle leaves exactly two solutions.
    Board board = board_from(kKnownSolution);
    for (const std::size_t cell : {3U, 4U, 30U, 31U}) {
        board.set(cell, 0);
    }
    CHECK(sudoku::count_solutions(board, 10) == 2);
    CHECK(sudoku::count_solutions(board, 1) == 1);
}

TEST_CASE(same_seed_gives_same_board) {
    std::mt19937_64 rng(42);
    const auto puzzle = sudoku::generate(Difficulty::hard, rng);
    CHECK(puzzle.clues.to_string() ==
          "..65......7......48...1.3....51...49.8...5..7..3..4...6..2.9.7........2..1.87.96.");
}

TEST_CASE(minimal_puzzle_has_no_removable_clue) {
    std::mt19937_64 rng(7);
    const auto puzzle = sudoku::generate(0, rng);
    CHECK(puzzle.clues.clue_count() >= 17);
    for (std::size_t i = 0; i < sudoku::kCells; ++i) {
        if (puzzle.clues[i] != 0) {
            Board fewer = puzzle.clues;
            fewer.set(i, 0);
            CHECK(sudoku::count_solutions(fewer, 2) == 2);
        }
    }
}

TEST_CASE(target_is_clamped) {
    std::mt19937_64 rng(7);
    const auto puzzle = sudoku::generate(1000, rng);
    CHECK(puzzle.clues == puzzle.solution);
}

TEST_CASE(generated_easy_puzzles_are_unique) {
    check_generated(Difficulty::easy, true);
}

TEST_CASE(generated_medium_puzzles_are_unique) {
    check_generated(Difficulty::medium, true);
}

TEST_CASE(generated_hard_puzzles_are_unique) {
    check_generated(Difficulty::hard, false);
}

int main() {
    return test::run_all();
}
