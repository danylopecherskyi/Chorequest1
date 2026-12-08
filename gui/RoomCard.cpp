#include "RoomCard.h"
#include "Localization.h"
#include "UiFx.h"

#include <QLabel>
#include <QMouseEvent>
#include <QVBoxLayout>

RoomCard::RoomCard(RoomKind kind, QWidget *parent)
    : QFrame(parent), kind_(kind)
{
    setObjectName(roomObjectName(kind));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumHeight(118);
    setCursor(Qt::PointingHandCursor);

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->setSpacing(8);

    auto *icon = new QLabel(roomIcon(kind));
    icon->setObjectName(QStringLiteral("roomIcon"));
    icon->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    auto *title = new QLabel(roomTitle(kind));
    title->setObjectName(QStringLiteral("roomTitle"));
    title->setWordWrap(true);

    countLabel_ = new QLabel();
    countLabel_->setObjectName(QStringLiteral("roomCount"));
    countLabel_->setWordWrap(true);

    lay->addWidget(icon);
    lay->addStretch();
    lay->addWidget(title);
    lay->addWidget(countLabel_);

    applySoftShadow(this);
    setAvailableCount(0);
}

void RoomCard::setAvailableCount(int count)
{
    countLabel_->setText(count <= 0 ? Loc::tr("room.noQuests") : Loc::plural("room.count", count));
}

void RoomCard::mousePressEvent(QMouseEvent *event)
{
    pressed_ = (event->button() == Qt::LeftButton);
    if (!pressed_)
        QFrame::mousePressEvent(event);
}

void RoomCard::mouseReleaseEvent(QMouseEvent *event)
{
    const bool wasPressed = pressed_;
    pressed_ = false;
    if (wasPressed && event->button() == Qt::LeftButton && rect().contains(event->position().toPoint()))
        emit clicked(kind_);
    else
        QFrame::mouseReleaseEvent(event);
}
