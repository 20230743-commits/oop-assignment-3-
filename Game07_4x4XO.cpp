#include "Game07_4x4XO.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

// ==================== FourByFourBoard ====================

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    // Initial piece placement:
    // Row 0: O X O X
    // Row 3: X O X O
    board[0][0] = 'O'; board[0][1] = 'X'; board[0][2] = 'O'; board[0][3] = 'X';
    board[3][0] = 'X'; board[3][1] = 'O'; board[3][2] = 'X'; board[3][3] = 'O';
}

bool FourByFourBoard::is_valid_symbol(char symbol) const {
    return symbol == 'X' || symbol == 'O';
}

bool FourByFourBoard::has_three_in_row(char symbol) const {
    if (!is_valid_symbol(symbol)) return false;

    const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;

            for (const auto& d : dirs) {
                int r1 = r + d[0], c1 = c + d[1];
                int r2 = r + 2 * d[0], c2 = c + 2 * d[1];
                if (in_bounds(r2, c2) && board[r1][c1] == symbol && board[r2][c2] == symbol) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    // Piece movement requires an explicit source coordinate in Move::origin.
    if (!move.has_origin()) return false;

    char sym = move.get_symbol();
    if (!is_valid_symbol(sym)) return false;

    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();
    int to_x = move.get_x();
    int to_y = move.get_y();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) return false;
    if (board[from_x][from_y] != sym || board[to_x][to_y] != BLANK) return false;

    // Manhattan distance == 1 allows only 1-step horizontal or vertical slides.
    int dist = std::abs(to_x - from_x) + std::abs(to_y - from_y);
    if (dist != 1) return false;

    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin() || n_moves == 0) return false;

    char sym = move.get_symbol();
    if (!is_valid_symbol(sym)) return false;

    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();
    int to_x = move.get_x();
    int to_y = move.get_y();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) return false;
    if (board[to_x][to_y] != sym || board[from_x][from_y] != BLANK) return false;
    if (std::abs(to_x - from_x) + std::abs(to_y - from_y) != 1) return false;

    board[to_x][to_y] = BLANK;
    board[from_x][from_y] = sym;
    --n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_row(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (has_three_in_row('X') || has_three_in_row('O')) return false;

    char sym = player.get_symbol();
    if (!is_valid_symbol(sym)) return false;

    // Draw if the next player has no legal slides or the move cap is reached.
    char opponent = (sym == 'X') ? 'O' : 'X';
    return get_valid_moves(opponent).empty() || n_moves >= MAX_MOVES;
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (!is_valid_symbol(symbol)) return moves;

    const int dirs[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;
            for (const auto& d : dirs) {
                int nr = r + d[0];
                int nc = c + d[1];
                if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                    moves.emplace_back(nr, nc, symbol, r, c);
                }
            }
        }
    }
    return moves;
}

int FourByFourBoard::evaluate_board(char ai_sym, char opp_sym) const {
    if (has_three_in_row(ai_sym)) return 1000;
    if (has_three_in_row(opp_sym)) return -1000;

    int score = 0;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            int center_val = ((r == 1 || r == 2) && (c == 1 || c == 2)) ? 10 : 2;
            if (board[r][c] == ai_sym) score += center_val;
            else if (board[r][c] == opp_sym) score -= center_val;
        }
    }
    return score;
}

int FourByFourBoard::heuristic_score(char ai_sym) const {
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';
    return evaluate_board(ai_sym, opp_sym);
}

// ==================== FourByFourAIPlayer ====================

FourByFourAIPlayer::FourByFourAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourByFourAIPlayer::alphabeta(FourByFourBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000 - depth * 10;
    if (sim_board.is_win(opp_probe)) return depth * 10 - 1000;
    if (depth >= 4) return sim_board.heuristic_score(this->symbol);

    if (is_maximizing) {
        auto moves = sim_board.get_valid_moves(this->symbol);
        if (moves.empty()) return 0;
        int max_eval = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int eval = alphabeta(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(move);
            max_eval = std::max(max_eval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break;
        }
        return max_eval;
    } else {
        auto moves = sim_board.get_valid_moves(opponent_symbol());
        if (moves.empty()) return 0;
        int min_eval = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            int eval = alphabeta(sim_board, depth + 1, alpha, beta, true);
            sim_board.undo_move(move);
            min_eval = std::min(min_eval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break;
        }
        return min_eval;
    }
}

std::optional<bgf::Move<char>> FourByFourAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim_board = dynamic_cast<FourByFourBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    auto candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = alphabeta(*sim_board, 0, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// ==================== FourByFourConsoleUI ====================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourAIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter source (from_x from_y) and destination (to_x to_y) (0-3): ";

    while (!(std::cin >> fx >> fy >> tx >> ty) ||
           fx < 0 || fx > 3 || fy < 0 || fy > 3 ||
           tx < 0 || tx > 3 || ty < 0 || ty > 3) {
        if (std::cin.eof()) {
            std::exit(0);
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter 4 numbers between 0 and 3 (from_x from_y to_x to_y): ";
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}
