#include "FiveByFive_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

// ==================== FiveByFiveBoard ====================

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
}

int FiveByFiveBoard::count_three_in_a_row(char sym) const {
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(sym)));
    int count = 0;

    static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (board[r][c] != s) continue;
            for (const auto& d : DIRS) {
                int r2 = r + 2 * d[0];
                int c2 = c + 2 * d[1];
                if (in_bounds(r2, c2) &&
                    board[r + d[0]][c + d[1]] == s &&
                    board[r2][c2] == s) {
                    ++count;
                }
            }
        }
    }
    return count;
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    if (n_moves >= MAX_MOVES) return false;

    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (sym != 'X' && sym != 'O') return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    char opp = (s == 'X') ? 'O' : 'X';
    return count_three_in_a_row(s) > count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    char opp = (s == 'X') ? 'O' : 'X';
    return count_three_in_a_row(s) < count_three_in_a_row(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(player.get_symbol())));
    char opp = (s == 'X') ? 'O' : 'X';
    return count_three_in_a_row(s) == count_three_in_a_row(opp);
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= MAX_MOVES) return moves;

    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    moves.reserve(25 - n_moves);

    // Center-out ordering for stronger alpha-beta pruning
    static constexpr int ORDER[25][2] = {
        {2,2},
        {1,2},{2,1},{2,3},{3,2},
        {1,1},{1,3},{3,1},{3,3},
        {0,2},{2,0},{2,4},{4,2},
        {0,1},{0,3},{1,0},{1,4},{3,0},{3,4},{4,1},{4,3},
        {0,0},{0,4},{4,0},{4,4}
    };
    for (const auto& pos : ORDER) {
        if (board[pos[0]][pos[1]] == BLANK) {
            moves.emplace_back(pos[0], pos[1], sym);
        }
    }
    return moves;
}

// ==================== FiveByFiveAIPlayer ====================

FiveByFiveAIPlayer::FiveByFiveAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name),
                        static_cast<char>(std::toupper(static_cast<unsigned char>(symbol))),
                        bgf::PlayerType::AI) {
}

char FiveByFiveAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FiveByFiveAIPlayer::evaluate_board(const FiveByFiveBoard& b) const {
    const char ai = this->symbol;
    const char opp = opponent_symbol();
    const auto& grid = b.get_board_matrix();

    int score = (b.count_three_in_a_row(ai) - b.count_three_in_a_row(opp)) * 100;

    // Score open 2-in-a-row potential windows (2 marks + 1 blank)
    static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            for (const auto& d : DIRS) {
                int r2 = r + 2 * d[0];
                int c2 = c + 2 * d[1];
                if (!b.in_bounds(r2, c2)) continue;
                char a0 = grid[r][c], a1 = grid[r + d[0]][c + d[1]], a2 = grid[r2][c2];
                int ai_c = (a0 == ai) + (a1 == ai) + (a2 == ai);
                int opp_c = (a0 == opp) + (a1 == opp) + (a2 == opp);
                int blk_c = (a0 == ' ') + (a1 == ' ') + (a2 == ' ');
                if (ai_c == 2 && blk_c == 1) score += 12;
                else if (opp_c == 2 && blk_c == 1) score -= 12;
            }
        }
    }

    // Small positional bonus for central squares (involved in more 3-in-a-row lines)
    for (int r = 1; r <= 3; ++r) {
        for (int c = 1; c <= 3; ++c) {
            if (grid[r][c] == ai) score += (r == 2 && c == 2) ? 5 : 2;
            else if (grid[r][c] == opp) score -= (r == 2 && c == 2) ? 5 : 2;
        }
    }
    return score;
}

int FiveByFiveAIPlayer::minimax(FiveByFiveBoard& sim, int depth, int max_depth,
                                bool is_maximizing, int alpha, int beta) const {
    if (sim.get_n_moves() >= 24) {
        int diff = sim.count_three_in_a_row(this->symbol) - sim.count_three_in_a_row(opponent_symbol());
        return diff * 1000;
    }
    if (depth >= max_depth) {
        return evaluate_board(sim);
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : sim.get_valid_moves(this->symbol)) {
            sim.update_board(m);
            best = std::max(best, minimax(sim, depth + 1, max_depth, false, alpha, beta));
            sim.undo_move(m);
            alpha = std::max(alpha, best);
            if (alpha >= beta) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : sim.get_valid_moves(opponent_symbol())) {
            sim.update_board(m);
            best = std::min(best, minimax(sim, depth + 1, max_depth, true, alpha, beta));
            sim.undo_move(m);
            beta = std::min(beta, best);
            if (alpha >= beta) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FiveByFiveAIPlayer::choose_move() {
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = base->clone();
    auto* sim = dynamic_cast<FiveByFiveBoard*>(cloned.get());
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    int remaining = 24 - sim->get_n_moves();
    int max_depth = (remaining <= 5) ? remaining : (remaining <= 12 ? 4 : 3);

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = moves.front();
    int alpha = std::numeric_limits<int>::min();
    const int beta = std::numeric_limits<int>::max();

    for (const auto& m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, 1, max_depth, false, alpha, beta);
        sim->undo_move(m);
        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

// ==================== FiveByFiveConsoleUI ====================

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::AI:
            return std::make_shared<FiveByFiveAIPlayer>(name, sym);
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

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    if (const auto* fbf = dynamic_cast<const FiveByFiveBoard*>(player.get_board_ptr())) {
        std::cout << "Current 3-in-a-row Score -> X: " << fbf->count_three_in_a_row('X')
                  << " | O: " << fbf->count_three_in_a_row('O')
                  << " (Moves: " << fbf->get_n_moves() << "/24)\n";
    }

    int x, y;
    std::cout << player.get_name() << " ('" << player.get_symbol() << "'), enter row and col (0 to 4): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-4) and col (0-4): ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
