#pragma once

#include "../BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief Pyramid Tic-Tac-Toe board backed by a 3x5 grid with 9 playable cells.
 *
 * Playable layout:
 *   Row 0: col 2
 *   Row 1: cols 1, 2, 3
 *   Row 2: cols 0, 1, 2, 3, 4
 */
class PyramidBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char INVALID = '#';

    bool is_valid_symbol(char symbol) const;
    bool is_playable_cell(int r, int c) const;
    bool has_three_in_row(char symbol) const;

public:
    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

/**
 * @brief Alpha-Beta Minimax AI player for Pyramid Tic-Tac-Toe.
 */
class PyramidMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    PyramidMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI displaying the 9 playable cells as a 1-3-5 pyramid.
 */
class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
