#include "SUS_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>

// ==================== SUSBoard ====================

SUSBoard::SUSBoard(char first_player_symbol)
    : bgf::Board<char>(3, 3, BLANK),
      p1_symbol(static_cast<char>(std::toupper(static_cast<unsigned char>(first_player_symbol))) == 'U' ? 'U' : 'S') {
}

int SUSBoard::player_index(char sym) const {
    char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(sym)));
    return (upper == p1_symbol) ? 0 : 1;
}

int SUSBoard::count_sus_through(int x, int y) const {
    auto is_sus = [](char a, char b, char c) {
        return a == 'S' && b == 'U' && c == 'S';
    };

    int count = 0;
    if (is_sus(board[x][0], board[x][1], board[x][2])) ++count;
    if (is_sus(board[0][y], board[1][y], board[2][y])) ++count;
    if (x == y && is_sus(board[0][0], board[1][1], board[2][2])) ++count;
    if (x + y == 2 && is_sus(board[0][2], board[1][1], board[2][0])) ++count;
    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (sym != 'S' && sym != 'U') return false;

    int turn_idx = n_moves % 2;
    char expected = (turn_idx == 0) ? get_p1_symbol() : get_p2_symbol();
    if (sym != expected) return false;

    board[x][y] = sym;
    int delta = count_sus_through(x, y);
    scores[turn_idx] += delta;
    move_score_deltas.push_back(delta);
    ++n_moves;
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK || move_score_deltas.empty()) return false;

    --n_moves;
    int turn_idx = n_moves % 2;
    scores[turn_idx] -= move_score_deltas.back();
    move_score_deltas.pop_back();
    board[x][y] = BLANK;
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    int idx = player_index(player.get_symbol());
    return scores[idx] > scores[1 - idx];
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    int idx = player_index(player.get_symbol());
    return scores[idx] < scores[1 - idx];
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && scores[0] == scores[1];
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 9) return moves;

    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol)));
    moves.reserve(9 - n_moves);
    // Order center and corners before edges to aid alpha-beta pruning
    static constexpr int ORDER[9][2] = {
        {1,1}, {0,0}, {0,2}, {2,0}, {2,2}, {0,1}, {1,0}, {1,2}, {2,1}
    };
    for (const auto& pos : ORDER) {
        if (board[pos[0]][pos[1]] == BLANK) {
            moves.emplace_back(pos[0], pos[1], sym);
        }
    }
    return moves;
}

int SUSBoard::get_score(int player_idx) const {
    if (player_idx < 0 || player_idx > 1) return 0;
    return scores[player_idx];
}

// ==================== SUSAIPlayer ====================

SUSAIPlayer::SUSAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name),
                        static_cast<char>(std::toupper(static_cast<unsigned char>(symbol))),
                        bgf::PlayerType::AI) {
}

char SUSAIPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSAIPlayer::minimax(SUSBoard& sim, int depth, bool is_maximizing, int alpha, int beta) const {
    if (sim.get_n_moves() == 9) {
        int ai_idx = (this->symbol == sim.get_p1_symbol()) ? 0 : 1;
        int diff = sim.get_score(ai_idx) - sim.get_score(1 - ai_idx);
        if (diff > 0) return diff * 100 + (20 - depth);
        if (diff < 0) return diff * 100 - (20 - depth);
        return 0;
    }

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

std::optional<bgf::Move<char>> SUSAIPlayer::choose_move() {
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = base->clone();
    auto* sim = dynamic_cast<SUSBoard*>(cloned.get());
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

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSAIPlayer>(name, sym);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 ('S')", 'S'),
        create_player("Player 2 ('U')", 'U')
    };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    if (const auto* sus = dynamic_cast<const SUSBoard*>(player.get_board_ptr())) {
        std::cout << "Current SUS Score -> " << sus->get_p1_symbol() << ": " << sus->get_score(0)
                  << " | " << sus->get_p2_symbol() << ": " << sus->get_score(1) << "\n";
    }

    int x, y;
    std::cout << player.get_name() << " ('" << player.get_symbol() << "'), enter row and col (0 to 2): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2) and col (0-2): ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
