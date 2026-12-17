#include "Diamond_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

// ==================== DiamondBoard ====================

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(SIZE, SIZE, BLANK) {
}

bool DiamondBoard::has_line_of_length(char sym, int dir_idx, int target_len) const {
    static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    int dr = DIRS[dir_idx][0];
    int dc = DIRS[dir_idx][1];

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            int end_r = r + (target_len - 1) * dr;
            int end_c = c + (target_len - 1) * dc;
            if (!in_bounds(end_r, end_c)) continue;

            bool ok = true;
            for (int k = 0; k < target_len; ++k) {
                if (board[r + k * dr][c + k * dc] != sym) {
                    ok = false;
                    break;
                }
            }
            if (ok) return true;
        }
    }
    return false;
}

bool DiamondBoard::check_symbol_win(char sym) const {
    char s = static_cast<char>(std::toupper(static_cast<unsigned char>(sym)));
    std::array<bool, 4> len3{};
    std::array<bool, 4> len4{};

    for (int d = 0; d < 4; ++d) {
        len3[d] = has_line_of_length(s, d, 3);
        len4[d] = has_line_of_length(s, d, 4);
    }

    for (int d3 = 0; d3 < 4; ++d3) {
        if (!len3[d3]) continue;
        for (int d4 = 0; d4 < 4; ++d4) {
            if (d3 != d4 && len4[d4]) return true;
        }
    }
    return false;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (sym != 'X' && sym != 'O') return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    return check_symbol_win(player.get_symbol());
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == SIZE * SIZE && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(SIZE * SIZE - n_moves);
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));

    // Center-first ordering helps alpha-beta pruning on 5x5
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

// ==================== DiamondAIPlayer ====================

DiamondAIPlayer::DiamondAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name),
                        static_cast<char>(std::toupper(static_cast<unsigned char>(symbol))),
                        bgf::PlayerType::AI) {
}

char DiamondAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondAIPlayer::evaluate_board(const DiamondBoard& b) const {
    const char ai = this->symbol;
    const char opp = opponent_symbol();
    const auto& grid = b.get_board_matrix();

    static constexpr int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    auto score_player = [&](char sym) {
        int total = 0;
        std::array<int, 4> best_dir_4{};
        std::array<int, 4> best_dir_3{};

        for (int d = 0; d < 4; ++d) {
            int dr = DIRS[d][0], dc = DIRS[d][1];
            // Evaluate 4-cell windows
            for (int r = 0; r < 5; ++r) {
                for (int c = 0; c < 5; ++c) {
                    int er = r + 3 * dr, ec = c + 3 * dc;
                    if (!b.in_bounds(er, ec)) continue;
                    int own = 0, blocked = 0;
                    for (int k = 0; k < 4; ++k) {
                        char ch = grid[r + k * dr][c + k * dc];
                        if (ch == sym) ++own;
                        else if (ch != ' ') { ++blocked; break; }
                    }
                    if (!blocked) {
                        int w = (own == 4) ? 500 : (own == 3 ? 65 : (own == 2 ? 12 : (own == 1 ? 2 : 0)));
                        best_dir_4[d] = std::max(best_dir_4[d], w);
                        total += w / 2;
                    }
                }
            }
            // Evaluate 3-cell windows
            for (int r = 0; r < 5; ++r) {
                for (int c = 0; c < 5; ++c) {
                    int er = r + 2 * dr, ec = c + 2 * dc;
                    if (!b.in_bounds(er, ec)) continue;
                    int own = 0, blocked = 0;
                    for (int k = 0; k < 3; ++k) {
                        char ch = grid[r + k * dr][c + k * dc];
                        if (ch == sym) ++own;
                        else if (ch != ' ') { ++blocked; break; }
                    }
                    if (!blocked) {
                        int w = (own == 3) ? 200 : (own == 2 ? 18 : (own == 1 ? 3 : 0));
                        best_dir_3[d] = std::max(best_dir_3[d], w);
                        total += w / 3;
                    }
                }
            }
        }

        // Synergy bonus for combining strong 4-line potential and 3-line potential in different directions
        int max_synergy = 0;
        for (int d4 = 0; d4 < 4; ++d4) {
            for (int d3 = 0; d3 < 4; ++d3) {
                if (d3 != d4) {
                    max_synergy = std::max(max_synergy, best_dir_4[d4] + best_dir_3[d3]);
                }
            }
        }
        return total + max_synergy;
    };

    return score_player(ai) - score_player(opp);
}

int DiamondAIPlayer::minimax(DiamondBoard& sim, int depth, int max_depth,
                             bool is_maximizing, int alpha, int beta) const {
    if (sim.check_symbol_win(this->symbol)) return 100000 - depth;
    if (sim.check_symbol_win(opponent_symbol())) return depth - 100000;
    if (sim.get_n_moves() == 25) return 0;
    if (depth >= max_depth) return evaluate_board(sim);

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

std::optional<bgf::Move<char>> DiamondAIPlayer::choose_move() {
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = base->clone();
    auto* sim = dynamic_cast<DiamondBoard*>(cloned.get());
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    // 1. Immediate win
    for (const auto& m : moves) {
        sim->update_board(m);
        bool win_now = sim->check_symbol_win(this->symbol);
        sim->undo_move(m);
        if (win_now) return m;
    }

    // 2. Immediate block if opponent can win in 1 move
    for (const auto& m : sim->get_valid_moves(opponent_symbol())) {
        sim->update_board(m);
        bool opp_wins = sim->check_symbol_win(opponent_symbol());
        sim->undo_move(m);
        if (opp_wins) {
            return bgf::Move<char>(m.get_x(), m.get_y(), this->symbol);
        }
    }

    // 3. Alpha-beta minimax search
    int max_depth = (sim->get_n_moves() >= 14) ? 4 : 3;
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

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void DiamondConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() != 5 || matrix[0].size() != 5) {
        bgf::ConsoleUI<char>::display_board_matrix(matrix);
        return;
    }

    // Display the 5x5 grid rotated 45 degrees as a true diamond with (r,c) coordinates
    std::cout << "\n          Diamond 5x5 Board (coordinates row,col in 0..4)\n\n";
    for (int level = 0; level <= 8; ++level) {
        int count = (level <= 4) ? (level + 1) : (9 - level);
        int indent = (5 - count) * 4;
        std::cout << std::string(indent, ' ');
        for (int r = 0; r < 5; ++r) {
            int c = level - r;
            if (c >= 0 && c < 5) {
                char cell = (matrix[r][c] == ' ') ? '.' : matrix[r][c];
                std::cout << "[" << r << c << ":" << cell << "] ";
            }
        }
        std::cout << "\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondAIPlayer>(name, sym);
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

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " ('" << player.get_symbol()
              << "'), enter row and col (0 to 4): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-4) and col (0-4): ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
