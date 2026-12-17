#include "WordXO_Game.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

// ==================== Dictionary ====================

std::shared_ptr<const WordSet> load_dictionary(const std::string& path) {
    auto words = std::make_shared<WordSet>();
    std::ifstream in(path);
    std::string line;

    while (std::getline(in, line)) {
        std::string w;
        for (char ch : line) {
            if (std::isalpha(static_cast<unsigned char>(ch)))
                w += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
        if (w.size() == 3) words->insert(w);
    }
    return words;
}

// ==================== WordXOBoard ====================

namespace {
    // The 8 winning lines of a 3x3 grid, as (row, col) triples
    constexpr int LINES[8][3][2] = {
        {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},   // rows
        {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},   // columns
        {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}                         // diagonals
    };
}

WordXOBoard::WordXOBoard(std::shared_ptr<const WordSet> dictionary)
    : bgf::Board<char>(3, 3, BLANK), dict(std::move(dictionary)) {
}

bool WordXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
    if (!std::isalpha(static_cast<unsigned char>(letter))) return false;

    board[x][y] = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    ++n_moves;
    return true;
}

bool WordXOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordXOBoard::is_word(char a, char b, char c) const {
    if (!dict || a == BLANK || b == BLANK || c == BLANK) return false;
    std::string forward{ a, b, c };
    std::string backward{ c, b, a };
    return dict->count(forward) > 0 || dict->count(backward) > 0;
}

bool WordXOBoard::is_win(const bgf::Player<char>&) const {
    for (const auto& line : LINES) {
        if (is_word(board[line[0][0]][line[0][1]],
                    board[line[1][0]][line[1][1]],
                    board[line[2][0]][line[2][1]])) {
            return true;
        }
    }
    return false;
}

bool WordXOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordXOBoard::clone() const {
    return std::make_unique<WordXOBoard>(*this);
}

std::vector<bgf::Move<char>> WordXOBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 26);

    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                for (char letter = 'A'; letter <= 'Z'; ++letter)
                    moves.emplace_back(i, j, letter);
    return moves;
}

// ==================== WordXOAIPlayer ====================

WordXOAIPlayer::WordXOAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

std::optional<bgf::Move<char>> WordXOAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim = board->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    // 1. Take an immediate win if one exists.
    for (const auto& m : moves) {
        sim->update_board(m);
        bool wins = sim->is_win(*this);
        sim->undo_move(m);
        if (wins) return m;
    }

    // 2. Otherwise keep only moves after which the opponent has no winning reply.
    std::vector<bgf::Move<char>> safe;
    for (const auto& m : moves) {
        sim->update_board(m);

        bool opponent_can_win = false;
        if (sim->get_n_moves() < 9) {
            for (const auto& reply : sim->get_valid_moves(this->symbol)) {
                sim->update_board(reply);
                bool wins = sim->is_win(*this);
                sim->undo_move(reply);
                if (wins) { opponent_can_win = true; break; }
            }
        }

        sim->undo_move(m);
        if (!opponent_can_win) safe.push_back(m);
    }

    // 3. Pick randomly among the safe moves (or among all moves if every move loses).
    const auto& pool = safe.empty() ? moves : safe;
    std::uniform_int_distribution<int> dist(0, static_cast<int>(pool.size()) - 1);
    return pool[dist(rng)];
}

// ==================== WordXOConsoleUI ====================

WordXOConsoleUI::WordXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char seat) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, seat);
        case bgf::PlayerType::AI:
            return std::make_shared<WordXOAIPlayer>(name, seat);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, seat, bgf::PlayerType::HUMAN);
        }
    };

    // Letters are chosen per move, so the player "symbols" are only seat labels.
    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')
    };
}

std::optional<bgf::Move<char>> WordXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char letter;
    std::cout << "\n" << player.get_name()
        << ", enter row, column (0 to 2) and a letter (e.g. 1 2 T): ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2
           || !std::isalpha(static_cast<unsigned char>(letter))) {
        if (std::cin.eof()) return std::nullopt;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0-2), column (0-2) and a letter: ";
    }

    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return bgf::Move<char>(x, y, letter);
}
