#pragma once
#include "Economy.h"
#include "Player.h"
#include "QuestManager.h"
#include "StreakTracker.h"
#include "UserStats.h"
#include <string>

// Зберігання у JSON (UTF-8). Якщо JSON-файлу ще немає, але поруч лежить старий
// chorequest_save.txt — він підхопиться один раз, а наступне збереження вже буде у JSON.
class SaveManager {
public:
    explicit SaveManager(std::string path = "chorequest_save.json");

    bool save(const Player& player,
              const QuestManager& quests,
              const StreakTracker& streak,
              const UserStats& stats,
              const Economy& economy) const;

    bool load(Player& player,
              QuestManager& quests,
              StreakTracker& streak,
              UserStats& stats,
              Economy& economy) const;

    const std::string& path() const { return path_; }

private:
    std::string path_;
};
