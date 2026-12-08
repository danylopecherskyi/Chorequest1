#pragma once
#include "BonusSystem.h"
#include "PhotoVerifier.h"
#include "Player.h"
#include "QuestManager.h"
#include "SaveManager.h"
#include "StreakTracker.h"
#include "UserStats.h"
#include "Economy.h"

class Game {
public:
    Game();
    void run();

private:
    void printMenu() const;
    void showProfile() const;
    void showQuests() const;
    void completeQuest();
    void addCustomQuest();
    void showStats() const;
    void applyLevelUps(const std::vector<int>& levels);
    static std::string readLine(const std::string& prompt);

    Player player_;
    QuestManager quests_;
    StreakTracker streak_;
    UserStats stats_;
    Economy economy_;
    PhotoVerifier photos_;
    BonusSystem bonuses_;
    SaveManager save_;
};
