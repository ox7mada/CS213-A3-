#include "FourByFour_Game.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <limits>

// ==================== FourByFourBoard ====================

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
    // Standard 4x4 starting setup
    board[0] = { 'O', 'X', 'O', 'X' };
    board[3] = { 'X', 'O', 'X', 'O' };
}

bool FourByFourBoard::has_three_in_a_row(char sym) const {
    static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (board[r][c] != sym) continue;
            for (const auto& d : DIRS) {
                int r2 = r + 2 * d[0];
                int c2 = c + 2 * d[1];
                if (in_bounds(r2, c2) &&
                    board[r + d[0]][c + d[1]] == sym &&
                    board[r2][c2] == sym) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    auto orig = *move.get_origin();
    int fx = orig.first;
    int fy = orig.second;
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (sym != 'X' && sym != 'O') return false;
    if (board[fx][fy] != sym || board[tx][ty] != BLANK) return false;
    if (std::abs(tx - fx) + std::abs(ty - fy) != 1) return false;

    board[fx][fy] = BLANK;
    board[tx][ty] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    auto orig = *move.get_origin();
    int fx = orig.first;
    int fy = orig.second;
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[tx][ty] != sym || board[fx][fy] != BLANK) return false;

    board[tx][ty] = BLANK;
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three_in_a_row(static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol()))));
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    char opp = (s == 'X') ? 'O' : 'X';
    return n_moves >= MAX_DRAW_MOVES || get_valid_moves(opp).empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    static constexpr int DIRS[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };

    for (int fx = 0; fx < SIZE; ++fx) {
        for (int fy = 0; fy < SIZE; ++fy) {
            if (board[fx][fy] != sym) continue;
            for (const auto& d : DIRS) {
                int tx = fx + d[0];
                int ty = fy + d[1];
                if (in_bounds(tx, ty) && board[tx][ty] == BLANK) {
                    moves.emplace_back(tx, ty, sym, fx, fy);
                }
            }
        }
    }
    return moves;
}

// ==================== FourByFourAIPlayer ====================

FourByFourAIPlayer::FourByFourAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name),
                        static_cast<char>(std::toupper(static_cast<unsigned char>(symbol))),
                        bgf::PlayerType::AI),
      self_probe("AI", this->symbol, bgf::PlayerType::AI),
      opp_probe("Opp", (this->symbol == 'X') ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

char FourByFourAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourByFourAIPlayer::evaluate_board(const FourByFourBoard& b) const {
    const char ai = this->symbol;
    const char opp = opponent_symbol();
    const auto& grid = b.get_board_matrix();
    int score = 0;

    // Central 2x2 cells participate in the most 3-in-a-row alignments
    for (int r = 1; r <= 2; ++r) {
        for (int c = 1; c <= 2; ++c) {
            if (grid[r][c] == ai) score += 8;
            else if (grid[r][c] == opp) score -= 8;
        }
    }

    static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            for (const auto& d : DIRS) {
                int r2 = r + 2 * d[0], c2 = c + 2 * d[1];
                if (!b.in_bounds(r2, c2)) continue;
                char c0 = grid[r][c], c1 = grid[r + d[0]][c + d[1]], c3 = grid[r2][c2];
                int ai_cnt = (c0 == ai) + (c1 == ai) + (c3 == ai);
                int opp_cnt = (c0 == opp) + (c1 == opp) + (c3 == opp);
                int blk_cnt = (c0 == ' ') + (c1 == ' ') + (c3 == ' ');
                if (ai_cnt == 2 && blk_cnt == 1) score += 25;
                else if (opp_cnt == 2 && blk_cnt == 1) score -= 28;
            }
        }
    }
    return score;
}

int FourByFourAIPlayer::minimax(FourByFourBoard& sim, int depth, bool is_maximizing, int alpha, int beta) const {
    if (sim.is_win(self_probe)) return 10000 - depth;
    if (sim.is_win(opp_probe)) return depth - 10000;
    if (depth >= MAX_DEPTH) return evaluate_board(sim);

    char active_sym = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim.get_valid_moves(active_sym);
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            sim.update_board(m);
            best = std::max(best, minimax(sim, depth + 1, false, alpha, beta));
            sim.undo_move(m);
            alpha = std::max(alpha, best);
            if (alpha >= beta) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            sim.update_board(m);
            best = std::min(best, minimax(sim, depth + 1, true, alpha, beta));
            sim.undo_move(m);
            beta = std::min(beta, best);
            if (alpha >= beta) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourAIPlayer::choose_move() {
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = base->clone();
    auto* sim = dynamic_cast<FourByFourBoard*>(cloned.get());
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

// ==================== FourByFourConsoleUI ====================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourAIPlayer>(name, sym);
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

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << player.get_name() << " ('" << player.get_symbol()
              << "'), enter from_row from_col to_row to_col (0 to 3): ";
    while (!(std::cin >> fx >> fy >> tx >> ty) ||
           fx < 0 || fx > 3 || fy < 0 || fy > 3 ||
           tx < 0 || tx > 3 || ty < 0 || ty > 3) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter 4 numbers (0-3): from_row from_col to_row to_col: ";
    }
    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}
