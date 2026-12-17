#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS_Game.h"
#include "FourInRow_Game.h"
#include "FiveByFive_Game.h"
#include "WordXO_Game.h"
#include "Misere_Game.h"
#include "Diamond_Game.h"
#include "FourByFour_Game.h"
#include "Pyramid_Game.h"
#include "Numerical_TTT.h"
#include "Infinity_TTT.h"
#include "Memory_TTT.h"

namespace {

    enum GameId {
        GAME_SUS = 0,
        GAME_FOUR_IN_ROW,
        GAME_FIVE_BY_FIVE,
        GAME_WORD_XO,
        GAME_MISERE,
        GAME_DIAMOND,
        GAME_FOUR_BY_FOUR,
        GAME_PYRAMID,
        GAME_NUMERICAL,
        GAME_INFINITY,
        GAME_MEMORY,
        GAME_CLASSIC_XO,
        GAME_COUNT
    };

    constexpr int IDC_GAME_COMBO   = 10;
    constexpr int IDC_P1_COMBO     = 11;
    constexpr int IDC_P2_COMBO     = 12;
    constexpr int IDC_NEW_GAME_BTN = 13;
    constexpr int IDC_INPUT_COMBO  = 14;
    constexpr int IDC_CELL_BASE    = 100;
    constexpr UINT_PTR TIMER_AI_ID = 1;

    constexpr int MAX_ROWS = 6;
    constexpr int MAX_COLS = 7;

    struct AppState {
        std::unique_ptr<bgf::GameEngine<char>> engine;
        std::shared_ptr<bgf::Board<char>> board;
        std::shared_ptr<const WordSet> word_dict;

        GameId active_game = GAME_SUS;
        int grid_rows = 3;
        int grid_cols = 3;
        bool game_over_notified = false;

        // Used for 4x4 piece-sliding selection
        std::optional<std::pair<int, int>> selected_origin;

        // Win32 handles
        HWND hwnd = nullptr;
        HWND game_combo = nullptr;
        HWND p1_combo = nullptr;
        HWND p2_combo = nullptr;
        HWND new_game_btn = nullptr;
        HWND input_label = nullptr;
        HWND input_combo = nullptr;
        HWND status_label = nullptr;
        HWND substatus_label = nullptr;
        HWND cells[MAX_ROWS][MAX_COLS]{};

        HFONT ui_font = nullptr;
        HFONT bold_font = nullptr;
        HFONT cell_font_lg = nullptr;
        HFONT cell_font_md = nullptr;
        HFONT cell_font_sm = nullptr;
    };

    AppState g_app;

    bool is_group_game(GameId id) {
        return id == GAME_NUMERICAL || id == GAME_INFINITY || id == GAME_MEMORY;
    }

    const char* game_title(GameId id) {
        switch (id) {
        case GAME_SUS:          return "#1 SUS (3x3)";
        case GAME_FOUR_IN_ROW:  return "#2 Four-in-a-Row (6x7)";
        case GAME_FIVE_BY_FIVE: return "#3 5x5 Tic-Tac-Toe";
        case GAME_WORD_XO:      return "#4 Word Tic-Tac-Toe (3x3)";
        case GAME_MISERE:       return "#5 Misere Tic-Tac-Toe (3x3)";
        case GAME_DIAMOND:      return "#6 Diamond Tic-Tac-Toe (5x5)";
        case GAME_FOUR_BY_FOUR: return "#7 4x4 Tic-Tac-Toe (Slide)";
        case GAME_PYRAMID:      return "#8 Pyramid Tic-Tac-Toe";
        case GAME_NUMERICAL:    return "#9 Numerical Tic-Tac-Toe (Group)";
        case GAME_INFINITY:     return "#11 Infinity Tic-Tac-Toe (Group)";
        case GAME_MEMORY:       return "#13 Memory Tic-Tac-Toe (Group)";
        case GAME_CLASSIC_XO:   return "Classic 3x3 X-O";
        default:                return "Game";
        }
    }

