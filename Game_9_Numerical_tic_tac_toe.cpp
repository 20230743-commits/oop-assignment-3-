#include "Game_9_Numerical_tic_tac_toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

bool NumericalBoard::update_board(const bgf::Move<int> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    int encoded_value = move.get_symbol();
    int player = encoded_value / 10;
    int number = encoded_value % 10;

    if (!in_bounds(x, y) || get_cell(x, y) != EMPTY_CELL)
        return false;
    if (player != 1 && player != 2)
        return false;
    if (number < 1 || number > 9)
        return false;
    if (player == 1 && number % 2 == 0)
        return false;
    if (player == 2 && number % 2 != 0)
        return false;

    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < columns; j++)
        {
            if (get_cell(i, j) == number)
                return false;
        }
    }

    board[x][y] = number;
    n_moves++;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || get_cell(x, y) == EMPTY_CELL)
        return false;

    board[x][y] = EMPTY_CELL;
    n_moves--;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int> &) const
{
    for (int i = 0; i < rows; i++)
    {
        if (board[i][0] != EMPTY_CELL &&
            board[i][1] != EMPTY_CELL &&
            board[i][2] != EMPTY_CELL &&
            board[i][0] + board[i][1] + board[i][2] == 15)
            return true;
        if (board[0][i] != EMPTY_CELL &&
            board[1][i] != EMPTY_CELL &&
            board[2][i] != EMPTY_CELL &&
            board[0][i] + board[1][i] + board[2][i] == 15)
            return true;
    }

    if (board[0][0] != EMPTY_CELL &&
        board[1][1] != EMPTY_CELL &&
        board[2][2] != EMPTY_CELL &&
        board[0][0] + board[1][1] + board[2][2] == 15)
        return true;
    if (board[0][2] != EMPTY_CELL &&
        board[1][1] != EMPTY_CELL &&
        board[2][0] != EMPTY_CELL &&
        board[0][2] + board[1][1] + board[2][0] == 15)
        return true;

    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int> &player) const
{
    return n_moves == rows * columns && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const
{
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const
{
    std::vector<bgf::Move<int>> moves;
    int player = symbol / 10;

    for (int i = 1; i <= 9; i++)
    {
        if ((player == 1 && i % 2 == 0) || (player == 2 && i % 2 != 0))
            continue;

        bool used = false;
        for (int x = 0; x < rows; x++)
        {
            for (int y = 0; y < columns; y++)
            {
                if (board[x][y] == i)
                    used = true;
            }
        }
        if (used)
            continue;

        for (int x = 0; x < rows; x++)
        {
            for (int y = 0; y < columns; y++)
            {
                if (board[x][y] == EMPTY_CELL)
                    moves.emplace_back(x, y, player * 10 + i);
            }
        }
    }

    return moves;
}

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3)
{
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players()
{
    auto create_player = [this](const std::string &label, int symbol) -> std::shared_ptr<bgf::Player<int>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::RANDOM || type == bgf::PlayerType::AI)
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
        return std::make_shared<bgf::Player<int>>(name, symbol, type);
    };

    return {
        create_player("Odd Numbers Player", 10),
        create_player("Even Numbers Player", 20)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int> &player)
{
    int x, y, number;
    std::cout << "\n" << player.get_name()
              << " (Player " << player.get_symbol() / 10
              << "), enter row, column, and an available "
              << ((player.get_symbol() == 10) ? "odd" : "even")
              << " number: ";

    while (!(std::cin >> x >> y >> number) ||
           x < 0 || x > 2 || y < 0 || y > 2 ||
           number < 1 || number > 9 ||
           ((player.get_symbol() == 10 && number % 2 == 0) ||
            (player.get_symbol() == 20 && number % 2 != 0)))
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), column (0-2), and a valid "
                  << ((player.get_symbol() == 10) ? "odd" : "even")
                  << " number: ";
    }

    return bgf::Move<int>(x, y, player.get_symbol() + number);
}
