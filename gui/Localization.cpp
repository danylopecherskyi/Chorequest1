#include "Localization.h"
#include "Milestones.h"
#include "Quest.h"

#include <QByteArray>
#include <QHash>
#include <QStringList>

namespace Loc::detail {
extern const char *const kTable[][6];
extern const int kTableSize;
}

namespace {

Loc::Language g_language = Loc::Language::English;

const QHash<QByteArray, int>& tableIndex()
{
    static const QHash<QByteArray, int> index = [] {
        QHash<QByteArray, int> map;
        for (int i = 0; i < Loc::detail::kTableSize; ++i)
            map.insert(QByteArray(Loc::detail::kTable[i][0]), i);
        return map;
    }();
    return index;
}

// Категорія множини для чисел: Ukrainian має one/few/many, French — 0 і 1 це "one".
const char *pluralCategory(Loc::Language lang, int n)
{
    n = n < 0 ? -n : n;
    switch (lang) {
    case Loc::Language::Ukrainian: {
        const int mod10 = n % 10, mod100 = n % 100;
        if (mod10 == 1 && mod100 != 11) return "one";
        if (mod10 >= 2 && mod10 <= 4 && !(mod100 >= 12 && mod100 <= 14)) return "few";
        return "many";
    }
    case Loc::Language::French:
        return n <= 1 ? "one" : "other";
    default:
        return n == 1 ? "one" : "other";
    }
}

} // namespace

namespace Loc {

const QList<Language>& allLanguages()
{
    static const QList<Language> list = {Language::English, Language::Ukrainian, Language::French,
                                         Language::German, Language::Spanish};
    return list;
}

QString code(Language l)
{
    switch (l) {
    case Language::English:   return QStringLiteral("en");
    case Language::Ukrainian: return QStringLiteral("uk");
    case Language::French:    return QStringLiteral("fr");
    case Language::German:    return QStringLiteral("de");
    case Language::Spanish:   return QStringLiteral("es");
    }
    return QStringLiteral("en");
}

Language fromCode(const QString& c)
{
    for (Language l : allLanguages())
        if (code(l) == c.trimmed().toLower()) return l;
    return Language::English;
}

QString nativeName(Language l)
{
    switch (l) {
    case Language::English:   return QStringLiteral("English");
    case Language::Ukrainian: return QStringLiteral("Українська");
    case Language::French:    return QStringLiteral("Français");
    case Language::German:    return QStringLiteral("Deutsch");
    case Language::Spanish:   return QStringLiteral("Español");
    }
    return QStringLiteral("English");
}

QString flag(Language l)
{
    switch (l) {
    case Language::English:   return QStringLiteral("🇬🇧");
    case Language::Ukrainian: return QStringLiteral("🇺🇦");
    case Language::French:    return QStringLiteral("🇫🇷");
    case Language::German:    return QStringLiteral("🇩🇪");
    case Language::Spanish:   return QStringLiteral("🇪🇸");
    }
    return {};
}

QString englishName(Language l)
{
    switch (l) {
    case Language::English:   return QStringLiteral("English");
    case Language::Ukrainian: return QStringLiteral("Ukrainian");
    case Language::French:    return QStringLiteral("French");
    case Language::German:    return QStringLiteral("German");
    case Language::Spanish:   return QStringLiteral("Spanish");
    }
    return QStringLiteral("English");
}

void setLanguage(Language l) { g_language = l; }
Language language() { return g_language; }

bool has(const QByteArray& key) { return tableIndex().contains(key); }

QString tr(const char *key)
{
    const auto it = tableIndex().constFind(QByteArray(key));
    if (it == tableIndex().constEnd())
        return QString::fromUtf8(key); // відсутній ключ помітний у інтерфейсі
    const char *const *row = detail::kTable[it.value()];
    const char *text = row[1 + static_cast<int>(g_language)];
    if (!text || !*text)
        text = row[1]; // запасний варіант — English
    return QString::fromUtf8(text);
}

QString plural(const char *baseKey, int n)
{
    const QByteArray base(baseKey);
    QByteArray key = base + "." + pluralCategory(g_language, n);
    if (!has(key))
        key = base + ".other";
    return tr(key.constData()).arg(n);
}

QString translateMessage(const std::string& message)
{
    static const std::string prefix = "@photo.";
    if (message.compare(0, prefix.size(), prefix) == 0)
        return tr(("pv." + message.substr(prefix.size())).c_str());
    return QString::fromStdString(message);
}

QString questTitle(const Quest& q)
{
    if (!q.isCustom()) {
        const QByteArray key = QByteArray("quest.") + q.id().c_str() + ".title";
        if (has(key)) return tr(key.constData());
    }
    return QString::fromStdString(q.title());
}

QString questDescription(const Quest& q)
{
    if (!q.isCustom()) {
        const QByteArray key = QByteArray("quest.") + q.id().c_str() + ".desc";
        if (has(key)) return tr(key.constData());
    }
    return QString::fromStdString(q.description());
}

QString itemName(const std::string& itemId)
{
    const QByteArray key = QByteArray("item.") + itemId.c_str();
    if (has(key)) return tr(key.constData());
    const ShopItem *item = ShopCatalog::find(itemId);
    return item ? QString::fromStdString(item->name) : QString::fromStdString(itemId);
}

QString categoryTitle(ItemCategory category, bool forInventory)
{
    switch (category) {
    case ItemCategory::Frame: return tr("cat.frame");
    case ItemCategory::Title: return tr("cat.title");
    case ItemCategory::Theme: return tr("cat.theme");
    case ItemCategory::Flame: return tr(forInventory ? "cat.flame.inv" : "cat.flame.shop");
    }
    return {};
}

QString categoryKindLabel(ItemCategory category)
{
    switch (category) {
    case ItemCategory::Frame: return tr("ach.kind.frame");
    case ItemCategory::Title: return tr("ach.kind.title");
    case ItemCategory::Theme: return tr("ach.kind.theme");
    case ItemCategory::Flame: return tr("ach.kind.flame");
    }
    return {};
}

QString bonusTitle(int bonusLevel, const std::string& fallback)
{
    const QByteArray key = "bonus." + QByteArray::number(bonusLevel) + ".title";
    return has(key) ? tr(key.constData()) : QString::fromStdString(fallback);
}

QString bonusDescription(int bonusLevel, const std::string& fallback)
{
    const QByteArray key = "bonus." + QByteArray::number(bonusLevel) + ".desc";
    return has(key) ? tr(key.constData()) : QString::fromStdString(fallback);
}

QString milestoneTitle(int level)
{
    const QByteArray key = "ms." + QByteArray::number(level) + ".title";
    return has(key) ? tr(key.constData()) : QString();
}

QString milestoneSummary(const MilestoneReward& reward)
{
    QStringList parts;
    parts << tr("ach.coins").arg(reward.coins);
    for (const std::string& id : reward.items) {
        const ShopItem *item = ShopCatalog::find(id);
        const QString kind = item ? categoryKindLabel(item->category) : QString();
        parts << tr("ach.item").arg(kind, itemName(id));
    }
    return parts.join(QStringLiteral(" · "));
}

QString weekdayShort(int dayOfWeek)
{
    const QByteArray key = "day." + QByteArray::number(dayOfWeek);
    return has(key) ? tr(key.constData()) : QString();
}

} // namespace Loc
