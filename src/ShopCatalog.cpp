#include "ShopCatalog.h"

namespace ShopCatalog {

const std::vector<ShopItem>& all() {
    static const std::vector<ShopItem> items = {
        // Avatar Frames
        {"frame_orange",   ItemCategory::Frame, "Orange Frame",   "🟠", 100},
        {"frame_red",      ItemCategory::Frame, "Red Frame",      "🔴", 250},
        {"frame_green",    ItemCategory::Frame, "Green Frame",    "🟢", 500},
        {"frame_platinum", ItemCategory::Frame, "Platinum Frame", "⚪", 1000},
        {"frame_royal",    ItemCategory::Frame, "Royal Frame",    "👑", 2500},
        // Titles
        {"title_beginner", ItemCategory::Title, "Chore Beginner", "🏠", 100},
        {"title_master",   ItemCategory::Title, "Task Master",    "🧹", 500},
        {"title_champion", ItemCategory::Title, "Room Champion",  "🏆", 1000},
        {"title_legend",   ItemCategory::Title, "Quest Legend",   "👑", 5000},
        // Background Themes
        {"theme_kitchen",  ItemCategory::Theme, "Kitchen Theme",  "🍳", 500},
        {"theme_bedroom",  ItemCategory::Theme, "Bedroom Theme",  "🛏️", 500},
        {"theme_bath",     ItemCategory::Theme, "Bathroom Theme", "🚿", 500},
        {"theme_yard",     ItemCategory::Theme, "Yard Theme",     "🌳", 500},
        {"theme_galaxy",   ItemCategory::Theme, "Galaxy Theme",   "🌌", 2000},
        {"theme_royal",    ItemCategory::Theme, "Royal Theme",    "👑", 5000},
        // Flame Skins
        {"flame_blue",     ItemCategory::Flame, "Blue Flame",         "🔵", 1000},
        {"flame_purple",   ItemCategory::Flame, "Purple Flame",       "🟣", 1500},
        {"flame_rainbow",  ItemCategory::Flame, "Rainbow Flame",      "🌈", 3000},
        {"flame_royal",    ItemCategory::Flame, "Royal Energy Flame", "⚡", 5000},
        // Ексклюзивні нагороди за рівні (у магазині не продаються)
        {"title_rising",       ItemCategory::Title, "Rising Helper",       "🌟", 0, false},
        {"title_commander",    ItemCategory::Title, "Home Commander",      "🚀", 0, false},
        {"title_grandmaster",  ItemCategory::Title, "Master of Chores",    "💎", 0, false},
        {"title_cqlegend",     ItemCategory::Title, "ChoreQuest Legend",   "👑", 0, false},
        {"theme_aurora",       ItemCategory::Theme, "Aurora Theme",        "🌠", 0, false},
        {"theme_legend",       ItemCategory::Theme, "Legend Theme",        "✨", 0, false},
    };
    return items;
}

const ShopItem* find(const std::string& id) {
    for (const auto& item : all())
        if (item.id == id) return &item;
    return nullptr;
}

std::vector<const ShopItem*> inCategory(ItemCategory category) {
    std::vector<const ShopItem*> out;
    for (const auto& item : all())
        if (item.category == category) out.push_back(&item);
    return out;
}

std::string categoryKey(ItemCategory category) {
    switch (category) {
    case ItemCategory::Frame: return "frame";
    case ItemCategory::Title: return "title";
    case ItemCategory::Theme: return "theme";
    case ItemCategory::Flame: return "flame";
    }
    return "frame";
}

bool categoryFromKey(const std::string& key, ItemCategory& out) {
    for (ItemCategory c : {ItemCategory::Frame, ItemCategory::Title, ItemCategory::Theme, ItemCategory::Flame}) {
        if (categoryKey(c) == key) { out = c; return true; }
    }
    return false;
}

std::string categoryTitle(ItemCategory category, bool forInventory) {
    switch (category) {
    case ItemCategory::Frame: return "🎨 Avatar Frames";
    case ItemCategory::Title: return "🏆 Titles";
    case ItemCategory::Theme: return "🖼 Background Themes";
    case ItemCategory::Flame: return forInventory ? "🔥 Flame Effects" : "🔥 Flame Skins";
    }
    return "";
}

} // namespace ShopCatalog
