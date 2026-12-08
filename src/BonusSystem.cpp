#include "BonusSystem.h"

BonusSystem::BonusSystem() {
    // Легко розширювати: додай рядок у map.
    bonuses_[1]  = {"Новачок хати", "Стартове звання. Аватар: mop.png", 1.00};
    bonuses_[2]  = {"Аватар: віник", "Новий аватар (заглушка).", 1.00};
    bonuses_[3]  = {"Титул: Прибиральник", "Звання за регулярність.", 1.05};
    bonuses_[5]  = {"Множник XP ×1.1", "Усі нагороди квестів ×1.1", 1.10};
    bonuses_[7]  = {"Аватар: супер-губка", "Косметика (заглушка).", 1.10};
    bonuses_[10] = {"Титул: Хранитель порядку", "Множник XP ×1.2", 1.20};
    bonuses_[15] = {"Легенда побуту", "Множник XP ×1.35", 1.35};
}

Bonus BonusSystem::bonusForLevel(int level) const {
    auto it = bonuses_.find(level);
    if (it == bonuses_.end()) return {};
    return it->second;
}

double BonusSystem::currentXpMultiplier(int playerLevel) const {
    double m = 1.0;
    for (const auto& [lvl, b] : bonuses_) {
        if (lvl <= playerLevel && b.xpMultiplier > m)
            m = b.xpMultiplier;
    }
    return m;
}

std::vector<std::pair<int, Bonus>> BonusSystem::unlocked(int playerLevel) const {
    std::vector<std::pair<int, Bonus>> out;
    for (const auto& kv : bonuses_) {
        if (kv.first <= playerLevel) out.push_back(kv);
    }
    return out;
}
