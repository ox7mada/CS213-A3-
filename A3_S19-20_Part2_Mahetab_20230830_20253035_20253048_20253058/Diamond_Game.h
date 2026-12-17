#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Game #6: Diamond Tic-Tac-Toe (5x5 Diamond)
 * ------------------------------------------
 * A 5x5 grid arranged in a diamond shape. Players place 'X' or 'O' in empty cells.
 * A player wins by simultaneously having a line of at least 3 marks AND a line
 * of at least 4 marks in DIFFERENT directions (they may share one common cell).
 */
class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int SIZE = 5;

    bool has_line_of_length(char sym, int dir_idx, int target_len) const;

public:
    DiamondBoard();

    bool check_symbol_win(char sym) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate_board(const DiamondBoard& b) const;
    int minimax(DiamondBoard& sim, int depth, int max_depth, bool is_maximizing, int alpha, int beta) const;

public:
    DiamondAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
