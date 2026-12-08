#pragma once
#include <string>
#include <vector>

// Нагорода за досягнення рівня. Рівні 1–15 лишаються у BonusSystem (множники XP, звання);
// тут — віхи кожні 5 рівнів до 50 і кожні 10 рівнів до 100.
struct MilestoneReward {
    int level = 0;
    int coins = 0;
    std::vector<std::string> items; // id предметів з ShopCatalog (видаються безкоштовно)
    bool major = false;             // велика віха (60, 70, 80, 90, 100)
    bool achievement = false;       // додає досягнення (рівень 100)
};

namespace Milestones {

const std::vector<MilestoneReward>& all();            // за зростанням рівня
const MilestoneReward* forLevel(int level);           // nullptr, якщо на цьому рівні віхи немає
constexpr int kMaxLevel = 100;

} // namespace Milestones