    void populate_player_combo(HWND combo, bool allow_ai, int default_sel) {
        SendMessageA(combo, CB_RESETCONTENT, 0, 0);
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"Human");
        SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"Random Bot");
        if (allow_ai) {
            SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)"Smart AI");
        }
        int count = static_cast<int>(SendMessageA(combo, CB_GETCOUNT, 0, 0));
        if (default_sel >= count) default_sel = count - 1;
        SendMessageA(combo, CB_SETCURSEL, default_sel, 0);
    }

    bgf::PlayerType combo_to_player_type(HWND combo, bool allow_ai) {
        int sel = static_cast<int>(SendMessageA(combo, CB_GETCURSEL, 0, 0));
        if (sel == 1) return bgf::PlayerType::RANDOM;
        if (sel == 2 && allow_ai) return bgf::PlayerType::AI;
        return bgf::PlayerType::HUMAN;
    }

    std::shared_ptr<bgf::Player<char>> make_player(GameId id, const std::string& name,
                                                   char sym, bgf::PlayerType type) {
        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        }
        if (type == bgf::PlayerType::AI && !is_group_game(id)) {
            switch (id) {
            case GAME_SUS:          return std::make_shared<SUSAIPlayer>(name, sym);
            case GAME_FOUR_IN_ROW:  return std::make_shared<FourInRowAIPlayer>(name, sym);
            case GAME_FIVE_BY_FIVE: return std::make_shared<FiveByFiveAIPlayer>(name, sym);
            case GAME_WORD_XO:      return std::make_shared<WordXOAIPlayer>(name, sym);
            case GAME_MISERE:       return std::make_shared<MisereAIPlayer>(name, sym);
            case GAME_DIAMOND:      return std::make_shared<DiamondAIPlayer>(name, sym);
            case GAME_FOUR_BY_FOUR: return std::make_shared<FourByFourAIPlayer>(name, sym);
            case GAME_PYRAMID:      return std::make_shared<PyramidAIPlayer>(name, sym);
            case GAME_CLASSIC_XO:   return std::make_shared<XOMinimaxPlayer>(name, sym);
            default: break;
            }
        }
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    }

    void refresh_auxiliary_input() {
        if (!g_app.engine) return;
        bool in_progress = (g_app.engine->get_status() == bgf::GameStatus::IN_PROGRESS);
        bool is_human = in_progress &&
            (g_app.engine->get_current_player().get_type() == bgf::PlayerType::HUMAN);

        if (g_app.active_game == GAME_WORD_XO) {
            SetWindowTextA(g_app.input_label, "Letter (A-Z):");
            ShowWindow(g_app.input_label, SW_SHOW);
            ShowWindow(g_app.input_combo, SW_SHOW);

            if (SendMessageA(g_app.input_combo, CB_GETCOUNT, 0, 0) != 26) {
                SendMessageA(g_app.input_combo, CB_RESETCONTENT, 0, 0);
                for (char ch = 'A'; ch <= 'Z'; ++ch) {
                    char buf[2] = { ch, '\0' };
                    SendMessageA(g_app.input_combo, CB_ADDSTRING, 0, (LPARAM)buf);
                }
                SendMessageA(g_app.input_combo, CB_SETCURSEL, 0, 0);
            }
            EnableWindow(g_app.input_combo, is_human ? TRUE : FALSE);
        }
        else if (g_app.active_game == GAME_NUMERICAL) {
            SetWindowTextA(g_app.input_label, "Digit:");
            ShowWindow(g_app.input_label, SW_SHOW);
            ShowWindow(g_app.input_combo, SW_SHOW);

            SendMessageA(g_app.input_combo, CB_RESETCONTENT, 0, 0);
            if (g_app.board) {
                char sym = g_app.engine->get_current_player().get_symbol();
                std::set<int> digits;
                for (const auto& m : g_app.board->get_valid_moves(sym)) {
                    digits.insert(m.get_symbol() - '0');
                }
                for (int d : digits) {
                    char buf[2] = { static_cast<char>('0' + d), '\0' };
                    SendMessageA(g_app.input_combo, CB_ADDSTRING, 0, (LPARAM)buf);
                }
                if (!digits.empty()) {
                    SendMessageA(g_app.input_combo, CB_SETCURSEL, 0, 0);
                }
            }
            EnableWindow(g_app.input_combo, is_human ? TRUE : FALSE);
        }
        else {
            ShowWindow(g_app.input_label, SW_HIDE);
            ShowWindow(g_app.input_combo, SW_HIDE);
        }
    }

    void layout_board_buttons() {
        // Hide all cells first
        for (int r = 0; r < MAX_ROWS; ++r) {
            for (int c = 0; c < MAX_COLS; ++c) {
                ShowWindow(g_app.cells[r][c], SW_HIDE);
            }
        }

        const int area_left = 25;
        const int area_top = 148;
        const int area_width = 610;
        const int area_height = 470;

        if (g_app.active_game == GAME_DIAMOND) {
            // 45-degree rotated 5x5 diamond layout
            const int btn_w = 56;
            const int btn_h = 46;
            const int step_x = 62;
            const int step_y = 50;
            const int center_x = area_left + area_width / 2;

            for (int level = 0; level <= 8; ++level) {
                std::vector<std::pair<int, int>> row_cells;
                for (int r = 0; r < 5; ++r) {
                    int c = level - r;
                    if (c >= 0 && c < 5) row_cells.emplace_back(r, c);
                }
                int count = static_cast<int>(row_cells.size());
                int total_w = (count - 1) * step_x + btn_w;
                int start_x = center_x - total_w / 2;
                int y = area_top + level * step_y;

                for (int idx = 0; idx < count; ++idx) {
                    int r = row_cells[idx].first;
                    int c = row_cells[idx].second;
                    HWND cell = g_app.cells[r][c];
                    MoveWindow(cell, start_x + idx * step_x, y, btn_w, btn_h, TRUE);
                    SendMessageA(cell, WM_SETFONT, (WPARAM)g_app.cell_font_md, TRUE);
                    ShowWindow(cell, SW_SHOW);
                }
            }
            return;
        }

        if (g_app.active_game == GAME_PYRAMID) {
            const int btn_w = 96;
            const int btn_h = 96;
            const int gap = 10;
            const int step = btn_w + gap;
            const int total_w = 5 * btn_w + 4 * gap;
            const int start_x = area_left + (area_width - total_w) / 2;
            const int start_y = area_top + 60;

            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 5; ++c) {
                    if (!PyramidBoard::is_pyramid_cell(r, c)) continue;
                    HWND cell = g_app.cells[r][c];
                    MoveWindow(cell, start_x + c * step, start_y + r * step, btn_w, btn_h, TRUE);
                    SendMessageA(cell, WM_SETFONT, (WPARAM)g_app.cell_font_lg, TRUE);
                    ShowWindow(cell, SW_SHOW);
                }
            }
            return;
        }

        // Standard rectangular grid layout
        int rows = g_app.grid_rows;
        int cols = g_app.grid_cols;
        int gap = 8;
        int cell_size = std::min((area_width - (cols - 1) * gap) / cols,
                                 (area_height - (rows - 1) * gap) / rows);
        cell_size = std::min(cell_size, 125);

        int total_w = cols * cell_size + (cols - 1) * gap;
        int total_h = rows * cell_size + (rows - 1) * gap;
        int start_x = area_left + (area_width - total_w) / 2;
        int start_y = area_top + (area_height - total_h) / 2;

        HFONT font_to_use = (cell_size >= 100) ? g_app.cell_font_lg
                          : (cell_size >= 70 ? g_app.cell_font_md : g_app.cell_font_sm);

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                HWND cell = g_app.cells[r][c];
                MoveWindow(cell, start_x + c * (cell_size + gap),
                           start_y + r * (cell_size + gap),
                           cell_size, cell_size, TRUE);
                SendMessageA(cell, WM_SETFONT, (WPARAM)font_to_use, TRUE);
                ShowWindow(cell, SW_SHOW);
            }
        }
    }

    void update_screen() {
        if (!g_app.engine) return;

        const auto matrix = g_app.engine->get_board().get_display_matrix();
        bool is_over = (g_app.engine->get_status() != bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < g_app.grid_rows; ++r) {
            for (int c = 0; c < g_app.grid_cols; ++c) {
                if (g_app.active_game == GAME_PYRAMID && !PyramidBoard::is_pyramid_cell(r, c)) {
                    continue;
                }
                char ch = matrix[r][c];
                std::string text;
                if (g_app.selected_origin && g_app.selected_origin->first == r &&
                    g_app.selected_origin->second == c) {
                    text = std::string("[") + ch + "]";
                } else {
                    text = (ch == ' ') ? " " : std::string(1, ch);
                }
                SetWindowTextA(g_app.cells[r][c], text.c_str());
                EnableWindow(g_app.cells[r][c], !is_over);
            }
        }

        // Game-specific live info line
        std::string sub_info;
        if (g_app.active_game == GAME_SUS) {
            if (auto* sus = dynamic_cast<const SUSBoard*>(&g_app.engine->get_board())) {
                sub_info = std::string("SUS Score -> S: ") + std::to_string(sus->get_score(0)) +
                           "  |  U: " + std::to_string(sus->get_score(1));
            }
        } else if (g_app.active_game == GAME_FIVE_BY_FIVE) {
            if (auto* fbf = dynamic_cast<const FiveByFiveBoard*>(&g_app.engine->get_board())) {
                sub_info = "3-in-a-Row Score -> X: " + std::to_string(fbf->count_three_in_a_row('X')) +
                           "  |  O: " + std::to_string(fbf->count_three_in_a_row('O')) +
                           "  |  Moves: " + std::to_string(fbf->get_n_moves()) + "/24";
            }
        } else if (g_app.active_game == GAME_FOUR_BY_FOUR) {
            if (g_app.selected_origin) {
                sub_info = "Selected token at (" + std::to_string(g_app.selected_origin->first) +
                           ", " + std::to_string(g_app.selected_origin->second) +
                           ") - click an adjacent empty square to slide.";
            } else {
                sub_info = "Click one of your tokens, then click an adjacent empty square.";
            }
        } else if (g_app.active_game == GAME_MISERE) {
            sub_info = "Misere Rule: Avoid placing 3 of your marks in a row!";
        } else if (g_app.active_game == GAME_DIAMOND) {
            sub_info = "Win by forming a 3-line and a 4-line in different directions.";
        } else if (g_app.active_game == GAME_MEMORY) {
            sub_info = "Memory Mode: Placed marks stay hidden as '?' until game over.";
        } else if (g_app.active_game == GAME_INFINITY) {
            sub_info = "Infinity Mode: After 6 moves, oldest mark vanishes each turn.";
        } else if (g_app.active_game == GAME_WORD_XO) {
            sub_info = "Pick a letter (A-Z) above and click an empty cell to form a 3-letter word.";
        } else if (g_app.active_game == GAME_NUMERICAL) {
            sub_info = "P1 uses odd digits (1,3,5,7,9), P2 uses even (2,4,6,8). Sum 15 wins!";
        } else if (g_app.active_game == GAME_FOUR_IN_ROW) {
            sub_info = "Click any cell in a column to drop your mark to the lowest open row.";
        }
        SetWindowTextA(g_app.substatus_label, sub_info.c_str());

        if (is_over) {
            KillTimer(g_app.hwnd, TIMER_AI_ID);
            std::string msg = g_app.engine->get_status_message();
            SetWindowTextA(g_app.status_label, msg.c_str());
            refresh_auxiliary_input();
            if (!g_app.game_over_notified) {
                g_app.game_over_notified = true;
                MessageBoxA(g_app.hwnd, msg.c_str(), "Game Over", MB_OK | MB_ICONINFORMATION);
            }
        } else {
            const auto& cur = g_app.engine->get_current_player();
            std::string turn = "Turn: " + cur.get_name();
            if (g_app.active_game != GAME_NUMERICAL && g_app.active_game != GAME_WORD_XO) {
                turn += std::string(" ('") + cur.get_symbol() + "')";
            }
            SetWindowTextA(g_app.status_label, turn.c_str());
            refresh_auxiliary_input();

            if (cur.get_type() != bgf::PlayerType::HUMAN) {
                SetTimer(g_app.hwnd, TIMER_AI_ID, 220, nullptr);
            } else {
                KillTimer(g_app.hwnd, TIMER_AI_ID);
            }
        }
    }

    void start_selected_game() {
        KillTimer(g_app.hwnd, TIMER_AI_ID);
        g_app.selected_origin = std::nullopt;
        g_app.game_over_notified = false;

        int sel = static_cast<int>(SendMessageA(g_app.game_combo, CB_GETCURSEL, 0, 0));
        if (sel < 0 || sel >= GAME_COUNT) sel = 0;
        g_app.active_game = static_cast<GameId>(sel);

        bool allow_ai = !is_group_game(g_app.active_game);
        bgf::PlayerType t1 = combo_to_player_type(g_app.p1_combo, allow_ai);
        bgf::PlayerType t2 = combo_to_player_type(g_app.p2_combo, allow_ai);

        char sym1 = 'X', sym2 = 'O';
        std::string name1 = "Player 1", name2 = "Player 2";

        switch (g_app.active_game) {
        case GAME_SUS:
            g_app.board = std::make_shared<SUSBoard>('S');
            sym1 = 'S'; sym2 = 'U';
            name1 = (t1 == bgf::PlayerType::HUMAN) ? "Player S" : (t1 == bgf::PlayerType::AI ? "AI (S)" : "Bot (S)");
            name2 = (t2 == bgf::PlayerType::HUMAN) ? "Player U" : (t2 == bgf::PlayerType::AI ? "AI (U)" : "Bot (U)");
            break;
        case GAME_FOUR_IN_ROW:
            g_app.board = std::make_shared<FourInRowBoard>();
            break;
        case GAME_FIVE_BY_FIVE:
            g_app.board = std::make_shared<FiveByFiveBoard>();
            break;
        case GAME_WORD_XO:
            g_app.board = std::make_shared<WordXOBoard>(g_app.word_dict);
            sym1 = '1'; sym2 = '2';
            break;
        case GAME_MISERE:
            g_app.board = std::make_shared<MisereBoard>();
            break;
        case GAME_DIAMOND:
            g_app.board = std::make_shared<DiamondBoard>();
            break;
        case GAME_FOUR_BY_FOUR:
            g_app.board = std::make_shared<FourByFourBoard>();
            break;
        case GAME_PYRAMID:
            g_app.board = std::make_shared<PyramidBoard>();
            break;
        case GAME_NUMERICAL:
            g_app.board = std::make_shared<NumericalBoard>();
            sym1 = '1'; sym2 = '2';
            name1 = (t1 == bgf::PlayerType::HUMAN) ? "Player 1 (Odd)" : "Bot 1 (Odd)";
            name2 = (t2 == bgf::PlayerType::HUMAN) ? "Player 2 (Even)" : "Bot 2 (Even)";
            break;
        case GAME_INFINITY:
            g_app.board = std::make_shared<InfinityBoard>();
            break;
        case GAME_MEMORY:
            g_app.board = std::make_shared<MemoryBoard>();
            break;
        case GAME_CLASSIC_XO:
        default:
            g_app.board = std::make_shared<XOBoard>();
            break;
        }

        if (sym1 == 'X') {
            if (t1 == bgf::PlayerType::AI) name1 = "Smart AI (X)";
            else if (t1 == bgf::PlayerType::RANDOM) name1 = "Random Bot (X)";
            else name1 = "Player X";

            if (t2 == bgf::PlayerType::AI) name2 = "Smart AI (O)";
            else if (t2 == bgf::PlayerType::RANDOM) name2 = "Random Bot (O)";
            else name2 = "Player O";
        } else if (g_app.active_game == GAME_WORD_XO) {
            if (t1 == bgf::PlayerType::AI) name1 = "Smart AI 1";
            else if (t1 == bgf::PlayerType::RANDOM) name1 = "Random Bot 1";
            if (t2 == bgf::PlayerType::AI) name2 = "Smart AI 2";
            else if (t2 == bgf::PlayerType::RANDOM) name2 = "Random Bot 2";
        }

        g_app.grid_rows = g_app.board->get_rows();
        g_app.grid_cols = g_app.board->get_columns();

        auto p1 = make_player(g_app.active_game, name1, sym1, t1);
        auto p2 = make_player(g_app.active_game, name2, sym2, t2);
        g_app.engine = std::make_unique<bgf::GameEngine<char>>(
            g_app.board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{ p1, p2 }, nullptr);

        layout_board_buttons();
        update_screen();
    }

    char selected_combo_char() {
        int idx = static_cast<int>(SendMessageA(g_app.input_combo, CB_GETCURSEL, 0, 0));
        if (idx < 0) return ' ';
        char buf[16]{};
        SendMessageA(g_app.input_combo, CB_GETLBTEXT, idx, (LPARAM)buf);
        return buf[0];
    }

    void handle_cell_click(int r, int c) {
        if (!g_app.engine || g_app.engine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        const auto& cur = g_app.engine->get_current_player();
        if (cur.get_type() != bgf::PlayerType::HUMAN) return;

        if (g_app.active_game == GAME_FOUR_BY_FOUR) {
            char cell_val = g_app.board->get_cell(r, c);
            if (cell_val == cur.get_symbol()) {
                if (g_app.selected_origin && g_app.selected_origin->first == r &&
                    g_app.selected_origin->second == c) {
                    g_app.selected_origin = std::nullopt;
                } else {
                    g_app.selected_origin = std::make_pair(r, c);
                }
                update_screen();
                return;
            }
            if (!g_app.selected_origin) return;

            bgf::Move<char> move(r, c, cur.get_symbol(),
                                 g_app.selected_origin->first,
                                 g_app.selected_origin->second);
            if (g_app.engine->submit_move(move)) {
                g_app.selected_origin = std::nullopt;
                update_screen();
            }
            return;
        }

        char move_sym = cur.get_symbol();
        if (g_app.active_game == GAME_WORD_XO || g_app.active_game == GAME_NUMERICAL) {
            move_sym = selected_combo_char();
            if (move_sym == ' ' || move_sym == '\0') return;
        }

        if (g_app.engine->submit_move(bgf::Move<char>(r, c, move_sym))) {
            update_screen();
        }
    }

    LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (msg == WM_CREATE) {
            g_app.hwnd = hwnd;
            g_app.word_dict = load_dictionary("dic.txt");
            if (!g_app.word_dict || g_app.word_dict->empty()) {
                g_app.word_dict = load_dictionary("../dic.txt");
            }

            g_app.ui_font = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            g_app.bold_font = CreateFontA(17, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            g_app.cell_font_lg = CreateFontA(44, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                             DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            g_app.cell_font_md = CreateFontA(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                             DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            g_app.cell_font_sm = CreateFontA(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                             DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            auto set_ui_font = [](HWND h, HFONT f) {
                SendMessageA(h, WM_SETFONT, (WPARAM)f, TRUE);
            };

            HWND lbl_game = CreateWindowA("STATIC", "Game:", WS_VISIBLE | WS_CHILD,
                                          20, 16, 45, 22, hwnd, nullptr, nullptr, nullptr);
            set_ui_font(lbl_game, g_app.ui_font);

            g_app.game_combo = CreateWindowA("COMBOBOX", "",
                                             WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                                             68, 12, 235, 300, hwnd, (HMENU)IDC_GAME_COMBO, nullptr, nullptr);
            set_ui_font(g_app.game_combo, g_app.ui_font);
            for (int i = 0; i < GAME_COUNT; ++i) {
                SendMessageA(g_app.game_combo, CB_ADDSTRING, 0, (LPARAM)game_title(static_cast<GameId>(i)));
            }
            SendMessageA(g_app.game_combo, CB_SETCURSEL, 0, 0);

            HWND lbl_p1 = CreateWindowA("STATIC", "P1:", WS_VISIBLE | WS_CHILD,
                                        314, 16, 24, 22, hwnd, nullptr, nullptr, nullptr);
            set_ui_font(lbl_p1, g_app.ui_font);

            g_app.p1_combo = CreateWindowA("COMBOBOX", "",
                                           WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
                                           340, 12, 102, 160, hwnd, (HMENU)IDC_P1_COMBO, nullptr, nullptr);
            set_ui_font(g_app.p1_combo, g_app.ui_font);
            populate_player_combo(g_app.p1_combo, true, 0);

            HWND lbl_p2 = CreateWindowA("STATIC", "P2:", WS_VISIBLE | WS_CHILD,
                                        450, 16, 24, 22, hwnd, nullptr, nullptr, nullptr);
            set_ui_font(lbl_p2, g_app.ui_font);

            g_app.p2_combo = CreateWindowA("COMBOBOX", "",
                                           WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
                                           476, 12, 102, 160, hwnd, (HMENU)IDC_P2_COMBO, nullptr, nullptr);
            set_ui_font(g_app.p2_combo, g_app.ui_font);
            populate_player_combo(g_app.p2_combo, true, 2);

            g_app.new_game_btn = CreateWindowA("BUTTON", "New Game",
                                               WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                               585, 11, 60, 27, hwnd, (HMENU)IDC_NEW_GAME_BTN, nullptr, nullptr);
            set_ui_font(g_app.new_game_btn, g_app.ui_font);

            g_app.status_label = CreateWindowA("STATIC", "Turn:", WS_VISIBLE | WS_CHILD | SS_CENTER,
                                               20, 48, 620, 24, hwnd, nullptr, nullptr, nullptr);
            set_ui_font(g_app.status_label, g_app.bold_font);

            g_app.substatus_label = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
                                                  20, 75, 620, 22, hwnd, nullptr, nullptr, nullptr);
            set_ui_font(g_app.substatus_label, g_app.ui_font);

            g_app.input_label = CreateWindowA("STATIC", "Letter:", WS_CHILD | SS_RIGHT,
                                              215, 107, 90, 22, hwnd, nullptr, nullptr, nullptr);
            set_ui_font(g_app.input_label, g_app.ui_font);

            g_app.input_combo = CreateWindowA("COMBOBOX", "",
                                              WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
                                              312, 103, 78, 220, hwnd, (HMENU)IDC_INPUT_COMBO, nullptr, nullptr);
            set_ui_font(g_app.input_combo, g_app.ui_font);

            for (int r = 0; r < MAX_ROWS; ++r) {
                for (int c = 0; c < MAX_COLS; ++c) {
                    int id = IDC_CELL_BASE + r * MAX_COLS + c;
                    g_app.cells[r][c] = CreateWindowA("BUTTON", " ", WS_CHILD | BS_PUSHBUTTON,
                                                      0, 0, 50, 50, hwnd,
                                                      (HMENU)(INT_PTR)id, nullptr, nullptr);
                }
            }

            start_selected_game();
            return 0;
        }

        if (msg == WM_TIMER && wParam == TIMER_AI_ID) {
            if (g_app.engine && g_app.engine->get_status() == bgf::GameStatus::IN_PROGRESS) {
                if (!g_app.engine->step_ai()) {
                    KillTimer(hwnd, TIMER_AI_ID);
                }
                update_screen();
            } else {
                KillTimer(hwnd, TIMER_AI_ID);
            }
            return 0;
        }

        if (msg == WM_COMMAND) {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            if (id == IDC_GAME_COMBO && code == CBN_SELCHANGE) {
                int sel = static_cast<int>(SendMessageA(g_app.game_combo, CB_GETCURSEL, 0, 0));
                bool allow_ai = !is_group_game(static_cast<GameId>(sel));
                int s1 = static_cast<int>(SendMessageA(g_app.p1_combo, CB_GETCURSEL, 0, 0));
                int s2 = static_cast<int>(SendMessageA(g_app.p2_combo, CB_GETCURSEL, 0, 0));
                populate_player_combo(g_app.p1_combo, allow_ai, s1);
                populate_player_combo(g_app.p2_combo, allow_ai, s2);
                start_selected_game();
                return 0;
            }
            if ((id == IDC_P1_COMBO || id == IDC_P2_COMBO) && code == CBN_SELCHANGE) {
                start_selected_game();
                return 0;
            }
            if (id == IDC_NEW_GAME_BTN) {
                start_selected_game();
                return 0;
            }
            if (id >= IDC_CELL_BASE && id < IDC_CELL_BASE + MAX_ROWS * MAX_COLS) {
                int offset = id - IDC_CELL_BASE;
                int r = offset / MAX_COLS;
                int c = offset % MAX_COLS;
                handle_cell_click(r, c);
                return 0;
            }
        }

        if (msg == WM_DESTROY) {
            KillTimer(hwnd, TIMER_AI_ID);
            if (g_app.ui_font) DeleteObject(g_app.ui_font);
            if (g_app.bold_font) DeleteObject(g_app.bold_font);
            if (g_app.cell_font_lg) DeleteObject(g_app.cell_font_lg);
            if (g_app.cell_font_md) DeleteObject(g_app.cell_font_md);
            if (g_app.cell_font_sm) DeleteObject(g_app.cell_font_sm);
            PostQuitMessage(0);
            return 0;
        }

        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "CS213GamesSuiteWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "CS213GamesSuiteWindow",
        "CS213 Board Games Suite (Part 2 - Win32 GUI)",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 675, 675,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}
