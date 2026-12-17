#include "Obstacles_Game.h"
#include <iostream>
#include <limits>
#include <utility>

ObstaclesBoard::ObstaclesBoard()
    : bgf::Board<char>(6, 6, BLANK), rng(std::random_device{}()) {
}

bool ObstaclesBoard::has_four_in_a_row(char symbol) const {
    const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;
            for (int d = 0; d < 4; ++d) {
                int r3 = r + 3 * dirs[d][0];
                int c3 = c + 3 * dirs[d][1];
                if (in_bounds(r3, c3) &&
                    board[r + dirs[d][0]][c + dirs[d][1]] == symbol &&
                    board[r + 2 * dirs[d][0]][c + 2 * dirs[d][1]] == symbol &&
                    board[r3][c3] == symbol) {
                    return true;
                }
            }
        }
    }
    return false;
}

void ObstaclesBoard::add_random_obstacles(int count) {
    std::vector<std::pair<int, int>> empty_cells;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                empty_cells.emplace_back(r, c);
            }
        }
    }

    for (int i = 0; i < count && !empty_cells.empty(); ++i) {
        std::uniform_int_distribution<int> dist(0, static_cast<int>(empty_cells.size()) - 1);
        int idx = dist(rng);
        board[empty_cells[idx].first][empty_cells[idx].second] = OBSTACLE;
        empty_cells[idx] = empty_cells.back();
        empty_cells.pop_back();
    }
}

bool ObstaclesBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    board[x][y] = move.get_symbol();
    ++n_moves;

    if (n_moves % 2 == 0 && !has_four_in_a_row(move.get_symbol())) {
        add_random_obstacles(2);
    }
    return true;
}

bool ObstaclesBoard::is_win(const bgf::Player<char>& player) const {
    return has_four_in_a_row(player.get_symbol());
}

bool ObstaclesBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player) || has_four_in_a_row('X') || has_four_in_a_row('O')) {
        return false;
    }

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) return false;
        }
    }
    return true;
}

std::unique_ptr<bgf::Board<char>> ObstaclesBoard::clone() const {
    return std::make_unique<ObstaclesBoard>(*this);
}

std::vector<bgf::Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

ObstaclesConsoleUI::ObstaclesConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> ObstaclesConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    const char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; ++i) {
        std::string label = (i == 0) ? "Player X" : "Player O";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
        else {
            if (type == bgf::PlayerType::AI) {
                display_message("Smart AI is not used for Obstacles Tic-Tac-Toe; using Random Computer.");
            }
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> ObstaclesConsoleUI::get_human_move(const bgf::Player<char>& player) {
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0-5): ";
    int r = 0;
    int c = 0;
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}
