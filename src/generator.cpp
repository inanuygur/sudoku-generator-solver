#include "sudoku/generator.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>

#include "random.hpp"
#include "sudoku/solver.hpp"

namespace sudoku {

int target_clues(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::easy:
            return 40;
        case Difficulty::medium:
            return 32;
        case Difficulty::hard:
            return 24;
    }
    return 32;
}

Puzzle generate(int target, std::mt19937_64& rng) {
    target = std::clamp(target, 0, static_cast<int>(kCells));

    // An empty board always has a solution.
    const Board solution = *solve_randomized(Board{}, rng);

    std::array<std::uint8_t, kCells> order{};
    std::iota(order.begin(), order.end(), std::uint8_t{0});
    detail::shuffle(order.data(), order.size(), rng);

    Board clues = solution;
    int remaining = static_cast<int>(kCells);
    // One pass is enough: removing clues only adds solutions, so a cell that could
    // not be removed earlier cannot be removed later either.
    for (const auto cell : order) {
        if (remaining <= target) {
            break;
        }
        clues.set(cell, 0);
        if (count_solutions(clues, 2) == 1) {
            --remaining;
        } else {
            clues.set(cell, solution[cell]);
        }
    }
    return {clues, solution};
}

Puzzle generate(Difficulty difficulty, std::mt19937_64& rng) {
    return generate(target_clues(difficulty), rng);
}

}  // namespace sudoku
