#include "Game.h"
#include <iostream>
#include <vector>

Game::Game() {
    if (!save_.load(player_, quests_, streak_, stats_, economy_)) {
        std::cout << "Новий профіль. Як тебе звати?\n> ";
        std::string name;
        std::getline(std::cin, name);
        if (name.empty()) name = "Герой";
        player_.setNickname(name);
        std::cout << "Привіт, " << name << "! Замість стрічки — квести.\n";
    } else {
        std::cout << "Збереження завантажено: " << player_.nickname() << "\n";
    }
    streak_.refreshForToday();
    quests_.ensureDailyQuestsForToday(StreakTracker::toString(StreakTracker::today()));
    save_.save(player_, quests_, streak_, stats_, economy_);
}

void Game::run() {
    while (true) {
        printMenu();
        std::string choice;
        std::getline(std::cin, choice);
        if (choice.empty() && !std::cin) break;

        if (choice == "1") showProfile();
        else if (choice == "2") showQuests();
        else if (choice == "3") completeQuest();
        else if (choice == "4") addCustomQuest();
        else if (choice == "5") showStats();
        else if (choice == "0") {
            if (!save_.save(player_, quests_, streak_, stats_, economy_))
                std::cout << "Не вдалося зберегти файл.\n";
            else
                std::cout << "Збережено. До зустрічі!\n";
            break;
        } else {
            std::cout << "Невідома команда. Введи 0–5.\n";
        }
    }
}

void Game::printMenu() const {
    std::cout << "\n========== ChoreQuest ==========\n"
              << player_.nickname() << "  Lv." << player_.level()
              << "  " << streak_.fireDisplay() << "\n"
              << "1) Профіль\n"
              << "2) Доступні квести\n"
              << "3) Виконати квест (з фото)\n"
              << "4) Додати власний квест\n"
              << "5) Статистика\n"
              << "0) Вихід\n"
              << "> ";
}

void Game::showProfile() const {
    const Bonus b = bonuses_.bonusForLevel(player_.level());
    std::cout << "\n--- Профіль ---\n"
              << "Нік: " << player_.nickname() << "\n"
              << "Рівень: " << player_.level() << "\n"
              << "XP: " << player_.xp() << " / " << player_.xpToNextLevel() << "\n"
              << "Виконано квестів: " << player_.completedQuests() << "\n"
              << "Стрік: " << streak_.fireDisplay() << "\n"
              << "Множник XP: ×" << bonuses_.currentXpMultiplier(player_.level()) << "\n";
    if (!b.title.empty())
        std::cout << "Бонус цього рівня: " << b.title << " — " << b.description << "\n";
}

void Game::showQuests() const {
    std::cout << "\n--- Квести ---\n";
    for (const auto& q : quests_.all()) {
        std::cout << "[" << q->id() << "] "
                  << (q->isDaily() ? "(щоденний) " : "")
                  << (q->isCustom() ? "(свій) " : "")
                  << (q->isCompletedToday() ? "[готово сьогодні] " : "")
                  << q->title()
                  << " | " << Quest::difficultyToString(q->difficulty())
                  << " | " << q->xpReward() << " XP\n"
                  << "    " << q->description() << "\n";
    }
}

void Game::completeQuest() {
    const auto avail = quests_.available();
    if (avail.empty()) {
        std::cout << "На сьогодні всі квести закриті. Відпочинь або додай новий.\n";
        return;
    }
    std::cout << "Введи id квесту:\n";
    for (const auto& q : avail)
        std::cout << "  " << q->id() << " — " << q->title() << "\n";

    const std::string id = readLine("id> ");
    auto q = quests_.findById(id);
    if (!q) {
        std::cout << "Квест не знайдено.\n";
        return;
    }
    if (q->isCompletedToday()) {
        std::cout << "Цей квест уже зараховано сьогодні.\n";
        return;
    }

    const std::string path = readLine("Шлях до фото (.jpg/.png)> ");
    if (!photos_.verify(path, *q)) {
        std::cout << "Фото не прийнято: файл має існувати і мати розширення .jpg/.jpeg/.png.\n"
                  << "Підказка: повний шлях, наприклад C:\\\\Users\\\\You\\\\Pictures\\\\room.jpg\n";
        return;
    }

    const double mul = bonuses_.currentXpMultiplier(player_.level());
    int gained = static_cast<int>(q->xpReward() * mul);
    const int streakBonus = streak_.recordCompletionToday();
    gained += streakBonus;

    q->setCompletedToday(true);
    player_.incrementCompletedQuests();
    const auto levels = player_.addXp(gained);

    CompletionRecord record;
    record.date = StreakTracker::toString(StreakTracker::today());
    record.questId = q->id();
    record.title = q->title();
    record.xp = gained;
    record.photo = path;
    stats_.recordCompletion(std::move(record), streak_.currentStreak());
    economy_.addCoins(Economy::coinsForDifficulty(q->difficulty()));

    std::cout << "Підтверджено! +" << gained << " XP";
    if (streakBonus > 0)
        std::cout << " (з них стрік +" << streakBonus << ")";
    std::cout << "\nСтрік: " << streak_.fireDisplay() << "\n";
    applyLevelUps(levels);
    save_.save(player_, quests_, streak_, stats_, economy_);
}

void Game::addCustomQuest() {
    const std::string title = readLine("Назва> ");
    if (title.empty()) {
        std::cout << "Назва не може бути порожньою.\n";
        return;
    }
    const std::string desc = readLine("Опис> ");
    const std::string xpStr = readLine("XP (число)> ");
    int xp = 20;
    try { xp = std::stoi(xpStr); } catch (...) {
        std::cout << "Некоректне XP, ставлю 20.\n";
    }
    const std::string diff = readLine("Складність (1 легка / 2 середня / 3 складна)> ");
    quests_.addCustomQuest(title, desc, xp, Quest::difficultyFromString(diff));
    save_.save(player_, quests_, streak_, stats_, economy_);
    std::cout << "Квест додано.\n";
}

void Game::showStats() const {
    std::cout << "\n--- Статистика ---\n"
              << "Квестів виконано загалом: " << player_.completedQuests() << "\n"
              << "Стрік: " << streak_.fireDisplay() << "\n"
              << "Найкращий стрік: " << stats_.bestStreak() << "\n"
              << "Усього XP: " << player_.totalXp() << "\n"
              << "За останні 7 днів: " << stats_.completedInLastDays(7) << "\n"
              << "Бонус стріка: 3 дні = +15 XP, 7 = +40, 30 = +100.\n"
              << "Файл збереження: " << save_.path() << "\n\n"
              << "Розблоковані бонуси:\n";
    for (const auto& [lvl, b] : bonuses_.unlocked(player_.level())) {
        std::cout << "  Lv." << lvl << " — " << b.title << ": " << b.description << "\n";
    }
}

void Game::applyLevelUps(const std::vector<int>& levels) {
    for (int lv : levels) {
        std::cout << "*** Рівень " << lv << "! ***\n";
        const Bonus b = bonuses_.bonusForLevel(lv);
        if (!b.title.empty())
            std::cout << "Розблоковано: " << b.title << " — " << b.description << "\n";
    }
}

std::string Game::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    std::getline(std::cin, s);
    return s;
}
