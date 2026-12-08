#pragma once
#include <string>
#include <utility>

// Складність квесту впливає на монети (див. Economy) і відображення; XP задається окремо.
enum class Difficulty { Easy, Medium, Hard, Epic };

class Quest {
public:
    Quest() = default;
    Quest(std::string id,
          std::string title,
          std::string description,
          int xpReward,
          Difficulty difficulty,
          bool isDaily = false,
          bool isCustom = false);

    const std::string& id() const { return id_; }
    const std::string& title() const { return title_; }
    const std::string& description() const { return description_; }
    int xpReward() const { return xpReward_; }
    Difficulty difficulty() const { return difficulty_; }
    bool isDaily() const { return isDaily_; }
    bool isCustom() const { return isCustom_; }
    bool isCompletedToday() const { return completedToday_; }
    // Ключ кімнати ("kitchen", "bedroom", ...) для власних квестів; порожньо — визначається за текстом.
    const std::string& room() const { return room_; }

    void setDaily(bool v) { isDaily_ = v; }
    void setCompletedToday(bool v) { completedToday_ = v; }
    void setRoom(std::string v) { room_ = std::move(v); }

    static std::string difficultyToString(Difficulty d);
    static Difficulty difficultyFromString(const std::string& s);
    // Складність за нагородою XP: до 30 — Easy, до 55 — Medium, до 100 — Hard, далі — Epic.
    static Difficulty difficultyForXp(int xp);

private:
    std::string id_;
    std::string title_;
    std::string description_;
    int xpReward_ = 10;
    Difficulty difficulty_ = Difficulty::Easy;
    bool isDaily_ = false;
    bool isCustom_ = false;
    bool completedToday_ = false;
    std::string room_;
};
