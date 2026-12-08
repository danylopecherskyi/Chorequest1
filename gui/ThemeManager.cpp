#include "ThemeManager.h"

#include <QApplication>
#include <QFile>
#include <QHash>
#include <QRegularExpression>

namespace {

using Palette = QHash<QString, QString>;

const Palette& lightPalette()
{
    static const Palette p = {
        {"bgFill", "#E9F7FA"},
        {"text", "#1F3B57"},        {"textStrong", "#0F2A44"},
        {"muted", "#6F8CA3"},       {"mutedSoft", "#8FA8BA"},
        {"card", "#FFFFFF"},        {"cardAlt", "#E2F3F9"},   {"cardLocked", "#DCEBF1"},
        {"border", "#CBE5EE"},
        {"primary", "#0A8FD8"},     {"primaryDark", "#0777B6"}, {"primarySoft", "#D6EFFB"},
        {"accent", "#12C2D6"},
        {"orange", "#FF8A1F"},      {"orangeDark", "#D96A00"}, {"orangeHover", "#FF9A3C"},
        {"orangeSoft", "#FFEBD3"},  {"orangeText", "#B85F00"},
        {"success", "#2EC27E"},     {"danger", "#E5484D"},
        {"track", "#D3EAF3"},
        {"navBg", "#FFFFFF"},       {"navBorder", "#D5E8EF"},
        {"disabledBg", "#D5E0E6"},  {"disabledBorder", "#BFCFD8"},
        {"roomKitchen", "#FFE9D0"}, {"roomBedroom", "#E6E6FF"}, {"roomBath", "#D3F4F8"},
        {"roomLaundry", "#E4F0FF"}, {"roomLiving", "#FFF1C9"},  {"roomYard", "#DDF5DD"},
    };
    return p;
}

const Palette& darkPalette()
{
    static const Palette p = {
        {"bgFill", "#0B1B2B"},
        {"text", "#DCEBF5"},        {"textStrong", "#FFFFFF"},
        {"muted", "#8EB0C8"},       {"mutedSoft", "#6C8CA3"},
        {"card", "#132B40"},        {"cardAlt", "#1A3852"},   {"cardLocked", "#0F2234"},
        {"border", "#24486A"},
        {"primary", "#3DB8F5"},     {"primaryDark", "#1E9BDB"}, {"primarySoft", "#1B4A6B"},
        {"accent", "#19D3E3"},
        {"orange", "#FF9A3C"},      {"orangeDark", "#D9731A"}, {"orangeHover", "#FFAD5C"},
        {"orangeSoft", "#3A2A18"},  {"orangeText", "#FFB566"},
        {"success", "#34D399"},     {"danger", "#FF6B6F"},
        {"track", "#1F3E58"},
        {"navBg", "#0F2336"},       {"navBorder", "#1C3A55"},
        {"disabledBg", "#27425A"},  {"disabledBorder", "#1E3549"},
        {"roomKitchen", "#3A2A1A"}, {"roomBedroom", "#2A2C55"}, {"roomBath", "#14414A"},
        {"roomLaundry", "#1F3552"}, {"roomLiving", "#3A3516"},  {"roomYard", "#1B3A24"},
    };
    return p;
}

struct BackgroundTheme {
    const char* id;
    const char* lightTop;
    const char* lightBottom;
    const char* darkTop;
    const char* darkBottom;
    bool forceDark; // тема сама по собі темна (космос, королівська)
};

const BackgroundTheme kThemes[] = {
    {"theme_kitchen", "#FFF1DE", "#FFDDB5", "#2A1D12", "#3E2713", false},
    {"theme_bedroom", "#ECEBFF", "#D3CEFF", "#1D1B3A", "#2D2860", false},
    {"theme_bath",    "#DDF8FB", "#B7ECF4", "#0C2E36", "#124A5A", false},
    {"theme_yard",    "#E6F8E3", "#C2ECBB", "#0F2A16", "#184622", false},
    {"theme_galaxy",  "#080824", "#3A1A6E", "#080824", "#3A1A6E", true},
    {"theme_royal",   "#24103F", "#6B3AA0", "#24103F", "#6B3AA0", true},
    // Нагороди за рівні (не продаються): сяйво сорокового рівня та «Легенда» сотого
    {"theme_aurora",  "#E2FBF1", "#B8EEDD", "#0A2A2E", "#14405A", false},
    {"theme_legend",  "#2B1B05", "#8A5A10", "#2B1B05", "#8A5A10", true},
};

const BackgroundTheme *findTheme(const QString& id)
{
    for (const auto& t : kThemes)
        if (id == QLatin1String(t.id)) return &t;
    return nullptr;
}

QString gradient(const char* top, const char* bottom)
{
    return QStringLiteral("qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 %1, stop:1 %2)")
        .arg(QLatin1String(top), QLatin1String(bottom));
}

} // namespace

ThemeManager& ThemeManager::instance()
{
    static ThemeManager manager;
    return manager;
}

bool ThemeManager::isDark() const
{
    if (darkMode_)
        return true;
    const BackgroundTheme *theme = findTheme(backgroundTheme_);
    return theme && theme->forceDark;
}

QColor ThemeManager::color(const QString& token) const
{
    const Palette& palette = isDark() ? darkPalette() : lightPalette();
    return QColor(palette.value(token, QStringLiteral("#000000")));
}

QString ThemeManager::backgroundGradient(const QString& themeItemId, bool dark)
{
    const BackgroundTheme *theme = findTheme(themeItemId);
    if (!theme)
        return {};
    return dark || theme->forceDark ? gradient(theme->darkTop, theme->darkBottom)
                                    : gradient(theme->lightTop, theme->lightBottom);
}

void ThemeManager::apply()
{
    if (templateCache_.isEmpty()) {
        QFile file(QStringLiteral(":/style.qss"));
        if (file.open(QIODevice::ReadOnly | QIODevice::Text))
            templateCache_ = QString::fromUtf8(file.readAll());
    }

    Palette tokens = isDark() ? darkPalette() : lightPalette();
    const QString themed = backgroundGradient(backgroundTheme_, isDark());
    if (!themed.isEmpty())
        tokens.insert(QStringLiteral("bgFill"), themed);

    // Підставляємо токени одним проходом (довші імена не конфліктують із коротшими).
    static const QRegularExpression tokenPattern(QStringLiteral("@([A-Za-z][A-Za-z0-9]*)"));
    QString result;
    result.reserve(templateCache_.size() + 2048);
    qsizetype last = 0;
    QRegularExpressionMatchIterator it = tokenPattern.globalMatch(templateCache_);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        result += templateCache_.mid(last, match.capturedStart() - last);
        result += tokens.value(match.captured(1), match.captured(0));
        last = match.capturedEnd();
    }
    result += templateCache_.mid(last);

    qApp->setStyleSheet(result);
    emit changed();
}
