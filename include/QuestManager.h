#pragma once
#include "Quest.h"
#include <memory>
#include <string>
#include <vector>

class QuestManager {
public:
    // Версія вбудованого набору квестів. Старі збереження мають меншу версію, і
    // upgradeDefaults() дописує до них лише нові вбудовані квести.
    static constexpr int kDefaultsVersion = 2;

    QuestManager();

    void ensureDailyQuestsForToday(const std::string& todayIso);

    const std::vector<std::shared_ptr<Quest>>& all() const { return quests_; }
    std::shared_ptr<Quest> findById(const std::string& id) const;
    std::vector<std::shared_ptr<Quest>> available() const; // не виконані сьогодні

    std::shared_ptr<Quest> addCustomQuest(const std::string& title,
                                          const std::string& description,
                                          int xp,
                                          Difficulty d,
                                          const std::string& room = "");

    std::string dailyDate() const { return dailyDate_; }
    void setDailyDate(std::string d) { dailyDate_ = std::move(d); }

    void replaceAll(std::vector<std::shared_ptr<Quest>> q, std::string dailyDate);

    int defaultsVersion() const { return defaultsVersion_; }
    void setDefaultsVersion(int v) { defaultsVersion_ = v; }
    // Додає вбудовані квести, яких не було у версії збереження (існуючі не чіпає).
    void upgradeDefaults();

private:
    void seedBuiltIn();
    void pickDaily(const std::string& todayIso);

    std::vector<std::shared_ptr<Quest>> quests_;
    std::string dailyDate_;
    int nextCustomId_ = 1;
    int defaultsVersion_ = kDefaultsVersion;
};
