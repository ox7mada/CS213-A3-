#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Game #1: SUS (3x3)
 * ------------------
 * Player 1 places 'S' and Player 2 places 'U' (each player keeps their letter).
 * Whenever a move completes one or more "S-U-S" lines (row, column, or diagonal),
 * that player scores 1 point per sequence formed.
 * When the 3x3 board is full (9 moves), the player with more points wins.
 */
class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    char p1_symbol;
    std::array<int, 2> scores{ 0, 0 };
    std::vector<int> move_score_deltas;

    int player_index(char sym) const;
    int count_sus_through(int x, int y) const;

public:
    explicit SUSBoard(char first_player_symbol = 'S');

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(int player_idx) const;
    char get_p1_symbol() const { return p1_symbol; }
    char get_p2_symbol() const { return (p1_symbol == 'S') ? 'U' : 'S'; }
};

class SUSAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(SUSBoard& sim, int depth, bool is_maximizing, int alpha, int beta) const;

public:
    SUSAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
public:
    SUSConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
