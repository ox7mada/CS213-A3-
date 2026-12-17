#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Game #7: 4x4 Tic-Tac-Toe (Token Sliding)
 * ----------------------------------------
 * Each player starts with 4 tokens on opposite rows of a 4x4 grid.
 * On each turn, a player slides one of their tokens horizontally or vertically
 * to an adjacent empty cell (uses Move<char>::origin).
 * First player to align 3 of their tokens in a row, column, or diagonal wins.
 */
class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int SIZE = 4;
    static constexpr int MAX_DRAW_MOVES = 100;

    bool has_three_in_a_row(char sym) const;

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFourAIPlayer : public bgf::Player<char> {
private:
    bgf::Player<char> self_probe;
    bgf::Player<char> opp_probe;
    static constexpr int MAX_DEPTH = 6;

    char opponent_symbol() const;
    int evaluate_board(const FourByFourBoard& b) const;
    int minimax(FourByFourBoard& sim, int depth, bool is_maximizing, int alpha, int beta) const;

public:
    FourByFourAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
