#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <cctype>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <queue>
#include <string>
#include <utility>
#include <vector>

class InfinityBoard : public bgf::Board<char> {
private:
    std::queue<std::pair<int, int>> move_history;

    bool check_symbol_win(char s) const {
        for (int i = 0; i < 3; ++i) {
            if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true;
            if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true;
        }
        if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;
        if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;
        return false;
    }

public:
    InfinityBoard() : bgf::Board<char>(3, 3, ' ') {}

    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x();
        int y = move.get_y();
        char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

        if (!in_bounds(x, y) || board[x][y] != ' ')
            return false;

        board[x][y] = sym;
        move_history.push({x, y});
        n_moves++;

        if (!check_symbol_win(sym) && move_history.size() > 6) {
            auto oldest = move_history.front();
            move_history.pop();
            board[oldest.first][oldest.second] = ' ';
        }
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override {
        return check_symbol_win(player.get_symbol());
    }

    bool is_draw(const bgf::Player<char>& player) const override {
        return false;
    }

    bool is_lose(const bgf::Player<char>& player) const override {
        return false;
    }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (board[i][j] == ' ')
                    moves.emplace_back(i, j, symbol);
            }
        }
        return moves;
    }
};

class InfinityConsoleUI : public bgf::ConsoleUI<char> {
public:
    InfinityConsoleUI() : bgf::ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
        char symbols[2] = { 'X', 'O' };

        for (int i = 0; i < 2; ++i) {
            std::string label = std::string("Player ") + std::to_string(i + 1) + " (" + symbols[i] + ")";
            std::string name = prompt_player_name(label);
            std::cout << "Choose " << label << " type:\n"
                      << "1. Human\n"
                      << "2. Random Computer\n> ";
            int choice = 1;
            while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid choice. Enter 1 or 2: ";
            }

            if (choice == 2) {
                players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
            } else {
                players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
            }
        }
        return players;
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int x, y;
        std::cout << player.get_name() << " (" << player.get_symbol() << ") - Enter row (0-2) and col (0-2): ";
        if (!(std::cin >> x >> y)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return bgf::Move<char>(x, y, player.get_symbol());
    }
};
