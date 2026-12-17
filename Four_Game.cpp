#include "Four_Game.h"
#include <iostream>
#include <limits>

FourBoard::FourBoard() : bgf::Board<char>(6, 7, BLANK) {}

bool FourBoard::update_board(const bgf::Move<char>& move) {
    const int column = move.get_y();
    const char symbol = move.get_symbol();

    if (column < 0 || column >= columns ||
        (symbol != 'X' && symbol != 'O') ||
        board[0][column] != BLANK) {
        return false;
    }

    // Pieces fall to the lowest empty row in the selected column.
    for (int row = rows - 1; row >= 0; --row) {
        if (board[row][column] == BLANK) {
            board[row][column] = symbol;
            ++n_moves;
            return true;
        }
    }

    return false;
}

bool FourBoard::has_four(char symbol) const {
    const int directions[4][2] = {
        {0, 1},   // horizontal
        {1, 0},   // vertical
        {1, 1},   // diagonal down-right
        {1, -1}   // diagonal down-left
    };

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (board[row][col] != symbol) continue;

            for (const auto& direction : directions) {
                const int dx = direction[0];
                const int dy = direction[1];

                const int endRow = row + 3 * dx;
                const int endCol = col + 3 * dy;

                if (!in_bounds(endRow, endCol)) continue;

                bool four = true;
                for (int step = 1; step < 4; ++step) {
                    if (board[row + step * dx][col + step * dy] != symbol) {
                        four = false;
                        break;
                    }
                }

                if (four) return true;
            }
        }
    }

    return false;
}

bool FourBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool FourBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == rows * columns;
}

std::unique_ptr<bgf::Board<char>> FourBoard::clone() const {
    return std::make_unique<FourBoard>(*this);
}

std::vector<bgf::Move<char>> FourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (symbol != 'X' && symbol != 'O') return moves;

    for (int col = 0; col < columns; ++col) {
        if (board[0][col] == BLANK) {
            // x is unused by this game; y stores the selected column.
            moves.emplace_back(0, col, symbol);
        }
    }
    return moves;
}

FourConsoleUI::FourConsoleUI() : bgf::ConsoleUI<char>(2) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourConsoleUI::setup_players() {
    auto make_player = [this](const std::string& label, char symbol) {
        const std::string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return std::shared_ptr<bgf::Player<char>>(
                std::make_shared<bgf::Player<char>>(
                    name, symbol, bgf::PlayerType::HUMAN));
        }
        return std::shared_ptr<bgf::Player<char>>(
            std::make_shared<bgf::RandomPlayer<char>>(name, symbol));
    };

    return { make_player("Player X", 'X'), make_player("Player O", 'O') };
}

std::optional<bgf::Move<char>>
FourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), choose a column (0 to 6): ";

    while (!(std::cin >> column) || column < 0 || column > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Choose a column from 0 to 6: ";
    }

    // The board uses move.y as the chosen column.
    return bgf::Move<char>(0, column, player.get_symbol());
}
