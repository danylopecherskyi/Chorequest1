#pragma once
#include <string>
#include <vector>

enum class ItemCategory { Frame, Title, Theme, Flame };

struct ShopItem {
    std::string id;
    ItemCategory category;
    std::string name;
    std::string icon; // emoji (для списків і підсумків покупки)
    int price;
    // false — предмет не продається в магазині, а видається нагородою за рівень.
    bool purchasable = true;
};

// Каталог косметики. Ідентифікатори (id) потрапляють у збереження — не змінювати!
namespace ShopCatalog {

const std::vector<ShopItem>& all();
const ShopItem* find(const std::string& id);
std::vector<const ShopItem*> inCategory(ItemCategory category);

// Стабільний ключ для збереження: "frame", "title", "theme", "flame".
std::string categoryKey(ItemCategory category);
bool categoryFromKey(const std::string& key, ItemCategory& out);

// Заголовок розділу. У магазині flame — "Flame Skins", в інвентарі — "Flame Effects".
std::string categoryTitle(ItemCategory category, bool forInventory);

} // namespace ShopCatalog
