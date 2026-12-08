#pragma once
#include <map>
#include <string>
#include <vector>

struct Bonus {
    std::string title;       // звання / назва бонусу
    std::string description;
    double xpMultiplier;     // множник XP (1.0 = без змін)
};

class BonusSystem {
public:
    BonusSystem();

    // Бонус, що відповідає рівню (або порожній, якщо немає запису).
    Bonus bonusForLevel(int level) const;

    // Найвищий розблокований множник XP (рівні 1..playerLevel).
    double currentXpMultiplier(int playerLevel) const;

    std::vector<std::pair<int, Bonus>> unlocked(int playerLevel) const;

private:
    std::map<int, Bonus> bonuses_;
};
