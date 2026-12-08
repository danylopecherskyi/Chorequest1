#include "RewardsPage.h"
#include "AppSession.h"
#include "LayoutGuards.h"
#include "Localization.h"
#include "Milestones.h"

#include <algorithm>
#include <QFrame>
#include <QLabel>
#include <QProgressBar>
#include <QScrollArea>
#include <QVBoxLayout>

RewardsPage::RewardsPage(AppSession *session, QWidget *parent)
    : QWidget(parent), session_(session)
{
    setObjectName(QStringLiteral("page"));

    auto *scroll = new PageScrollArea(this); // лише вертикальна прокрутка, зсув убік = 0

    auto *inner = new QWidget();
    inner->setObjectName(QStringLiteral("pageInner"));
    auto *root = new QVBoxLayout(inner);
    root->setContentsMargins(20, 16, 20, 16);
    root->setSpacing(12);

    auto *title = new QLabel(Loc::tr("ach.title"));
    title->setObjectName(QStringLiteral("homeTitle"));
    auto *sub = new QLabel(Loc::tr("ach.sub"));
    sub->setObjectName(QStringLiteral("greeting"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);

    list_ = new QVBoxLayout();
    list_->setSpacing(10);
    root->addLayout(list_);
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

void RewardsPage::refresh()
{
    discardLayoutItems(list_);

    const int level = session_->player().level();
    const double mul = session_->bonuses().currentXpMultiplier(level);

    // ---- Поточний рівень (шлях до 100) і множник XP ----
    auto *mulCard = new QFrame();
    mulCard->setObjectName(QStringLiteral("rewardCard"));
    auto *mulLay = new QVBoxLayout(mulCard);
    auto *levelTitle = new QLabel(Loc::tr("ach.yourLevel").arg(level));
    levelTitle->setObjectName(QStringLiteral("questTitle"));
    levelTitle->setWordWrap(true);
    auto *journey = new QProgressBar();
    journey->setObjectName(QStringLiteral("xpBar"));
    journey->setTextVisible(false);
    journey->setFixedHeight(12);
    journey->setRange(0, Milestones::kMaxLevel);
    journey->setValue(std::min(level, Milestones::kMaxLevel));
    auto *mulTitle = new QLabel(Loc::tr("ach.multiplier").arg(mul, 0, 'f', 2));
    mulTitle->setObjectName(QStringLiteral("questTitle"));
    mulTitle->setWordWrap(true);
    auto *mulDesc = new QLabel(Loc::tr("ach.multiplierDesc"));
    mulDesc->setObjectName(QStringLiteral("questMeta"));
    mulDesc->setWordWrap(true);
    mulLay->addWidget(levelTitle);
    mulLay->addWidget(journey);
    mulLay->addSpacing(4);
    mulLay->addWidget(mulTitle);
    mulLay->addWidget(mulDesc);
    list_->addWidget(mulCard);

    // ---- Рівні 1–15: існуючі нагороди (BonusSystem) без змін ----
    auto *early = new QLabel(Loc::tr("ach.section.early"));
    early->setObjectName(QStringLiteral("sectionTitle"));
    early->setWordWrap(true);
    list_->addWidget(early);

    for (int lv = 1; lv <= 15; ++lv) {
        const Bonus b = session_->bonuses().bonusForLevel(lv);
        if (b.title.empty())
            continue;
        const bool open = lv <= level;
        auto *card = new QFrame();
        card->setObjectName(open ? QStringLiteral("rewardCard") : QStringLiteral("rewardCardLocked"));
        auto *lay = new QVBoxLayout(card);
        auto *h = new QLabel(Loc::tr("ach.lv").arg(QString::number(lv),
                                                   Loc::bonusTitle(lv, b.title),
                                                   open ? QStringLiteral("✓") : QStringLiteral("🔒")));
        h->setObjectName(open ? QStringLiteral("questTitle") : QStringLiteral("questTitleDone"));
        h->setWordWrap(true);
        auto *d = new QLabel(Loc::bonusDescription(lv, b.description));
        d->setObjectName(QStringLiteral("questMeta"));
        d->setWordWrap(true);
        lay->addWidget(h);
        lay->addWidget(d);
        list_->addWidget(card);
    }

    // ---- Віхи 20…100: монети, титули, рамки, теми, ефекти ----
    auto *milestones = new QLabel(Loc::tr("ach.section.milestones"));
    milestones->setObjectName(QStringLiteral("sectionTitle"));
    milestones->setWordWrap(true);
    list_->addWidget(milestones);

    for (const MilestoneReward& m : Milestones::all()) {
        const bool open = m.level <= level;
        const bool legend = (m.level == Milestones::kMaxLevel);
        auto *card = new QFrame();
        card->setObjectName(legend ? QStringLiteral("rewardCardLegend")
                                   : open ? QStringLiteral("rewardCard") : QStringLiteral("rewardCardLocked"));
        auto *lay = new QVBoxLayout(card);
        lay->setSpacing(4);

        if (m.major) {
            auto *badge = new QLabel(Loc::tr("ach.major"));
            badge->setObjectName(QStringLiteral("milestoneBadge"));
            lay->addWidget(badge);
        }
        const QString name = (legend ? QStringLiteral("👑 ") : QString()) + Loc::milestoneTitle(m.level);
        auto *h = new QLabel(Loc::tr("ach.lv").arg(QString::number(m.level), name,
                                                   open ? QStringLiteral("✓") : QStringLiteral("🔒")));
        h->setObjectName(open || legend ? QStringLiteral("questTitle") : QStringLiteral("questTitleDone"));
        h->setWordWrap(true);
        auto *d = new QLabel(Loc::milestoneSummary(m).replace(QStringLiteral(" · "), QStringLiteral("\n")));
        d->setObjectName(QStringLiteral("questMeta"));
        d->setWordWrap(true);
        lay->addWidget(h);
        lay->addWidget(d);
        if (m.achievement) {
            auto *ach = new QLabel(Loc::tr("ach.achievement").arg(Loc::milestoneTitle(m.level)));
            ach->setObjectName(QStringLiteral("questTitle"));
            ach->setWordWrap(true);
            auto *note = new QLabel(Loc::tr("ach.legendNote"));
            note->setObjectName(QStringLiteral("questMeta"));
            note->setWordWrap(true);
            lay->addWidget(ach);
            lay->addWidget(note);
        }
        list_->addWidget(card);
    }
}
