#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Game #8: Pyramid Tic-Tac-Toe (9 playable cells in a 3x5 layout)
 * ----------------------------------------------------------------
 * Row 0: (0,2)
 * Row 1: (1,1), (1,2), (1,3)
 * Row 2: (2,0), (2,1), (2,2), (2,3), (2,4)
 * First player to align 3 marks horizontally, vertically, or diagonally wins.
 */
class PyramidBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char BLOCKED = '#';

public:
    PyramidBoard();

    static bool is_pyramid_cell(int x, int y);

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class PyramidAIPlayer : public bgf::Player<char> {
private:
    bgf::Player<char> self_probe;
    bgf::Player<char> opp_probe;

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim, int depth, bool is_maximizing, int alpha, int beta) const;

public:
    PyramidAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
