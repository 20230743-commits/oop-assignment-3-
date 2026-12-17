#include "SUS_Game.h"
#include <iostream>
#include <limits>

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool SUSBoard::is_sus_at(int x, int y, int dx, int dy) const {
    const int x2 = x + dx;
    const int y2 = y + dy;
    const int x3 = x + 2 * dx;
    const int y3 = y + 2 * dy;

    return in_bounds(x, y) && in_bounds(x2, y2) && in_bounds(x3, y3) &&
           board[x][y] == 'S' &&
           board[x2][y2] == 'U' &&
           board[x3][y3] == 'S';
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();
    const char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK ||
        (symbol != 'S' && symbol != 'U')) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;

    // Only lines passing through the newly placed cell can be new SUS lines.
    const int directions[4][2] = {
        {0, 1}, {1, 0}, {1, 1}, {1, -1}
    };

    int points = 0;
    for (const auto& direction : directions) {
        const int dx = direction[0];
        const int dy = direction[1];

        // The new cell may be the first, second, or third character.
        for (int offset = 0; offset < 3; ++offset) {
            const int startX = x - offset * dx;
            const int startY = y - offset * dy;
            if (is_sus_at(startX, startY, dx, dy)) {
                ++points;
            }
        }
    }

    if (symbol == 'S') scoreS += points;
    else scoreU += points;

    return true;
}

int SUSBoard::get_score(char symbol) const {
    if (symbol == 'S') return scoreS;
    if (symbol == 'U') return scoreU;
    return 0;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves != rows * columns) return false;

    const char symbol = player.get_symbol();
    const char opponent = (symbol == 'S') ? 'U' : 'S';
    return get_score(symbol) > get_score(opponent);
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == rows * columns && scoreS == scoreU;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (symbol != 'S' && symbol != 'U') return moves;

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (board[row][col] == BLANK) {
                moves.emplace_back(row, col, symbol);
            }
        }
    }
    return moves;
}

SUSConsoleUI::SUSConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
SUSConsoleUI::setup_players() {
    auto make_player = [this](const std::string& label, char symbol) {
        const std::string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);

        // This game supports Human and Random players. The framework's
        // Smart AI menu choice is mapped to Random until a game-specific AI exists.
        if (type == bgf::PlayerType::HUMAN) {
            return std::shared_ptr<bgf::Player<char>>(
                std::make_shared<bgf::Player<char>>(
                    name, symbol, bgf::PlayerType::HUMAN));
        }
        return std::shared_ptr<bgf::Player<char>>(
            std::make_shared<bgf::RandomPlayer<char>>(name, symbol));
    };

    return { make_player("Player S", 'S'), make_player("Player U", 'U') };
}

std::optional<bgf::Move<char>>
SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";

    while (!(std::cin >> row >> col) ||
           row < 0 || row > 2 || col < 0 || col > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(row, col, player.get_symbol());
}
