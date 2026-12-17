#include "FourInRow_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

// ==================== FourInRowBoard ====================

FourInRowBoard::FourInRowBoard()
    : bgf::Board<char>(ROWS, COLS, BLANK) {
}

int FourInRowBoard::lowest_empty_row(int col) const {
    if (col < 0 || col >= COLS) return -1;
    for (int r = ROWS - 1; r >= 0; --r) {
        if (board[r][col] == BLANK) return r;
    }
    return -1;
}

bool FourInRowBoard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (col < 0 || col >= COLS) return false;
    if (sym != 'X' && sym != 'O') return false;

    int row = lowest_empty_row(col);
    if (row < 0) return false;

    board[row][col] = sym;
    ++n_moves;
    return true;
}

bool FourInRowBoard::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= COLS) return false;

    for (int r = 0; r < ROWS; ++r) {
        if (board[r][col] != BLANK) {
            board[r][col] = BLANK;
            --n_moves;
            return true;
        }
    }
    return false;
}

bool FourInRowBoard::check_four(char s) const {
    static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (board[r][c] != s) continue;
            for (const auto& d : DIRS) {
                int r3 = r + 3 * d[0];
                int c3 = c + 3 * d[1];
                if (!in_bounds(r3, c3)) continue;
                if (board[r + d[0]][c + d[1]] == s &&
                    board[r + 2 * d[0]][c + 2 * d[1]] == s &&
                    board[r3][c3] == s) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourInRowBoard::is_win(const bgf::Player<char>& player) const {
    return check_four(static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol()))));
}

bool FourInRowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == ROWS * COLS && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourInRowBoard::clone() const {
    return std::make_unique<FourInRowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {
    static constexpr int COL_ORDER[7] = { 3, 2, 4, 1, 5, 0, 6 };
    std::vector<bgf::Move<char>> moves;
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));

    for (int c : COL_ORDER) {
        int r = lowest_empty_row(c);
        if (r >= 0) {
            moves.emplace_back(r, c, sym);
        }
    }
    return moves;
}

// ==================== FourInRowAIPlayer ====================

FourInRowAIPlayer::FourInRowAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name),
                        static_cast<char>(std::toupper(static_cast<unsigned char>(symbol))),
                        bgf::PlayerType::AI),
      self_probe("AI", this->symbol, bgf::PlayerType::AI),
      opp_probe("Opp", (this->symbol == 'X') ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

char FourInRowAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourInRowAIPlayer::evaluate_board(const FourInRowBoard& b) const {
    const auto& grid = b.get_board_matrix();
    const char ai = this->symbol;
    const char opp = opponent_symbol();
    int score = 0;

    // Prefer center column control
    for (int r = 0; r < 6; ++r) {
        if (grid[r][3] == ai) score += 6;
        else if (grid[r][3] == opp) score -= 6;
    }

    auto score_window = [&](char c0, char c1, char c2, char c3) {
        int ai_cnt = (c0 == ai) + (c1 == ai) + (c2 == ai) + (c3 == ai);
        int opp_cnt = (c0 == opp) + (c1 == opp) + (c2 == opp) + (c3 == opp);
        int blank_cnt = (c0 == ' ') + (c1 == ' ') + (c2 == ' ') + (c3 == ' ');

        if (ai_cnt > 0 && opp_cnt > 0) return;
        if (ai_cnt == 3 && blank_cnt == 1) score += 60;
        else if (ai_cnt == 2 && blank_cnt == 2) score += 10;
        else if (opp_cnt == 3 && blank_cnt == 1) score -= 75;
        else if (opp_cnt == 2 && blank_cnt == 2) score -= 12;
    };

    static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 7; ++c) {
            for (const auto& d : DIRS) {
                int r3 = r + 3 * d[0];
                int c3 = c + 3 * d[1];
                if (!b.in_bounds(r3, c3)) continue;
                score_window(grid[r][c],
                             grid[r + d[0]][c + d[1]],
                             grid[r + 2 * d[0]][c + 2 * d[1]],
                             grid[r3][c3]);
            }
        }
    }
    return score;
}

int FourInRowAIPlayer::minimax(FourInRowBoard& sim, int depth, bool is_maximizing, int alpha, int beta) const {
    if (sim.is_win(self_probe)) return 100000 - depth;
    if (sim.is_win(opp_probe)) return depth - 100000;
    if (sim.is_draw(self_probe)) return 0;
    if (depth >= MAX_DEPTH) return evaluate_board(sim);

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

std::optional<bgf::Move<char>> FourInRowAIPlayer::choose_move() {
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = base->clone();
    auto* sim = dynamic_cast<FourInRowBoard*>(cloned.get());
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

// ==================== FourInRowConsoleUI ====================

FourInRowConsoleUI::FourInRowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInRowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInRowAIPlayer>(name, sym);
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

std::optional<bgf::Move<char>> FourInRowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << player.get_name() << " ('" << player.get_symbol() << "'), enter column (0 to 6): ";
    while (!(std::cin >> col) || col < 0 || col > 6) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid column. Enter a number from 0 to 6: ";
    }

    int target_row = 0;
    if (const auto* fir = dynamic_cast<const FourInRowBoard*>(player.get_board_ptr())) {
        int r = fir->lowest_empty_row(col);
        if (r < 0) return std::nullopt;
        target_row = r;
    }
    return bgf::Move<char>(target_row, col, player.get_symbol());
}
