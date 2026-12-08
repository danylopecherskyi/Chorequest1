#include "RoomQuestsPage.h"
#include "Localization.h"
#include "AppSession.h"
#include "LayoutGuards.h"
#include "PlatformUi.h"
#include "QuestCard.h"
#include "UiFx.h"

#include <algorithm>
#include <QFrame>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

RoomQuestsPage::RoomQuestsPage(AppSession *session, QWidget *parent)
    : QWidget(parent), session_(session)
{
    setObjectName(QStringLiteral("page"));

    // Одна й та сама сторінка обслуговує всі кімнати, тож смуга має лишатися під контролем.
    scroll_ = new PageScrollArea(this);

    auto *inner = new QWidget();
    inner->setObjectName(QStringLiteral("pageInner"));
    auto *root = new QVBoxLayout(inner);
    root->setContentsMargins(18, 14, 18, 20);
    root->setSpacing(14);

    auto *back = new QPushButton(Loc::tr("room.back"));
    back->setObjectName(QStringLiteral("backBtn"));
    back->setCursor(Qt::PointingHandCursor);
    PlatformUi::touchTarget(back);
    connect(back, &QPushButton::clicked, this, &RoomQuestsPage::backRequested);
    root->addWidget(back, 0, Qt::AlignLeft);

    hero_ = new QFrame();
    auto *heroLay = new QVBoxLayout(hero_);
    heroLay->setContentsMargins(18, 16, 18, 16);
    heroLay->setSpacing(6);
    iconLabel_ = new QLabel();
    iconLabel_->setObjectName(QStringLiteral("roomHeroIcon"));
    titleLabel_ = new QLabel();
    titleLabel_->setObjectName(QStringLiteral("roomHeroTitle"));
    titleLabel_->setWordWrap(true);
    captionLabel_ = new QLabel();
    captionLabel_->setObjectName(QStringLiteral("roomCount"));
    captionLabel_->setWordWrap(true);
    progress_ = new QProgressBar();
    progress_->setObjectName(QStringLiteral("xpBar"));
    progress_->setTextVisible(false);
    progress_->setFixedHeight(12);
    heroLay->addWidget(iconLabel_);
    heroLay->addWidget(titleLabel_);
    heroLay->addWidget(captionLabel_);
    heroLay->addSpacing(4);
    heroLay->addWidget(progress_);
    applySoftShadow(hero_);
    root->addWidget(hero_);

    list_ = new QVBoxLayout();
    list_->setSpacing(10);
    root->addLayout(list_);
    root->addStretch();

    scroll_->setWidget(inner);
    auto *wrap = new QVBoxLayout(this);
    wrap->setContentsMargins(0, 0, 0, 0);
    wrap->addWidget(scroll_);

    // Прихована сторінка оновлюється лише при показі (див. LazyRefresh), а не при кожному changed().
    auto *lazy = new LazyRefresh(this, [this] { refresh(); });
    connect(session_, &AppSession::changed, lazy, &LazyRefresh::request);
    setRoom(kind_);
}

void RoomQuestsPage::setRoom(RoomKind kind)
{
    kind_ = kind;

    // Сторінка спільна для всіх кімнат: нова кімната завжди відкривається зверху, без зсуву.
    scroll_->verticalScrollBar()->setValue(0);
    scroll_->horizontalScrollBar()->setValue(0);

    // Колір «героя» беремо зі стилів кімнати (QFrame#roomKitchen тощо).
    hero_->setObjectName(roomObjectName(kind_));
    hero_->style()->unpolish(hero_);
    hero_->style()->polish(hero_);

    iconLabel_->setText(roomIcon(kind_));
    titleLabel_->setText(roomTitle(kind_));
    refresh();
}

void RoomQuestsPage::refresh()
{
    discardLayoutItems(list_);

    std::vector<std::string> open, done;
    for (const auto& q : session_->quests().all()) {
        if (roomFor(*q) != kind_)
            continue;
        (q->isCompletedToday() ? done : open).push_back(q->id());
    }

    const int total = static_cast<int>(open.size() + done.size());
    const int doneCount = static_cast<int>(done.size());
    progress_->setRange(0, std::max(1, total));
    progress_->setValue(doneCount);

    if (total == 0) {
        captionLabel_->setText(Loc::tr("room.empty.title"));
        auto *empty = new QLabel(Loc::tr("room.empty.hint"));
        empty->setObjectName(QStringLiteral("greeting"));
        empty->setWordWrap(true);
        list_->addWidget(empty);
        return;
    }

    captionLabel_->setText(Loc::tr("room.doneToday").arg(doneCount).arg(total));

    // Спершу невиконані, потім виконані.
    for (const auto& id : open)
        list_->addWidget(new QuestCard(session_, id));
    for (const auto& id : done)
        list_->addWidget(new QuestCard(session_, id));
}
