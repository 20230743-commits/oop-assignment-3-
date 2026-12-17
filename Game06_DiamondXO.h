#pragma once

#include "../BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief 5x5 board for Diamond Tic-Tac-Toe.
 *
 * Winning requires completing both a 3-cell line and a 4-cell line in
 * different directions that share at most one cell.
 */
class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    struct LineSegment {
        int dir_idx; // 0: horizontal, 1: vertical, 2: main-diag, 3: anti-diag
        std::vector<std::pair<int, int>> cells;
    };

    std::vector<LineSegment> find_lines_of_length(char s, int target_len) const;
    int evaluate_board(char ai_sym, char opp_sym) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int heuristic_score(char ai_sym) const;
};

/**
 * @brief Depth-limited Alpha-Beta search AI player for Diamond Tic-Tac-Toe.
 */
class DiamondAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int alphabeta(DiamondBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    DiamondAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI rendering the 5x5 grid rotated 45 degrees as a diamond.
 */
class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
