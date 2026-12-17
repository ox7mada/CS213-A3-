#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Game #3: 5x5 Tic-Tac-Toe
 * -------------------------
 * Players place 'X' and 'O' on a 5x5 grid until 24 moves have been made
 * (12 each, leaving 1 cell empty). Each distinct 3-in-a-row sequence
 * (horizontal, vertical, or diagonal) scores 1 point. Highest total wins.
 */
class FiveByFiveBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int SIZE = 5;
    static constexpr int MAX_MOVES = 24;

public:
    FiveByFiveBoard();

    int count_three_in_a_row(char sym) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FiveByFiveAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate_board(const FiveByFiveBoard& b) const;
    int minimax(FiveByFiveBoard& sim, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const;

public:
    FiveByFiveAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FiveByFiveConsoleUI : public bgf::ConsoleUI<char> {
public:
    FiveByFiveConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
