#pragma once

#include <QColor>
#include <QObject>
#include <QString>

// Керує виглядом програми: світла/темна палітра в кольорах іконки (бірюзовий, синій,
// помаранчевий) і фонові теми з магазину. Шаблон стилів — gui/style.qss (токени @name).
class ThemeManager : public QObject {
    Q_OBJECT
public:
    static ThemeManager& instance();

    void setDarkMode(bool dark) { darkMode_ = dark; }
    bool darkMode() const { return darkMode_; }

    // id предмета магазину ("theme_galaxy") або порожній рядок — стандартний фон.
    void setBackgroundTheme(const QString& itemId) { backgroundTheme_ = itemId; }
    const QString& backgroundTheme() const { return backgroundTheme_; }

    // Фактична палітра: темна, якщо вибрано темний режим АБО фонова тема темна за природою.
    bool isDark() const;

    // Колір за токеном (primary, accent, orange, card, text ...). Невідомий токен — чорний.
    QColor color(const QString& token) const;

    // CSS-градієнт фону для теми (для прев'ю в магазині).
    static QString backgroundGradient(const QString& themeItemId, bool dark);

    // Збирає стилі з шаблону й застосовує до всієї програми; потім випромінює changed().
    void apply();

signals:
    void changed();

private:
    ThemeManager() = default;

    bool darkMode_ = false;
    QString backgroundTheme_;
    QString templateCache_;
};
