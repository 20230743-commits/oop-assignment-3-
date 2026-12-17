#pragma once

#include "../BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief 4x4 Tic-Tac-Toe board where each player slides 4 existing pieces
 *        one orthogonal step at a time to form three in a row.
 */
class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int MAX_MOVES = 100;

    bool is_valid_symbol(char symbol) const;
    bool has_three_in_row(char symbol) const;
    int evaluate_board(char ai_sym, char opp_sym) const;

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int heuristic_score(char ai_sym) const;
};

/**
 * @brief Depth-limited Alpha-Beta AI player for 4x4 Tic-Tac-Toe.
 */
class FourByFourAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int alphabeta(FourByFourBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const;

public:
    FourByFourAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI for 4x4 Tic-Tac-Toe (reads source and destination coordinates).
 */
class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
