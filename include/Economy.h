#pragma once
#include "Quest.h"
#include "ShopCatalog.h"
#include <map>
#include <set>
#include <string>

// Монети, куплена косметика та щоденна нагорода входу.
class Economy {
public:
    struct DailyState {
        std::string lastClaimDate; // YYYY-MM-DD, порожньо — ще не отримували
        int day = 0;               // день серії, який отримали востаннє (1..7)
    };

    // Монети за квест: Easy +5 (припущення), Medium +10, Hard +20, Epic +30.
    static int coinsForDifficulty(Difficulty d);
    // Нагорода за день серії входу: 10, 20, 30, 40, 50, 75, 100.
    static int dailyRewardForDay(int day);

    int coins() const { return coins_; }
    void addCoins(int amount);
    bool canAfford(int price) const { return coins_ >= price; }

    // ---- Магазин і інвентар ----
    bool owns(const std::string& itemId) const { return owned_.count(itemId) > 0; }
    // false, якщо предмет уже куплений або не вистачає монет (стан не змінюється).
    bool purchase(const ShopItem& item);
    // Видати предмет безкоштовно (нагорода за рівень). false, якщо id невідомий або вже є.
    bool grant(const std::string& itemId);

    // Одягнути можна лише куплене; в категорії діє один предмет (попередній знімається).
    bool equip(const std::string& itemId);
    void unequip(ItemCategory category);
    std::string equipped(ItemCategory category) const; // "" — нічого не одягнено
    bool isEquipped(const std::string& itemId) const;

    const std::set<std::string>& owned() const { return owned_; }
    const std::map<std::string, std::string>& equippedMap() const { return equipped_; }

    // ---- Віхи за рівні (див. Milestones) ----
    bool milestoneClaimed(int level) const { return claimedMilestones_.count(level) > 0; }
    // Видає монети та предмети віхи; повторно рівень не нараховується. false, якщо віхи немає
    // або вона вже отримана.
    bool claimMilestone(int level);
    const std::set<int>& claimedMilestones() const { return claimedMilestones_; }

    // ---- Щоденна нагорода ----
    // День серії, який буде отримано сьогодні (1..7), або 0, якщо вже отримано.
    // Серія триває, якщо востаннє забирали вчора; інакше починається з дня 1.
    int nextDailyDay(const std::string& todayIso, const std::string& yesterdayIso) const;
    // Нараховує нагороду. Повертає кількість монет або 0, якщо вже отримано сьогодні.
    int claimDaily(const std::string& todayIso, const std::string& yesterdayIso);
    const DailyState& daily() const { return daily_; }

    // Для завантаження зі збереження (некоректні дані відкидаються).
    void load(int coins,
              std::set<std::string> owned,
              const std::map<std::string, std::string>& equippedByCategoryKey,
              DailyState daily,
              std::set<int> claimedMilestones = {});

private:
    int coins_ = 0;
    std::set<std::string> owned_;
    std::map<std::string, std::string> equipped_; // categoryKey -> itemId
    DailyState daily_;
    std::set<int> claimedMilestones_;
};
