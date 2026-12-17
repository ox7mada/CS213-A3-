#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class NumericalBoard : public bgf::Board<char> {
private:
    std::set<int> used_numbers;

public:
    NumericalBoard() : bgf::Board<char>(3, 3, ' ') {}

    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        char sym = move.get_symbol();

        if (!in_bounds(x, y) || board[x][y] != ' ')
            return false;

        if (sym < '1' || sym > '9')
            return false;

        int num = sym - '0';
        if (used_numbers.count(num))
            return false;

        bool is_p1 = (n_moves % 2 == 0);
        if (is_p1 && num % 2 == 0) return false;
        if (!is_p1 && num % 2 != 0) return false;

        board[x][y] = sym;
        used_numbers.insert(num);
        n_moves++;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        auto sum15 = [](char a, char b, char c) {
            if (a < '1' || a > '9' || b < '1' || b > '9' || c < '1' || c > '9')
                return false;
            return ((a - '0') + (b - '0') + (c - '0') == 15);
        };

        for (int i = 0; i < 3; ++i) {
            if (sum15(board[i][0], board[i][1], board[i][2])) return true;
            if (sum15(board[0][i], board[1][i], board[2][i])) return true;
        }
        if (sum15(board[0][0], board[1][1], board[2][2])) return true;
        if (sum15(board[0][2], board[1][1], board[2][0])) return true;

        return false;
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        return (n_moves == 9 && !is_win(player));
    }

    bool is_lose(const bgf::Player<char>& player) const override {
        return false;
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        bool is_p1 = (n_moves % 2 == 0);
        for (int num = (is_p1 ? 1 : 2); num <= 9; num += 2) {
            if (used_numbers.count(num)) continue;
            char dig_char = static_cast<char>('0' + num);
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    if (board[i][j] == ' ')
                        moves.emplace_back(i, j, dig_char);
                }
            }
        }
        return moves;
    }
};

class NumericalConsoleUI : public bgf::ConsoleUI<char> {
public:
    NumericalConsoleUI() : bgf::ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
        std::string labels[2] = { "Player 1 (Odd: 1,3,5,7,9)", "Player 2 (Even: 2,4,6,8)" };
        char default_syms[2] = { '1', '2' };

        for (int i = 0; i < 2; ++i) {
            std::string name = prompt_player_name(labels[i]);
            std::cout << "Choose " << labels[i] << " type:\n"
                      << "1. Human\n"
                      << "2. Random Computer\n> ";
            int choice = 1;
            while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid choice. Enter 1 or 2: ";
            }

            if (choice == 2) {
                players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, default_syms[i]);
            } else {
                players[i] = std::make_shared<bgf::Player<char>>(name, default_syms[i], bgf::PlayerType::HUMAN);
            }
        }
        return players;
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int x, y, num;
        std::cout << player.get_name() << " - Enter row (0-2), col (0-2), and digit (1-9): ";
        if (!(std::cin >> x >> y >> num)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        if (num < 1 || num > 9) return std::nullopt;
        return bgf::Move<char>(x, y, static_cast<char>('0' + num));
    }
};
