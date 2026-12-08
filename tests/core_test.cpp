#include "BonusSystem.h"
#include "Economy.h"
#include "QuestManager.h"
#include "ShopCatalog.h"
#include "StreakTracker.h"
#include <cmath>
#include <cstdio>
#include <set>

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { ++failures; std::printf("FAIL: %s\n", msg); } } while (0)

int main() {
    // ---- 1. XP * multiplier must equal exact floor(xp * mul) for every real quest & multiplier
    QuestManager qm;
    BonusSystem bonus;
    std::set<int> xps;
    for (const auto& q : qm.all()) xps.insert(q->xpReward());
    for (int x : {5, 10, 15, 25, 35, 45, 55, 65, 75, 85, 95, 105, 115, 125, 200}) xps.insert(x); // custom quests: any XP 5..200
    for (int x = 5; x <= 200; ++x) xps.insert(x);
    struct M { int level; int hundredths; };
    const M mults[] = {{1,100},{3,105},{5,110},{10,120},{15,135}};
    int wrong = 0, total = 0;
    for (const M& m : mults) {
        const double mul = bonus.currentXpMultiplier(m.level);
        CHECK(std::llround(mul * 100) == m.hundredths, "multiplier table changed");
        for (int xp : xps) {
            const int expected = xp * m.hundredths / 100;   // exact integer floor
                        const int got = static_cast<int>(xp * mul);   // formula used by AppSession::completeQuest
            ++total;
            if (got != expected) {
                if (wrong < 5) std::printf("  xp %d x%.2f = %d, expected %d\n", xp, mul, got, expected);
                ++wrong;
            }
        }
    }
    std::printf("XP scaling: %d/%d cases wrong\n", wrong, total);
    CHECK(wrong == 0, "XP scaling off by one");

    // ---- 2. non-purchasable (level-reward) items must not be buyable
    Economy eco;
    eco.addCoins(100000);
    const ShopItem* reward = ShopCatalog::find("title_rising");   // purchasable == false, price 0
    CHECK(reward && !reward->purchasable, "title_rising should be a level reward");
    const bool bought = reward && eco.purchase(*reward);
    CHECK(!bought, "Economy::purchase allowed a non-purchasable level reward");
    CHECK(!eco.owns("title_rising"), "level reward leaked into inventory");
    // normal purchase still works and charges
    const ShopItem* orange = ShopCatalog::find("frame_orange");
    CHECK(orange && eco.purchase(*orange) && eco.coins() == 100000 - orange->price, "normal purchase broke");
    CHECK(!eco.purchase(*orange), "double purchase");
    // milestone grants (the legitimate path) still hand out the reward
    CHECK(eco.claimMilestone(20) && eco.owns("title_rising"), "milestone grant broke");

    // ---- 3. day rollover: new date resets completion flags, same date keeps them
    qm.ensureDailyQuestsForToday("2026-11-27");
    qm.findById("q1")->setCompletedToday(true);
    qm.ensureDailyQuestsForToday("2026-11-27");
    CHECK(qm.findById("q1")->isCompletedToday(), "same-day call must keep progress");
    qm.ensureDailyQuestsForToday("2026-11-28");
    CHECK(!qm.findById("q1")->isCompletedToday(), "new day must reset completed flags");

    std::printf(failures ? "RESULT: %d FAILURE(S)\n" : "RESULT: all checks passed\n", failures);
    return failures ? 1 : 0;
}
