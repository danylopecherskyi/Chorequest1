#include "HomePage.h"
#include "AppSession.h"
#include "AvatarWidget.h"
#include "FlameWidget.h"
#include "CustomQuestDialog.h"
#include "LayoutGuards.h"
#include "Localization.h"
#include "RoomCard.h"
#include "RoomUtils.h"
#include "UiFx.h"

#include <algorithm>
#include <QDateTime>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

HomePage::HomePage(AppSession *session, QWidget *parent)
    : QWidget(parent), session_(session)
{
    setObjectName(QStringLiteral("page"));

    auto *scroll = new PageScrollArea(this); // лише вертикальна прокрутка, зсув убік = 0

    auto *inner = new QWidget();
    inner->setObjectName(QStringLiteral("pageInner"));
    auto *root = new QVBoxLayout(inner);
    root->setContentsMargins(18, 16, 18, 20);
    root->setSpacing(16);

    auto *profile = new QFrame();
    profile->setObjectName(QStringLiteral("profileHeader"));
    auto *profileLay = new QVBoxLayout(profile);
    profileLay->setContentsMargins(16, 16, 16, 16);
    profileLay->setSpacing(12);

    auto *top = new QHBoxLayout();
    top->setSpacing(12);

    avatar_ = new AvatarWidget(56);

    auto *who = new QVBoxLayout();
    who->setSpacing(2);
    helloLabel_ = new QLabel();
    helloLabel_->setObjectName(QStringLiteral("greeting"));
    nameLabel_ = new ElidedLabel();  // нікнейм до 24 символів: скорочуємо, а не розтягуємо макет
    nameLabel_->setObjectName(QStringLiteral("profileName"));
    levelLabel_ = new ElidedLabel(); // «Level N · <титул з магазину>»
    levelLabel_->setObjectName(QStringLiteral("levelCaption"));
    who->addWidget(helloLabel_);
    who->addWidget(nameLabel_);
    who->addWidget(levelLabel_);

    top->addWidget(avatar_);
    top->addLayout(who, 1);
    profileLay->addLayout(top);

    xpBar_ = new QProgressBar();
    xpBar_->setObjectName(QStringLiteral("xpBar"));
    xpBar_->setTextVisible(false);
    xpBar_->setFixedHeight(12);
    xpLabel_ = new QLabel();
    xpLabel_->setObjectName(QStringLiteral("xpCaption"));
    xpLabel_->setWordWrap(true);
    profileLay->addWidget(xpBar_);
    profileLay->addWidget(xpLabel_);

    auto *pills = new QHBoxLayout();
    pills->setSpacing(8);
    coinsLabel_ = new QLabel();
    coinsLabel_->setObjectName(QStringLiteral("coinPill"));
    coinsLabel_->setAlignment(Qt::AlignCenter);
    auto *streakPill = new QFrame();
    streakPill->setObjectName(QStringLiteral("streakPill"));
    auto *streakLay = new QHBoxLayout(streakPill);
    streakLay->setContentsMargins(10, 3, 12, 3);
    streakLay->setSpacing(4);
    flame_ = new FlameWidget(24);
    streakLabel_ = new QLabel();
    streakLabel_->setObjectName(QStringLiteral("streakText"));
    streakLay->addWidget(flame_);
    streakLay->addWidget(streakLabel_);
    pills->addWidget(coinsLabel_);
    pills->addWidget(streakPill);
    pills->addStretch();
    profileLay->addLayout(pills);
    applySoftShadow(profile);
    root->addWidget(profile);

    // Помітна кнопка створення власного квесту — одразу під профілем.
    auto *createBtn = new QPushButton(Loc::tr("home.createQuest"));
    createBtn->setObjectName(QStringLiteral("createQuestBtn"));
    createBtn->setCursor(Qt::PointingHandCursor);
    createBtn->setMinimumHeight(48);
    connect(createBtn, &QPushButton::clicked, this, [this] {
        CustomQuestDialog dialog(session_, window());
        dialog.exec();
    });
    root->addWidget(createBtn);

    auto *roomsCaption = new QLabel(Loc::tr("home.rooms"));
    roomsCaption->setObjectName(QStringLiteral("sectionTitle"));
    roomsCaption->setWordWrap(true);
    root->addWidget(roomsCaption);

    auto *grid = new QGridLayout();
    grid->setContentsMargins(4, 4, 4, 8);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);
    int index = 0;
    for (RoomKind kind : kAllRooms) {
        auto *card = new RoomCard(kind);
        grid->addWidget(card, index / 2, index % 2);
        connect(card, &RoomCard::clicked, this, &HomePage::roomRequested);
        roomCards_.emplace_back(kind, card);
        ++index;
    }
    root->addLayout(grid);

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

QString HomePage::greetingFor(const QString& nick)
{
    const int h = QDateTime::currentDateTime().time().hour();
    Q_UNUSED(nick);
    if (h < 12) return Loc::tr("greet.morning");
    if (h >= 18) return Loc::tr("greet.evening");
    return Loc::tr("greet.day");
}

void HomePage::refresh()
{
    const auto& p = session_->player();
    const QString nick = QString::fromStdString(p.nickname());
    helloLabel_->setText(greetingFor(nick));
    avatar_->setFallbackText(nick);
    avatar_->setImage(session_->loadAvatar());
    nameLabel_->setText(nick);
    levelLabel_->setText(Loc::tr("home.level").arg(p.level()));
    xpBar_->setRange(0, std::max(1, p.xpToNextLevel()));
    xpBar_->setValue(p.xp());
    xpLabel_->setText(Loc::tr("home.xpToNext").arg(p.xp()).arg(p.xpToNextLevel()));
    coinsLabel_->setText(QStringLiteral("  🪙  %1  ").arg(session_->coins()));
    const int streak = session_->streak().currentStreak();
    streakLabel_->setText(Loc::plural("streak.days", streak));
    flame_->setSkin(session_->equippedId(ItemCategory::Flame));
    avatar_->setFrame(session_->equippedId(ItemCategory::Frame));

    const QString title = session_->equippedTitleText();
    levelLabel_->setText(title.isEmpty() ? Loc::tr("home.level").arg(p.level())
                                         : Loc::tr("home.level").arg(p.level()) + QStringLiteral("  ·  ") + title);

    int counts[8] = {0};
    for (const auto& q : session_->quests().all()) {
        if (!q->isCompletedToday())
            ++counts[static_cast<int>(roomFor(*q))];
    }
    for (const auto& [kind, card] : roomCards_)
        card->setAvailableCount(counts[static_cast<int>(kind)]);
}
