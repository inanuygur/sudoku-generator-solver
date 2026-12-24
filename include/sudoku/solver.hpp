#pragma once

#include <cstdint>
#include <optional>
#include <random>

#include "sudoku/board.hpp"

namespace sudoku {

struct SolveStats {
    // Search tree nodes visited, including the root.
    std::uint64_t nodes = 0;
};

// Returns the first solution found, or nullopt if there is none.
// When stats is given, the node count of this call is added to it.
std::optional<Board> solve(const Board& board, SolveStats* stats = nullptr);

// Like solve(), but tries candidate digits in an order drawn from rng.
std::optional<Board> solve_randomized(const Board& board, std::mt19937_64& rng);

// Counts solutions, stopping at limit. Returns 0 for limit <= 0 or conflicting input.
int count_solutions(const Board& board, int limit, SolveStats* stats = nullptr);

}  // namespace sudoku
