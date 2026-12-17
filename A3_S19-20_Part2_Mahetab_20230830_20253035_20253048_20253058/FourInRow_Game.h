#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Game #2: Four-in-a-Row (6x7)
 * -----------------------------
 * Players drop 'X' and 'O' marks into the lowest empty square of any column (0-6).
 * First player to connect 4 marks horizontally, vertically, or diagonally wins.
 */
class FourInRowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int ROWS = 6;
    static constexpr int COLS = 7;

    bool check_four(char s) const;

public:
    FourInRowBoard();

    int lowest_empty_row(int col) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourInRowAIPlayer : public bgf::Player<char> {
private:
    bgf::Player<char> self_probe;
    bgf::Player<char> opp_probe;
    static constexpr int MAX_DEPTH = 6;

    char opponent_symbol() const;
    int evaluate_board(const FourInRowBoard& b) const;
    int minimax(FourInRowBoard& sim, int depth, bool is_maximizing, int alpha, int beta) const;

public:
    FourInRowAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInRowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInRowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
