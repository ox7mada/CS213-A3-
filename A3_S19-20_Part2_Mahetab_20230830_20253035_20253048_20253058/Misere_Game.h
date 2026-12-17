#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Game #5: Misere Tic-Tac-Toe (3x3)
 * ---------------------------------
 * Inverse Tic-Tac-Toe: completing three of your own marks in a row,
 * column, or diagonal causes you to LOSE (opponent wins).
 * Filling all 9 cells with no 3-in-a-row results in a draw.
 */
class MisereBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    bool has_three_in_a_row(char s) const;

public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class MisereAIPlayer : public bgf::Player<char> {
private:
    bgf::Player<char> self_probe;
    bgf::Player<char> opp_probe;

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim, int depth, bool is_maximizing, int alpha, int beta) const;

public:
    MisereAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
