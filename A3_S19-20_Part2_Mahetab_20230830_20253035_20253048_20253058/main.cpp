#include <iostream>
#include <limits>
#include <memory>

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
    template <typename BoardT, typename UIT>
    void launch_game() {
        auto board = std::make_shared<BoardT>();
        auto ui = std::make_shared<UIT>();
        auto players = ui->setup_players();
        bgf::GameEngine<char> engine(board, players, ui);
        engine.run();
    }

    std::shared_ptr<const WordSet> load_word_dictionary() {
        auto dict = load_dictionary("dic.txt");
        if (!dict || dict->empty()) {
            dict = load_dictionary("../dic.txt");
        }
        if (!dict || dict->empty()) {
            std::cout << "[Warning] Could not open dic.txt or dictionary is empty.\n";
        }
        return dict;
    }
}

int main() {
    std::shared_ptr<const WordSet> word_dict;
    int choice = 0;

    while (true) {
        std::cout << "\n================================================\n";
        std::cout << "       CS213 Board Games Suite (Part 2)\n";
        std::cout << "================================================\n";
        std::cout << "  --- Individual Games (Human / Random / Smart AI) ---\n";
        std::cout << "   1. SUS                        (Game #1)\n";
        std::cout << "   2. Four-in-a-Row              (Game #2)\n";
        std::cout << "   3. 5x5 Tic-Tac-Toe            (Game #3)\n";
        std::cout << "   4. Word Tic-Tac-Toe           (Game #4)\n";
        std::cout << "   5. Misere Tic-Tac-Toe         (Game #5)\n";
        std::cout << "   6. Diamond Tic-Tac-Toe        (Game #6)\n";
        std::cout << "   7. 4x4 Tic-Tac-Toe            (Game #7)\n";
        std::cout << "   8. Pyramid Tic-Tac-Toe        (Game #8)\n";
        std::cout << "  --- Group Games (Human / Random) ---\n";
        std::cout << "   9. Numerical Tic-Tac-Toe      (Game #9)\n";
        std::cout << "  10. Infinity Tic-Tac-Toe       (Game #11)\n";
        std::cout << "  11. Memory Tic-Tac-Toe         (Game #13)\n";
        std::cout << "  --- Starter Example ---\n";
        std::cout << "  12. Classic 3x3 X-O\n";
        std::cout << "   0. Exit\n";
        std::cout << "------------------------------------------------\n";
        std::cout << "Select an option: ";

        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter a number.\n";
            continue;
        }

        switch (choice) {
        case 0:
            std::cout << "Exiting program. Goodbye!\n";
            return 0;
        case 1:
            launch_game<SUSBoard, SUSConsoleUI>();
            break;
        case 2:
            launch_game<FourInRowBoard, FourInRowConsoleUI>();
            break;
        case 3:
            launch_game<FiveByFiveBoard, FiveByFiveConsoleUI>();
            break;
        case 4: {
            if (!word_dict) word_dict = load_word_dictionary();
            auto board = std::make_shared<WordXOBoard>(word_dict);
            auto ui = std::make_shared<WordXOConsoleUI>();
            auto players = ui->setup_players();
            bgf::GameEngine<char> engine(board, players, ui);
            engine.run();
            break;
        }
        case 5:
            launch_game<MisereBoard, MisereConsoleUI>();
            break;
        case 6:
            launch_game<DiamondBoard, DiamondConsoleUI>();
            break;
        case 7:
            launch_game<FourByFourBoard, FourByFourConsoleUI>();
            break;
        case 8:
            launch_game<PyramidBoard, PyramidConsoleUI>();
            break;
        case 9:
            launch_game<NumericalBoard, NumericalConsoleUI>();
            break;
        case 10:
            launch_game<InfinityBoard, InfinityConsoleUI>();
            break;
        case 11:
            launch_game<MemoryBoard, MemoryConsoleUI>();
            break;
        case 12:
            launch_game<XOBoard, XOConsoleUI>();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}
