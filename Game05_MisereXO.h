#pragma once

#include "../BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * @brief 3x3 board for Misere Tic-Tac-Toe, where forming 3-in-a-row loses.
 */
class MisereBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    // In Misere Tic-Tac-Toe, completing 3-in-a-row triggers is_lose() rather than is_win().
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

/**
 * @brief Minimax AI player tailored for Misere win/loss rules.
 */
class MisereMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    MisereMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

/**
 * @brief Console UI for Misere Tic-Tac-Toe.
 */
class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
