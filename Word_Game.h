// Author: Mohamed Emam
// ID: 20250545
// CS213 - Assignment 3
// Game #4: Word Tic-Tac-Toe

#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

// Holds the valid 3-letter words (loaded once from dic.txt, stored in UPPERCASE).
// Kept separate from the board so the board has no file or console code.
class WordDictionary {
private:
    std::unordered_set<std::string> words;

public:
    // Reads every word in the file; keeps only 3-letter words made of letters.
    // Returns false if the file cannot be opened or has no valid word.
    bool load_from_file(const std::string& path);

    bool contains(const std::string& word) const;   // case-insensitive
    std::size_t size() const { return words.size(); }

    // Adds one word manually (used for tests).
    void add_word(const std::string& word);
};

// Word Tic-Tac-Toe board: players place any letter A-Z in an empty cell.
// The first player who makes a row, column or diagonal spell a valid word wins.
class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    // false: words are read left->right, top->bottom, top-left->bottom-right
    // and top-right->bottom-left only. Set to true to also accept reversed words.
    static constexpr bool ALLOW_REVERSED = false;

    std::shared_ptr<const WordDictionary> dictionary;

    bool line_is_word(char a, char b, char c) const;

public:
    explicit WordBoard(std::shared_ptr<const WordDictionary> dict);
    WordBoard() : WordBoard(std::make_shared<WordDictionary>()) {}

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    // A word on the board means the last mover just formed it, so the game is over.
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    // Every empty cell combined with every letter A-Z (lets RandomPlayer work as is).
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
