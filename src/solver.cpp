#include "sudoku/solver.hpp"

#include <array>
#include <bitset>
#include <cstddef>
#include <utility>

#include "random.hpp"

namespace sudoku {
namespace {

constexpr unsigned kAllDigits = 0x1FF;  // bit d-1 stands for digit d

class Search {
public:
    Search(const Board& board, int limit, std::mt19937_64* rng)
        : board_(board), limit_(limit), rng_(rng) {
        for (std::size_t i = 0; i < kCells; ++i) {
            if (board[i] == 0) {
                empty_[empty_count_++] = static_cast<std::uint8_t>(i);
            } else {
                toggle(i, 1U << (board[i] - 1U));
            }
        }
    }

    // Precondition: the board passed to the constructor is valid.
    void run(std::size_t depth) {
        ++nodes_;
        if (depth == empty_count_) {
            if (found_ == 0) {
                solution_ = board_;
            }
            ++found_;
            return;
        }

        // Minimum remaining values: branch on the most constrained empty cell.
        std::size_t best = depth;
        unsigned best_mask = 0;
        std::size_t best_count = kSide + 1;
        for (std::size_t i = depth; i < empty_count_ && best_count > 1; ++i) {
            const unsigned mask = candidates(empty_[i]);
            const std::size_t count = std::bitset<kSide>(mask).count();
            if (count < best_count) {
                best = i;
                best_mask = mask;
                best_count = count;
            }
        }
        if (best_count > 1 && !apply_hidden_single(depth, best, best_mask)) {
            return;
        }
        std::swap(empty_[depth], empty_[best]);
        const std::size_t cell = empty_[depth];

        std::array<std::uint8_t, kSide> digits{};
        std::size_t digit_count = 0;
        for (unsigned digit = 1; digit <= kSide; ++digit) {
            if ((best_mask & (1U << (digit - 1U))) != 0) {
                digits[digit_count++] = static_cast<std::uint8_t>(digit);
            }
        }
        if (rng_ != nullptr) {
            detail::shuffle(digits.data(), digit_count, *rng_);
        }

        for (std::size_t i = 0; i < digit_count && found_ < limit_; ++i) {
            const unsigned bit = 1U << (digits[i] - 1U);
            board_.set(cell, digits[i]);
            toggle(cell, bit);
            run(depth + 1);
            toggle(cell, bit);
            board_.set(cell, 0);
        }
    }

    int found() const { return found_; }
    std::uint64_t nodes() const { return nodes_; }
    const Board& solution() const { return solution_; }

private:
    unsigned candidates(std::size_t cell) const {
        return kAllDigits &
               ~(rows_[row_of(cell)] | columns_[column_of(cell)] | boxes_[box_of(cell)]);
    }

    // Looks at every row, column and box for a missing digit that fits in only one cell,
    // and if there is one, narrows the branch to that placement. Returns false when some
    // missing digit fits nowhere, so the current position has no solution.
    bool apply_hidden_single(std::size_t depth, std::size_t& best, unsigned& best_mask) const {
        // Units 0-8 are rows, 9-17 columns, 18-26 boxes.
        std::array<unsigned, 3 * kSide> once{};
        std::array<unsigned, 3 * kSide> twice{};
        for (std::size_t i = depth; i < empty_count_; ++i) {
            const std::size_t cell = empty_[i];
            const unsigned mask = candidates(cell);
            for (const std::size_t unit : units_of(cell)) {
                twice[unit] |= once[unit] & mask;
                once[unit] |= mask;
            }
        }

        std::size_t single_unit = once.size();
        unsigned single_bit = 0;
        for (std::size_t unit = 0; unit < once.size(); ++unit) {
            const unsigned missing = kAllDigits & ~used(unit);
            if ((missing & ~once[unit]) != 0) {
                return false;
            }
            const unsigned singles = once[unit] & ~twice[unit];
            if (single_bit == 0 && singles != 0) {
                single_unit = unit;
                single_bit = singles & (~singles + 1U);  // lowest set bit
            }
        }
        if (single_bit == 0) {
            return true;
        }

        for (std::size_t i = depth; i < empty_count_; ++i) {
            const auto units = units_of(empty_[i]);
            const bool in_unit =
                units[0] == single_unit || units[1] == single_unit || units[2] == single_unit;
            if (in_unit && (candidates(empty_[i]) & single_bit) != 0) {
                best = i;
                best_mask = single_bit;
                break;
            }
        }
        return true;
    }

    static std::array<std::size_t, 3> units_of(std::size_t cell) {
        return {row_of(cell), kSide + column_of(cell), 2 * kSide + box_of(cell)};
    }

    unsigned used(std::size_t unit) const {
        if (unit < kSide) {
            return rows_[unit];
        }
        return unit < 2 * kSide ? columns_[unit - kSide] : boxes_[unit - 2 * kSide];
    }

    void toggle(std::size_t cell, unsigned bit) {
        rows_[row_of(cell)] ^= bit;
        columns_[column_of(cell)] ^= bit;
        boxes_[box_of(cell)] ^= bit;
    }

    Board board_;
    Board solution_;
    std::array<unsigned, kSide> rows_{};
    std::array<unsigned, kSide> columns_{};
    std::array<unsigned, kSide> boxes_{};
    std::array<std::uint8_t, kCells> empty_{};
    std::size_t empty_count_ = 0;
    int limit_;
    int found_ = 0;
    std::uint64_t nodes_ = 0;
    std::mt19937_64* rng_;
};

std::optional<Board> first_solution(const Board& board, std::mt19937_64* rng, SolveStats* stats) {
    if (!board.is_valid()) {
        return std::nullopt;
    }
    Search search(board, 1, rng);
    search.run(0);
    if (stats != nullptr) {
        stats->nodes += search.nodes();
    }
    if (search.found() == 0) {
        return std::nullopt;
    }
    return search.solution();
}

}  // namespace

std::optional<Board> solve(const Board& board, SolveStats* stats) {
    return first_solution(board, nullptr, stats);
}

std::optional<Board> solve_randomized(const Board& board, std::mt19937_64& rng) {
    return first_solution(board, &rng, nullptr);
}

int count_solutions(const Board& board, int limit, SolveStats* stats) {
    if (limit <= 0 || !board.is_valid()) {
        return 0;
    }
    Search search(board, limit, nullptr);
    search.run(0);
    if (stats != nullptr) {
        stats->nodes += search.nodes();
    }
    return search.found();
}

}  // namespace sudoku
