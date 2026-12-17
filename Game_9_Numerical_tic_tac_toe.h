#pragma once

#include "../BoardGame_Framework.h"

class NumericalBoard : public bgf::Board<int>
{
private:
    static constexpr int EMPTY_CELL = 0;

public:
    NumericalBoard() : bgf::Board<int>(3, 3, EMPTY_CELL) {}

    bool update_board(const bgf::Move<int> &move) override;
    bool undo_move(const bgf::Move<int> &move) override;
    bool is_win(const bgf::Player<int> &player) const override;
    bool is_draw(const bgf::Player<int> &player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int>
{
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int> &player) override;
};
