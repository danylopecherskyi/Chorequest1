#include "ProfilePage.h"
#include "Localization.h"
#include "AppSession.h"
#include "AvatarWidget.h"
#include "FlameWidget.h"
#include "LanguageBox.h"
#include "LayoutGuards.h"
#include "PlatformUi.h"
#include "ThemeManager.h"
#include "ProfileDialog.h"
#include "RoomUtils.h"

#include <QDate>
#include <QButtonGroup>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

// Прості стовпчики «квести за останні 7 днів». Q_OBJECT не потрібен — лише paintEvent.
class WeekChart : public QWidget {
public:
    explicit WeekChart(QWidget *parent = nullptr) : QWidget(parent)
    {
        setFixedHeight(140);
        connect(&ThemeManager::instance(), &ThemeManager::changed, this, [this] { update(); });
    }

    void setDays(std::vector<std::pair<std::string, int>> days)
    {
        days_ = std::move(days);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (days_.empty())
            return;


        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const int n = static_cast<int>(days_.size());
        int maxValue = 1;
        for (const auto& d : days_)
            maxValue = std::max(maxValue, d.second);

        const double topPad = 18.0;
        const double labelH = 20.0;
        const double barsBottom = height() - labelH;
        const double barsHeight = barsBottom - topPad;
        const double slot = width() / static_cast<double>(n);
        const double barW = slot * 0.5;

        QFont f = font();
        f.setPixelSize(11);
        f.setBold(true);
        p.setFont(f);

        for (int i = 0; i < n; ++i) {
            const int value = days_[static_cast<std::size_t>(i)].second;
            const bool isToday = (i == n - 1);

            const double h = value > 0 ? std::max(6.0, barsHeight * value / maxValue) : 4.0;
            const QRectF bar(i * slot + (slot - barW) / 2.0, barsBottom - h, barW, h);

            const ThemeManager& theme = ThemeManager::instance();
            QColor color = theme.color(QStringLiteral("track"));
            if (value > 0)
                color = isToday ? theme.color(QStringLiteral("orange")) : theme.color(QStringLiteral("accent"));
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            p.drawRoundedRect(bar, 5, 5);

            if (value > 0) {
                p.setPen(ThemeManager::instance().color(QStringLiteral("text")));
                p.drawText(QRectF(i * slot, bar.top() - 17, slot, 15), Qt::AlignCenter, QString::number(value));
            }

            const QDate date = QDate::fromString(
                QString::fromStdString(days_[static_cast<std::size_t>(i)].first), Qt::ISODate);
            const QString name = date.isValid() ? Loc::weekdayShort(date.dayOfWeek()) : QString();
            p.setPen(ThemeManager::instance().color(isToday ? QStringLiteral("orangeText") : QStringLiteral("muted")));
            p.drawText(QRectF(i * slot, barsBottom + 3, slot, labelH), Qt::AlignCenter, name);
        }
    }

private:
    std::vector<std::pair<std::string, int>> days_;
};

namespace {
void clearLayout(QLayout *layout)
{
    discardLayoutItems(layout);
}

QString shortDate(const std::string& iso)
{
    const QDate d = QDate::fromString(QString::fromStdString(iso), Qt::ISODate);
    return d.isValid() ? d.toString(QStringLiteral("dd.MM")) : QString::fromStdString(iso);
}
}

