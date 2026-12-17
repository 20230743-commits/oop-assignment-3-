#include "Game06_DiamondXO.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

// ==================== DiamondBoard ====================

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

std::vector<DiamondBoard::LineSegment> DiamondBoard::find_lines_of_length(char s, int target_len) const {
    std::vector<LineSegment> found;
    const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (board[r][c] != s) continue;

            for (int d = 0; d < 4; ++d) {
                std::vector<std::pair<int, int>> cells;
                for (int step = 0; step < target_len; ++step) {
                    int nr = r + dirs[d][0] * step;
                    int nc = c + dirs[d][1] * step;
                    if (in_bounds(nr, nc) && board[nr][nc] == s) {
                        cells.emplace_back(nr, nc);
                    } else {
                        break;
                    }
                }
                if (static_cast<int>(cells.size()) == target_len) {
                    found.push_back({ d, std::move(cells) });
                }
            }
        }
    }
    return found;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    auto lines3 = find_lines_of_length(s, 3);
    auto lines4 = find_lines_of_length(s, 4);

    if (lines3.empty() || lines4.empty()) return false;

    for (const auto& l3 : lines3) {
        for (const auto& l4 : lines4) {
            if (l3.dir_idx == l4.dir_idx) continue;

            int shared = 0;
            for (const auto& cell3 : l3.cells) {
                for (const auto& cell4 : l4.cells) {
                    if (cell3 == cell4) {
                        ++shared;
                    }
                }
            }
            // The 3-line and 4-line may intersect at most at one shared cell.
            if (shared <= 1) {
                return true;
            }
        }
    }
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

int DiamondBoard::evaluate_board(char ai_sym, char opp_sym) const {
    bgf::Player<char> ai_p("AI", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_p("OPP", opp_sym, bgf::PlayerType::HUMAN);

    if (is_win(ai_p)) return 10000;
    if (is_win(opp_p)) return -10000;

    int ai3 = static_cast<int>(find_lines_of_length(ai_sym, 3).size());
    int ai4 = static_cast<int>(find_lines_of_length(ai_sym, 4).size());
    int opp3 = static_cast<int>(find_lines_of_length(opp_sym, 3).size());
    int opp4 = static_cast<int>(find_lines_of_length(opp_sym, 4).size());

    int center_bonus = 0;
    if (board[2][2] == ai_sym) center_bonus += 15;
    else if (board[2][2] == opp_sym) center_bonus -= 15;

    return (ai4 * 120 + ai3 * 35) - (opp4 * 130 + opp3 * 40) + center_bonus;
}

int DiamondBoard::heuristic_score(char ai_sym) const {
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';
    return evaluate_board(ai_sym, opp_sym);
}

// ==================== DiamondAIPlayer ====================

DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondAIPlayer::alphabeta(DiamondBoard& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10000 - depth * 10;
    if (sim_board.is_win(opp_probe)) return depth * 10 - 10000;
    // Depth cutoff of 3 keeps 5x5 search responsive while evaluating partial line threats.
    if (sim_board.is_draw(self_probe) || depth >= 3) {
        return sim_board.heuristic_score(this->symbol);
    }

    if (is_maximizing) {
        int max_eval = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            int eval = alphabeta(sim_board, depth + 1, alpha, beta, false);
            sim_board.undo_move(move);
            max_eval = std::max(max_eval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break;
        }
        return max_eval;
    } else {
        int min_eval = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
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

std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    auto* sim_board = dynamic_cast<DiamondBoard*>(cloned.get());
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

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() < 5 || matrix[0].size() < 5) return;

    std::cout << "\n      Diamond 5x5 Board (Rotated View)\n";
    for (int s = 0; s <= 8; ++s) {
        int indent = std::abs(4 - s) * 4;
        std::cout << std::string(indent, ' ');
        for (int r = 0; r < 5; ++r) {
            int c = s - r;
            if (c >= 0 && c < 5) {
                char ch = (matrix[r][c] == ' ') ? '.' : matrix[r][c];
                std::cout << "(" << r << "," << c << "):" << ch << "  ";
            }
        }
        std::cout << "\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondAIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and col (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        if (std::cin.eof()) {
            std::exit(0);
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
