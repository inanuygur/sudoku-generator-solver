#include "sudoku/board.hpp"

namespace sudoku {

std::optional<Board> Board::parse(std::string_view text) {
    if (text.size() != kCells) {
        return std::nullopt;
    }
    Board board;
    for (std::size_t i = 0; i < kCells; ++i) {
        const char c = text[i];
        if (c == '.') {
            continue;
        }
        if (c < '0' || c > '9') {
            return std::nullopt;
        }
        board.cells_[i] = static_cast<std::uint8_t>(c - '0');
    }
    return board;
}

bool Board::set(std::size_t index, int value) {
    if (index >= kCells || value < 0 || value > 9) {
        return false;
    }
    cells_[index] = static_cast<std::uint8_t>(value);
    return true;
}

int Board::clue_count() const {
    int count = 0;
    for (const auto value : cells_) {
        count += value != 0 ? 1 : 0;
    }
    return count;
}

bool Board::is_valid() const {
    std::array<unsigned, kSide> rows{};
    std::array<unsigned, kSide> columns{};
    std::array<unsigned, kSide> boxes{};
    for (std::size_t i = 0; i < kCells; ++i) {
        if (cells_[i] == 0) {
            continue;
        }
        const unsigned bit = 1U << cells_[i];
        if (((rows[row_of(i)] | columns[column_of(i)] | boxes[box_of(i)]) & bit) != 0) {
            return false;
        }
        rows[row_of(i)] |= bit;
        columns[column_of(i)] |= bit;
        boxes[box_of(i)] |= bit;
    }
    return true;
}

std::string Board::to_string() const {
    std::string text(kCells, '.');
    for (std::size_t i = 0; i < kCells; ++i) {
        if (cells_[i] != 0) {
            text[i] = static_cast<char>('0' + cells_[i]);
        }
    }
    return text;
}

std::string Board::pretty() const {
    const std::string flat = to_string();
    std::string out;
    for (std::size_t i = 0; i < kCells; ++i) {
        out += flat[i];
        if (column_of(i) == kSide - 1) {
            out += '\n';
            if (row_of(i) == 2 || row_of(i) == 5) {
                out += "------+-------+------\n";
            }
        } else {
            out += column_of(i) % 3 == 2 ? " | " : " ";
        }
    }
    return out;
}

}  // namespace sudoku