ProfilePage::ProfilePage(AppSession *session, QWidget *parent)
    : QWidget(parent), session_(session)
{
    setObjectName(QStringLiteral("page"));

    auto *scroll = new PageScrollArea(this); // лише вертикальна прокрутка, зсув убік = 0

    auto *inner = new QWidget();
    inner->setObjectName(QStringLiteral("pageInner"));
    auto *root = new QVBoxLayout(inner);
    root->setContentsMargins(20, 20, 20, 16);
    root->setSpacing(12);

    auto *title = new QLabel(Loc::tr("profile.title"));
    title->setObjectName(QStringLiteral("homeTitle"));
    root->addWidget(title);

    auto *hero = new QFrame();
    hero->setObjectName(QStringLiteral("profileHero"));
    auto *heroLay = new QVBoxLayout(hero);
    heroLay->setAlignment(Qt::AlignCenter);
    avatar_ = new AvatarWidget(112);
    nameLabel_ = new ElidedLabel(); // нікнейм до 24 символів: скорочуємо, а не розтягуємо макет
    nameLabel_->setObjectName(QStringLiteral("profileName"));
    nameLabel_->setAlignment(Qt::AlignCenter);
    titleLabel_ = new QLabel();
    titleLabel_->setObjectName(QStringLiteral("greeting"));
    titleLabel_->setAlignment(Qt::AlignCenter);
    titleLabel_->setWordWrap(true);
    heroLay->addWidget(avatar_, 0, Qt::AlignHCenter);
    heroLay->addWidget(nameLabel_);
    heroLay->addWidget(titleLabel_);

    auto *editBtn = new QPushButton(Loc::tr("profile.edit"));
    editBtn->setObjectName(QStringLiteral("secondaryBtn"));
    editBtn->setCursor(Qt::PointingHandCursor);
    PlatformUi::touchTarget(editBtn);
    heroLay->addSpacing(4);
    heroLay->addWidget(editBtn, 0, Qt::AlignHCenter);
    connect(editBtn, &QPushButton::clicked, this, [this] {
        ProfileDialog dialog(session_, ProfileDialog::Edit, window());
        dialog.exec(); // після збереження AppSession сам сповістить сторінки
    });
    root->addWidget(hero);

    // ---- Про мене: вік, хобі, ціль ----
    auto *about = new QFrame();
    about->setObjectName(QStringLiteral("rewardCard"));
    auto *aboutLay = new QVBoxLayout(about);
    aboutLay->setSpacing(8);
    auto addInfo = [&](QLabel *&value, const QString& caption) {
        auto *cap = new QLabel(caption);
        cap->setObjectName(QStringLiteral("questMeta"));
        value = new QLabel();
        value->setObjectName(QStringLiteral("questTitle"));
        value->setWordWrap(true);
        aboutLay->addWidget(cap);
        aboutLay->addWidget(value);
    };
    addInfo(ageLabel_, Loc::tr("profile.age"));
    addInfo(hobbiesLabel_, Loc::tr("profile.hobbies"));
    addInfo(goalLabel_, Loc::tr("profile.goal"));
    root->addWidget(about);

    // ---- Налаштування: тема та звук ----
    auto *settings = new QFrame();
    settings->setObjectName(QStringLiteral("rewardCard"));
    auto *settingsLay = new QVBoxLayout(settings);
    settingsLay->setSpacing(8);
    auto *settingsTitle = new QLabel(Loc::tr("settings.appearance"));
    settingsTitle->setObjectName(QStringLiteral("questTitle"));
    settingsLay->addWidget(settingsTitle);

    auto *themeRow = new QHBoxLayout();
    themeRow->setSpacing(8);
    lightBtn_ = new QPushButton(Loc::tr("settings.light"));
    darkBtn_ = new QPushButton(Loc::tr("settings.dark"));
    auto *themeGroup = new QButtonGroup(this);
    themeGroup->setExclusive(true);
    for (QPushButton *b : {lightBtn_, darkBtn_}) {
        b->setObjectName(QStringLiteral("segBtn"));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        PlatformUi::touchTarget(b);
        themeGroup->addButton(b);
        themeRow->addWidget(b, 1);
    }
    settingsLay->addLayout(themeRow);

    auto *languageCaption = new QLabel(Loc::tr("lang.label"));
    languageCaption->setObjectName(QStringLiteral("formLabel"));
    settingsLay->addWidget(languageCaption);
    settingsLay->addWidget(makeLanguageBox(session_));

    soundBtn_ = new QPushButton();
    soundBtn_->setObjectName(QStringLiteral("segBtn"));
    soundBtn_->setCheckable(true);
    soundBtn_->setCursor(Qt::PointingHandCursor);
    PlatformUi::touchTarget(soundBtn_);
    settingsLay->addWidget(soundBtn_);
    root->addWidget(settings);

    connect(lightBtn_, &QPushButton::clicked, this, [this] { session_->setDarkMode(false); });
    connect(darkBtn_, &QPushButton::clicked, this, [this] { session_->setDarkMode(true); });
    connect(soundBtn_, &QPushButton::clicked, this, [this](bool on) { session_->setSoundEnabled(on); refresh(); });

    auto makeStat = [&](QLabel *&value, const QString& caption) {
        auto *card = new QFrame();
        card->setObjectName(QStringLiteral("statCard"));
        auto *lay = new QVBoxLayout(card);
        value = new QLabel(QStringLiteral("—"));
        value->setObjectName(QStringLiteral("statValue"));
        auto *cap = new QLabel(caption);
        cap->setObjectName(QStringLiteral("questMeta"));
        cap->setWordWrap(true);
        lay->addWidget(value);
        lay->addWidget(cap);
        return card;
    };

    auto *grid = new QVBoxLayout();
    grid->setSpacing(10);
    grid->addWidget(makeStat(levelLabel_, Loc::tr("profile.level")));
    grid->addWidget(makeStat(xpLabel_, Loc::tr("profile.xp")));
    grid->addWidget(makeStat(doneLabel_, Loc::tr("profile.completed")));
    {
        auto *card = new QFrame();
        card->setObjectName(QStringLiteral("statCard"));
        auto *row = new QHBoxLayout(card);
        auto *col = new QVBoxLayout();
        streakLabel_ = new QLabel(QStringLiteral("—"));
        streakLabel_->setObjectName(QStringLiteral("statValue"));
        auto *cap = new QLabel(Loc::tr("profile.streak"));
        cap->setObjectName(QStringLiteral("questMeta"));
        col->addWidget(streakLabel_);
        col->addWidget(cap);
        flame_ = new FlameWidget(44);
        row->addLayout(col, 1);
        row->addWidget(flame_);
        grid->addWidget(card);
    }
    grid->addWidget(makeStat(coinsLabel_, Loc::tr("profile.coins")));
    root->addLayout(grid);

    // ---- Статистика ----
    auto *statsTitle = new QLabel(Loc::tr("stats.title"));
    statsTitle->setObjectName(QStringLiteral("sectionTitle"));
    statsTitle->setWordWrap(true);
    root->addWidget(statsTitle);

    auto *statGrid = new QGridLayout();
    statGrid->setHorizontalSpacing(10);
    statGrid->setVerticalSpacing(10);
    statGrid->addWidget(makeStat(totalXpLabel_, Loc::tr("stats.totalXp")), 0, 0);
    statGrid->addWidget(makeStat(bestStreakLabel_, Loc::tr("stats.bestStreak")), 0, 1);
    statGrid->addWidget(makeStat(todayLabel_, Loc::tr("stats.today")), 1, 0);
    statGrid->addWidget(makeStat(weekLabel_, Loc::tr("stats.week")), 1, 1);
    root->addLayout(statGrid);

    auto *chartCard = new QFrame();
    chartCard->setObjectName(QStringLiteral("rewardCard"));
    auto *chartLay = new QVBoxLayout(chartCard);
    auto *chartTitle = new QLabel(Loc::tr("stats.activity"));
    chartTitle->setObjectName(QStringLiteral("questTitle"));
    weekChart_ = new WeekChart();
    chartLay->addWidget(chartTitle);
    chartLay->addWidget(weekChart_);
    root->addWidget(chartCard);

    auto *roomsCard = new QFrame();
    roomsCard->setObjectName(QStringLiteral("rewardCard"));
    auto *roomsLay = new QVBoxLayout(roomsCard);
    auto *roomsTitle = new QLabel(Loc::tr("stats.byRoom"));
    roomsTitle->setObjectName(QStringLiteral("questTitle"));
    roomsLay->addWidget(roomsTitle);
    roomsList_ = new QVBoxLayout();
    roomsList_->setSpacing(6);
    roomsLay->addLayout(roomsList_);
    root->addWidget(roomsCard);

    auto *recentCard = new QFrame();
    recentCard->setObjectName(QStringLiteral("rewardCard"));
    auto *recentLay = new QVBoxLayout(recentCard);
    auto *recentTitle = new QLabel(Loc::tr("stats.recent"));
    recentTitle->setObjectName(QStringLiteral("questTitle"));
    recentLay->addWidget(recentTitle);
    recentList_ = new QVBoxLayout();
    recentList_->setSpacing(8);
    recentLay->addLayout(recentList_);
    root->addWidget(recentCard);

    root->addStretch();

    scroll->setWidget(inner);
    auto *wrap = new QVBoxLayout(this);
    wrap->setContentsMargins(0, 0, 0, 0);
    wrap->addWidget(scroll);

    // Прихована сторінка оновлюється лише при показі (див. LazyRefresh), а не при кожному changed().
    auto *lazy = new LazyRefresh(this, [this] { refresh(); });
    connect(session_, &AppSession::changed, lazy, &LazyRefresh::request);
    refresh();
}

