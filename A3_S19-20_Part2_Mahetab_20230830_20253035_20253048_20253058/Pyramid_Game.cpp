#include "Pyramid_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

// ==================== PyramidBoard ====================

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, BLOCKED) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (is_pyramid_cell(r, c)) board[r][c] = BLANK;
        }
    }
}

bool PyramidBoard::is_pyramid_cell(int x, int y) {
    if (x == 0) return y == 2;
    if (x == 1) return y >= 1 && y <= 3;
    if (x == 2) return y >= 0 && y <= 4;
    return false;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!is_pyramid_cell(x, y) || board[x][y] != BLANK) return false;
    if (sym != 'X' && sym != 'O') return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!is_pyramid_cell(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    static constexpr int LINES[7][3][2] = {
        {{1,1},{1,2},{1,3}},                         // row 1
        {{2,0},{2,1},{2,2}}, {{2,1},{2,2},{2,3}}, {{2,2},{2,3},{2,4}}, // row 2
        {{0,2},{1,2},{2,2}},                         // vertical col 2
        {{0,2},{1,1},{2,0}},                         // left diagonal
        {{0,2},{1,3},{2,4}}                          // right diagonal
    };

    for (const auto& line : LINES) {
        if (board[line[0][0]][line[0][1]] == s &&
            board[line[1][0]][line[1][1]] == s &&
            board[line[2][0]][line[2][1]] == s) {
            return true;
        }
    }
    return false;
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));

    // Center cells first for fast alpha-beta pruning
    static constexpr int ORDER[9][2] = {
        {1,2}, {2,2}, {0,2}, {1,1}, {1,3}, {2,1}, {2,3}, {2,0}, {2,4}
    };
    for (const auto& pos : ORDER) {
        if (board[pos[0]][pos[1]] == BLANK) {
            moves.emplace_back(pos[0], pos[1], sym);
        }
    }
    return moves;
}

// ==================== PyramidAIPlayer ====================

PyramidAIPlayer::PyramidAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name),
                        static_cast<char>(std::toupper(static_cast<unsigned char>(symbol))),
                        bgf::PlayerType::AI),
      self_probe("AI", this->symbol, bgf::PlayerType::AI),
      opp_probe("Opp", (this->symbol == 'X') ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

char PyramidAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int PyramidAIPlayer::minimax(bgf::Board<char>& sim, int depth, bool is_maximizing, int alpha, int beta) const {
    if (sim.is_win(self_probe)) return 100 - depth;
    if (sim.is_win(opp_probe)) return depth - 100;
    if (sim.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : sim.get_valid_moves(this->symbol)) {
            sim.update_board(m);
            best = std::max(best, minimax(sim, depth + 1, false, alpha, beta));
            sim.undo_move(m);
            alpha = std::max(alpha, best);
            if (alpha >= beta) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : sim.get_valid_moves(opponent_symbol())) {
            sim.update_board(m);
            best = std::min(best, minimax(sim, depth + 1, true, alpha, beta));
            sim.undo_move(m);
            beta = std::min(beta, best);
            if (alpha >= beta) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> PyramidAIPlayer::choose_move() {
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim = base->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = moves.front();
    int alpha = std::numeric_limits<int>::min();
    const int beta = std::numeric_limits<int>::max();

    for (const auto& m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, 0, false, alpha, beta);
        sim->undo_move(m);
        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

// ==================== PyramidConsoleUI ====================

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() != 3 || matrix[0].size() != 5) {
        bgf::ConsoleUI<char>::display_board_matrix(matrix);
        return;
    }

    auto cell_char = [&](int r, int c) {
        return (matrix[r][c] == ' ') ? '.' : matrix[r][c];
    };

    std::cout << "\n            +-------+\n";
    std::cout << "   Row 0    | 0,2:" << cell_char(0, 2) << " |\n";
    std::cout << "      +-----+-------+-----+\n";
    std::cout << "Row 1 |1,1:" << cell_char(1, 1) << "| 1,2:" << cell_char(1, 2)
              << " |1,3:" << cell_char(1, 3) << "|\n";
    std::cout << "+-----+-----+-------+-----+-----+\n";
    std::cout << "|2,0:" << cell_char(2, 0) << "|2,1:" << cell_char(2, 1)
              << "| 2,2:" << cell_char(2, 2) << " |2,3:" << cell_char(2, 3)
              << "|2,4:" << cell_char(2, 4) << "| (Row 2)\n";
    std::cout << "+-----+-----+-------+-----+-----+\n\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::AI:
            return std::make_shared<PyramidAIPlayer>(name, sym);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " ('" << player.get_symbol()
              << "'), enter pyramid cell row and col (e.g. 0 2, 1 1..3, 2 0..4): ";
    while (!(std::cin >> x >> y) || !PyramidBoard::is_pyramid_cell(x, y)) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid pyramid cell. Enter row (0-2) and valid col: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
