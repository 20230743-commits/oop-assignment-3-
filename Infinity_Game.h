// Author: Mohamed Emam
// ID: 20250545
// CS213 - Assignment 3

#pragma once

#include "../BoardGame_Framework.h"
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

/**
 * @brief Infinity Tic-Tac-Toe board (3x3).
 *
 * Once 6 marks are on the board, each new move removes the oldest mark first,
 * so each player keeps at most 3 marks on the board.
 */
class InfinityBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr std::size_t MAX_MARKS = 6;

    // Insertion-ordered coordinates so the oldest mark can be removed first.
    std::deque<std::pair<int, int>> history;

public:
    InfinityBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    std::optional<std::pair<int, int>> get_oldest_mark() const;
    std::size_t active_marks_count() const { return history.size(); }
};

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