void ProfilePage::refresh()
{
    const auto& p = session_->player();
    const auto& stats = session_->stats();

    nameLabel_->setText(QString::fromStdString(p.nickname()));
    avatar_->setFallbackText(QString::fromStdString(p.nickname()));
    avatar_->setImage(session_->loadAvatar());
    avatar_->setFrame(session_->equippedId(ItemCategory::Frame));
    flame_->setSkin(session_->equippedId(ItemCategory::Flame));
    lightBtn_->setChecked(!session_->darkMode());
    darkBtn_->setChecked(session_->darkMode());
    soundBtn_->setChecked(session_->soundEnabled());
    soundBtn_->setText(session_->soundEnabled() ? Loc::tr("settings.soundOn")
                                                : Loc::tr("settings.soundOff"));

    const UserProfile& profile = session_->profile();
    const QString dash = Loc::tr("profile.notSet");
    ageLabel_->setText(profile.age > 0 ? QString::number(profile.age) : dash);
    hobbiesLabel_->setText(profile.hobbies.isEmpty() ? dash : profile.hobbies);
    goalLabel_->setText(profile.goal.isEmpty() ? dash : profile.goal);
    levelLabel_->setText(QString::number(p.level()));
    xpLabel_->setText(QStringLiteral("%1 / %2").arg(p.xp()).arg(p.xpToNextLevel()));
    doneLabel_->setText(QString::number(p.completedQuests()));
    streakLabel_->setText(Loc::plural("streak.days", session_->streak().currentStreak()));
    coinsLabel_->setText(QStringLiteral("🪙 %1").arg(session_->coins()));

    const Bonus b = session_->bonuses().bonusForLevel(p.level());
    const QString shopTitle = session_->equippedTitleText(); // титул з магазину має пріоритет
    if (!shopTitle.isEmpty())
        titleLabel_->setText(shopTitle);
    else if (!b.title.empty())
        titleLabel_->setText(Loc::bonusTitle(p.level(), b.title));
    else
        titleLabel_->setText(Loc::tr("profile.defaultTitle"));

    // ---- Статистика ----
    totalXpLabel_->setText(QString::number(p.totalXp()));
    bestStreakLabel_->setText(QStringLiteral("🔥×%1").arg(
        std::max(stats.bestStreak(), session_->streak().currentStreak())));
    todayLabel_->setText(QString::number(
        stats.completedOn(StreakTracker::toString(StreakTracker::today()))));
    weekLabel_->setText(QString::number(stats.completedInLastDays(7)));
    weekChart_->setDays(stats.dailyCounts(7));

    clearLayout(roomsList_);
    const std::string favorite = stats.favoriteRoom();
    for (RoomKind kind : kAllRooms) {
        const std::string key = roomKey(kind).toStdString();
        const auto it = stats.roomCounts().find(key);
        const int count = it == stats.roomCounts().end() ? 0 : it->second;

        auto *row = new QWidget();
        auto *rowLay = new QHBoxLayout(row);
        rowLay->setContentsMargins(0, 0, 0, 0);
        const bool isFavorite = (!favorite.empty() && key == favorite);
        auto *name = new QLabel(QStringLiteral("%1  %2%3")
                                    .arg(roomIcon(kind), roomTitle(kind),
                                         isFavorite ? QStringLiteral("  ⭐") : QString()));
        name->setObjectName(QStringLiteral("questMeta"));
        auto *value = new QLabel(QString::number(count));
        value->setObjectName(QStringLiteral("xpChip"));
        rowLay->addWidget(name, 1);
        rowLay->addWidget(value);
        roomsList_->addWidget(row);
    }

    clearLayout(recentList_);
    const auto& history = stats.history();
    if (history.empty()) {
        auto *empty = new QLabel(Loc::tr("stats.empty"));
        empty->setObjectName(QStringLiteral("questMeta"));
        empty->setWordWrap(true);
        recentList_->addWidget(empty);
        return;
    }
    int shown = 0;
    for (auto it = history.rbegin(); it != history.rend() && shown < 5; ++it, ++shown) {
        const auto quest = session_->quests().findById(it->questId);
        const QString shownTitle = quest ? Loc::questTitle(*quest) : QString::fromStdString(it->title);
        auto *item = new QLabel(Loc::tr("stats.recentLine")
                                    .arg(shownTitle,
                                         shortDate(it->date),
                                         QString::number(it->xp),
                                         it->photo.empty() ? QString() : QStringLiteral(" · 📷")));
        item->setObjectName(QStringLiteral("questMeta"));
        item->setWordWrap(true);
        recentList_->addWidget(item);
    }
}
