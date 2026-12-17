#include "XO_Game.h"

#include <iostream>
#include <limits>

bool XOBoard::update_board(const bgf::Move<char> &move)
{
    const int row = move.get_x();
    const int column = move.get_y();
    const char symbol = move.get_symbol();

    if (!in_bounds(row, column) || board[row][column] != EMPTY_CELL ||
        (symbol != 'X' && symbol != 'O'))
        return false;

    board[row][column] = symbol;
    ++n_moves;
    return true;
}

bool XOBoard::is_win(const bgf::Player<char> &player) const
{
    const char symbol = player.get_symbol();

    for (int i = 0; i < 3; ++i)
    {
        if ((board[i][0] == symbol && board[i][1] == symbol && board[i][2] == symbol) ||
            (board[0][i] == symbol && board[1][i] == symbol && board[2][i] == symbol))
            return true;
    }

    return (board[0][0] == symbol && board[1][1] == symbol && board[2][2] == symbol) ||
           (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol);
}

bool XOBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == rows * columns && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> XOBoard::clone() const
{
    return std::make_unique<XOBoard>(*this);
}

std::vector<bgf::Move<char>> XOBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            if (board[row][column] == EMPTY_CELL)
                moves.emplace_back(row, column, symbol);
        }
    }
    return moves;
}

XOConsoleUI::XOConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> XOConsoleUI::setup_players()
{
    auto create_player = [this](const std::string &label, char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        const std::string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM || type == bgf::PlayerType::AI)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        return std::make_shared<bgf::Player<char>>(name, symbol, type);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> XOConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int row, column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";

    while (!(std::cin >> row >> column) ||
           row < 0 || row > 2 || column < 0 || column > 2)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row and column between 0 and 2: ";
    }

    return bgf::Move<char>(row, column, player.get_symbol());
}
