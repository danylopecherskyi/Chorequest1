#include "Game.h"
#ifdef _WIN32
#include <windows.h>
#endif
#include <iostream>

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::cout << "ChoreQuest — квести замість стрічки.\n";
    try {
        Game game;
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Помилка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
