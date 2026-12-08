#include "Quest.h"

Quest::Quest(std::string id,
             std::string title,
             std::string description,
             int xpReward,
             Difficulty difficulty,
             bool isDaily,
             bool isCustom)
    : id_(std::move(id)),
      title_(std::move(title)),
      description_(std::move(description)),
      xpReward_(xpReward),
      difficulty_(difficulty),
      isDaily_(isDaily),
      isCustom_(isCustom) {}

std::string Quest::difficultyToString(Difficulty d) {
    switch (d) {
        case Difficulty::Easy:   return "легка";
        case Difficulty::Medium: return "середня";
        case Difficulty::Hard:   return "складна";
        case Difficulty::Epic:   return "епічна";
    }
    return "легка";
}

Difficulty Quest::difficultyFromString(const std::string& s) {
    if (s == "середня" || s == "medium" || s == "2") return Difficulty::Medium;
    if (s == "складна" || s == "hard" || s == "3") return Difficulty::Hard;
    if (s == "епічна" || s == "epic" || s == "4") return Difficulty::Epic;
    return Difficulty::Easy;
}

Difficulty Quest::difficultyForXp(int xp) {
    if (xp <= 30) return Difficulty::Easy;
    if (xp <= 55) return Difficulty::Medium;
    if (xp <= 100) return Difficulty::Hard;
    return Difficulty::Epic;
}
