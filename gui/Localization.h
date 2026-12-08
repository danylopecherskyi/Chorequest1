#pragma once

#include "ShopCatalog.h"

#include <QList>
#include <QString>

#include <string>

class Quest;
struct MilestoneReward;

// Локалізація інтерфейсу: English (за замовчуванням), Українська, Français, Deutsch, Español.
// Усі тексти беруться з таблиці (Translations.cpp) за ключем. Мову можна змінити будь-коли.
namespace Loc {

enum class Language { English = 0, Ukrainian, French, German, Spanish };

const QList<Language>& allLanguages();
QString code(Language l);              // "en", "uk", "fr", "de", "es"
Language fromCode(const QString& c);   // невідомий код → English
QString nativeName(Language l);        // "English", "Українська", "Français", ...
QString flag(Language l);              // "🇬🇧", "🇺🇦", ...
QString englishName(Language l);       // для запитів до Gemini ("Ukrainian", ...)

void setLanguage(Language l);
Language language();

// Переклад за ключем (немає ключа → повертається сам ключ, щоб помилка була помітна).
QString tr(const char *key);
bool has(const QByteArray& key);

// Множина: baseKey + ".one/.few/.many/.other", підставляє n у %1.
QString plural(const char *baseKey, int n);

// Повідомлення сервісу перевірки фото ("@photo.none") → переклад; звичайний текст — як є.
QString translateMessage(const std::string& message);

// Дані, що зберігаються в збереженні (вбудовані квести, предмети), показуємо мовою інтерфейсу.
QString questTitle(const Quest& q);
QString questDescription(const Quest& q);
QString itemName(const std::string& itemId);
QString categoryTitle(ItemCategory category, bool forInventory);
QString categoryKindLabel(ItemCategory category);   // "Title", "Avatar frame", ...
QString bonusTitle(int bonusLevel, const std::string& fallback);
QString bonusDescription(int bonusLevel, const std::string& fallback);
QString milestoneTitle(int level);
QString milestoneSummary(const MilestoneReward& reward); // "🪙 +150 coins · 🎁 Title: Rising Helper"
QString weekdayShort(int dayOfWeek);  // 1 = Mon ... 7 = Sun

} // namespace Loc
