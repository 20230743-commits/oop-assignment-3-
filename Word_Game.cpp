// Author: Mohamed Emam
// ID: 20250545
// CS213 - Assignment 3
// Game #4: Word Tic-Tac-Toe

#include "Word_Game.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

namespace {
    // Uppercases a word; returns "" if it is not exactly 3 letters.
    std::string normalize(const std::string& word) {
        if (word.size() != 3) return "";
        std::string out;
        for (char c : word) {
            if (!std::isalpha(static_cast<unsigned char>(c))) return "";
            out += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        return out;
    }
}

// ==================== WordDictionary ====================

bool WordDictionary::load_from_file(const std::string& path) {
    std::ifstream file(path);
    if (!file) return false;

    std::string token;
    while (file >> token) {
        std::string w = normalize(token);
        if (!w.empty()) words.insert(w);
    }
    return !words.empty();
}

bool WordDictionary::contains(const std::string& word) const {
    std::string w = normalize(word);
    return !w.empty() && words.count(w) > 0;
}

void WordDictionary::add_word(const std::string& word) {
    std::string w = normalize(word);
    if (!w.empty()) words.insert(w);
}

// ==================== WordBoard ====================

WordBoard::WordBoard(std::shared_ptr<const WordDictionary> dict)
    : bgf::Board<char>(3, 3, BLANK), dictionary(std::move(dict)) {
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    unsigned char letter = static_cast<unsigned char>(move.get_symbol());

    // Valid move = inside the board, empty cell, and the symbol is a letter.
    if (!in_bounds(x, y) || board[x][y] != BLANK || !std::isalpha(letter)) {
        return false;
    }

    board[x][y] = static_cast<char>(std::toupper(letter));
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::line_is_word(char a, char b, char c) const {
    if (a == BLANK || b == BLANK || c == BLANK) return false;

    std::string forward{ a, b, c };
    if (dictionary->contains(forward)) return true;

    if (ALLOW_REVERSED) {
        std::string backward{ c, b, a };
        return dictionary->contains(backward);
    }
    return false;
}

bool WordBoard::is_win(const bgf::Player<char>&) const {
    for (int i = 0; i < 3; ++i) {
        if (line_is_word(board[i][0], board[i][1], board[i][2])) return true;   // row i
        if (line_is_word(board[0][i], board[1][i], board[2][i])) return true;   // column i
    }
    return line_is_word(board[0][0], board[1][1], board[2][2]) ||               // main diagonal
        line_is_word(board[0][2], board[1][1], board[2][0]);                    // anti-diagonal
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);   // the dictionary is shared, not copied
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != BLANK) continue;
            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                moves.emplace_back(i, j, letter);
            }
        }
    }
    return moves;
}

// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    // The player's symbol is only an id here ('1' / '2'): the letter is chosen on every move.
    auto create_player = [this](const std::string& label, char id) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, id);
        case bgf::PlayerType::AI:
            // TODO (Task 6): replace with the Smart AI player when it is written.
            std::cout << "Smart AI is not available for this game yet, using Random.\n";
            return std::make_shared<bgf::RandomPlayer<char>>(name, id);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, id, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name()
        << ", enter row, column (0 to 2) and a letter (A-Z): ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
        !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), column (0-2) and a letter: ";
    }

    return bgf::Move<char>(x, y, static_cast<char>(std::toupper(static_cast<unsigned char>(letter))));
}
