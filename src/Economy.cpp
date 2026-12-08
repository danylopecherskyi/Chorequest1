#include "Economy.h"
#include "Milestones.h"
#include <algorithm>

int Economy::coinsForDifficulty(Difficulty d) {
    switch (d) {
    case Difficulty::Easy:   return 5;
    case Difficulty::Medium: return 10;
    case Difficulty::Hard:   return 20;
    case Difficulty::Epic:   return 30;
    }
    return 5;
}

int Economy::dailyRewardForDay(int day) {
    static const int kRewards[7] = {10, 20, 30, 40, 50, 75, 100};
    if (day < 1) day = 1;
    if (day > 7) day = 7;
    return kRewards[day - 1];
}

void Economy::addCoins(int amount) {
    if (amount <= 0) return;
    coins_ += amount;
}

bool Economy::purchase(const ShopItem& item) {
    // Предмети-нагороди за рівень (purchasable == false, ціна 0) не продаються: інакше їх можна
    // отримати безкоштовно в обхід віх (їх видає лише claimMilestone через grant()).
    if (!item.purchasable || owns(item.id) || item.price < 0 || coins_ < item.price)
        return false;
    coins_ -= item.price;
    owned_.insert(item.id);
    return true;
}

bool Economy::grant(const std::string& itemId) {
    if (!ShopCatalog::find(itemId) || owns(itemId))
        return false;
    owned_.insert(itemId);
    return true;
}

bool Economy::claimMilestone(int level) {
    const MilestoneReward* reward = Milestones::forLevel(level);
    if (!reward || milestoneClaimed(level))
        return false;
    addCoins(reward->coins);
    for (const auto& id : reward->items)
        grant(id); // якщо предмет уже куплений, просто пропускаємо
    claimedMilestones_.insert(level);
    return true;
}

bool Economy::equip(const std::string& itemId) {
    const ShopItem* item = ShopCatalog::find(itemId);
    if (!item || !owns(itemId))
        return false;
    equipped_[ShopCatalog::categoryKey(item->category)] = itemId;
    return true;
}

void Economy::unequip(ItemCategory category) {
    equipped_.erase(ShopCatalog::categoryKey(category));
}

std::string Economy::equipped(ItemCategory category) const {
    const auto it = equipped_.find(ShopCatalog::categoryKey(category));
    return it == equipped_.end() ? std::string() : it->second;
}

bool Economy::isEquipped(const std::string& itemId) const {
    const ShopItem* item = ShopCatalog::find(itemId);
    return item && equipped(item->category) == itemId;
}

int Economy::nextDailyDay(const std::string& todayIso, const std::string& yesterdayIso) const {
    if (daily_.lastClaimDate == todayIso)
        return 0;
    if (daily_.lastClaimDate == yesterdayIso && daily_.day >= 1)
        return daily_.day >= 7 ? 1 : daily_.day + 1;
    return 1;
}

int Economy::claimDaily(const std::string& todayIso, const std::string& yesterdayIso) {
    const int day = nextDailyDay(todayIso, yesterdayIso);
    if (day == 0)
        return 0;
    const int reward = dailyRewardForDay(day);
    addCoins(reward);
    daily_.lastClaimDate = todayIso;
    daily_.day = day;
    return reward;
}

void Economy::load(int coins,
                   std::set<std::string> owned,
                   const std::map<std::string, std::string>& equippedByCategoryKey,
                   DailyState daily,
                   std::set<int> claimedMilestones) {
    coins_ = std::max(0, coins);
    claimedMilestones_.clear();
    for (int level : claimedMilestones)
        if (Milestones::forLevel(level)) claimedMilestones_.insert(level);

    owned_.clear();
    for (auto& id : owned)
        if (ShopCatalog::find(id)) owned_.insert(std::move(id)); // невідомі id відкидаємо

    equipped_.clear();
    for (const auto& [key, id] : equippedByCategoryKey) {
        const ShopItem* item = ShopCatalog::find(id);
        if (item && owns(id) && ShopCatalog::categoryKey(item->category) == key)
            equipped_[key] = id;
    }

    daily.day = std::clamp(daily.day, 0, 7);
    daily_ = std::move(daily);
}
