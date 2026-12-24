#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace sudoku {

inline constexpr std::size_t kSide = 9;
inline constexpr std::size_t kCells = kSide * kSide;

// A 9x9 grid in row-major order. Each cell holds 1-9, or 0 when empty.
class Board {
public:
    // Expects exactly 81 characters: '1'-'9', or '0' / '.' for an empty cell.
    // Conflicting digits are accepted here; see is_valid().
    static std::optional<Board> parse(std::string_view text);

    // Precondition: index < kCells.
    std::uint8_t operator[](std::size_t index) const { return cells_[index]; }

    // Leaves the board unchanged and returns false if index or value is out of range.
    bool set(std::size_t index, int value);

    int clue_count() const;

    // True when no row, column or box contains the same digit twice.
    bool is_valid() const;

    // 81 characters, '.' for empty cells.
    std::string to_string() const;

    // Multi-line grid with box separators, ending in a newline.
    std::string pretty() const;

    friend bool operator==(const Board& a, const Board& b) { return a.cells_ == b.cells_; }
    friend bool operator!=(const Board& a, const Board& b) { return !(a == b); }

private:
    std::array<std::uint8_t, kCells> cells_{};
};

constexpr std::size_t row_of(std::size_t index) {
    return index / kSide;
}
constexpr std::size_t column_of(std::size_t index) {
    return index % kSide;
}
constexpr std::size_t box_of(std::size_t index) {
    return row_of(index) / 3 * 3 + column_of(index) / 3;
}

}  // namespace sudoku
