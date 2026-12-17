#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

/**
 * Word Tic-Tac-Toe (3x3)
 * ----------------------
 * On each turn a player chooses an empty cell AND a letter (A-Z) to put in it.
 * The player whose move completes a valid 3-letter word on any row, column or
 * diagonal (read in either direction) wins. If the grid fills up with no word, it is a draw.
 */

using WordSet = std::unordered_set<std::string>;

// Loads every 3-letter word (case-insensitive) from a text file, one word per line.
// Returns an empty set if the file cannot be opened.
std::shared_ptr<const WordSet> load_dictionary(const std::string& path);

class WordXOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::shared_ptr<const WordSet> dict;

    bool is_word(char a, char b, char c) const;

public:
    explicit WordXOBoard(std::shared_ptr<const WordSet> dictionary);

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    // The word can only have been formed by the player who just moved (the game ends
    // immediately when a word appears), so the player argument is not needed here.
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;

    // Every (empty cell, letter A-Z) combination. The symbol argument is ignored
    // because letters are chosen freely in this game.
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Computer player: wins immediately if it can, otherwise avoids handing the opponent a winning move.
class WordXOAIPlayer : public bgf::Player<char> {
private:
    std::mt19937 rng{ std::random_device{}() };

public:
    WordXOAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class WordXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
