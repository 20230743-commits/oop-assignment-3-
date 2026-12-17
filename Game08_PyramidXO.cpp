#include "Game08_PyramidXO.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

// ==================== PyramidBoard ====================

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, INVALID) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_playable_cell(r, c)) {
                board[r][c] = BLANK;
            }
        }
    }
}

bool PyramidBoard::is_valid_symbol(char symbol) const {
    return symbol == 'X' || symbol == 'O';
}

bool PyramidBoard::is_playable_cell(int r, int c) const {
    if (r == 0) return c == 2;
    if (r == 1) return c >= 1 && c <= 3;
    if (r == 2) return c >= 0 && c <= 4;
    return false;
}

bool PyramidBoard::has_three_in_row(char symbol) const {
    if (!is_valid_symbol(symbol)) return false;

    // Vertical center column
    if (board[0][2] == symbol && board[1][2] == symbol && board[2][2] == symbol) return true;

    // Horizontal lines in middle and base rows
    if (board[1][1] == symbol && board[1][2] == symbol && board[1][3] == symbol) return true;
    if (board[2][0] == symbol && board[2][1] == symbol && board[2][2] == symbol) return true;
    if (board[2][1] == symbol && board[2][2] == symbol && board[2][3] == symbol) return true;
    if (board[2][2] == symbol && board[2][3] == symbol && board[2][4] == symbol) return true;

    // Left and right pyramid diagonals
    if (board[0][2] == symbol && board[1][1] == symbol && board[2][0] == symbol) return true;
    if (board[0][2] == symbol && board[1][3] == symbol && board[2][4] == symbol) return true;

    return false;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    // Placement-only game: reject piece-moving moves.
    if (move.has_origin()) return false;

    char sym = move.get_symbol();
    if (!is_valid_symbol(sym)) return false;

    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !is_playable_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    if (move.has_origin() || n_moves == 0) return false;

    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !is_playable_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>& /*player*/) const {
    return n_moves == 9 && !has_three_in_row('X') && !has_three_in_row('O');
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (!is_valid_symbol(symbol)) return moves;

    moves.reserve(9 - n_moves);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_playable_cell(r, c) && board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

// ==================== PyramidMinimaxPlayer ====================

PyramidMinimaxPlayer::PyramidMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char PyramidMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int PyramidMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// ==================== PyramidConsoleUI ====================

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() < 3 || matrix[0].size() < 5) return;

    auto cell_char = [&](int r, int c) -> char {
        return (matrix[r][c] == ' ') ? '.' : matrix[r][c];
    };

    std::cout << "\n                  Pyramid Tic-Tac-Toe\n";
    std::cout << "                        [0,2: " << cell_char(0, 2) << "]\n";
    std::cout << "               [1,1: " << cell_char(1, 1) << "] [1,2: " << cell_char(1, 2)
              << "] [1,3: " << cell_char(1, 3) << "]\n";
    std::cout << "      [2,0: " << cell_char(2, 0) << "] [2,1: " << cell_char(2, 1)
              << "] [2,2: " << cell_char(2, 2) << "] [2,3: " << cell_char(2, 3)
              << "] [2,4: " << cell_char(2, 4) << "]\n\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<PyramidMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row (0-2) and col (0-4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        if (std::cin.eof()) {
            std::exit(0);
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2) and col (0-4): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
