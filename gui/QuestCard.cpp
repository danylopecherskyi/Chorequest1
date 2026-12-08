#include "QuestCard.h"
#include "AppSession.h"
#include "Economy.h"
#include "LayoutGuards.h"
#include "Localization.h"
#include "PhotoDialog.h"
#include "PlatformUi.h"
#include "RoomUtils.h"
#include "UiFx.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

QuestCard::QuestCard(AppSession *session, const std::string& questId, QWidget *parent)
    : QFrame(parent), session_(session), questId_(questId)
{
    setObjectName(QStringLiteral("questCard"));
    applySoftShadow(this);
    refresh();
}

QString QuestCard::durationHint(int xp)
{
    if (xp <= 20) return Loc::tr("dur.5");
    if (xp <= 40) return Loc::tr("dur.5to10");
    return Loc::tr("dur.15to20");
}

QString QuestCard::iconFor(const QString& title)
{
    const QString t = title.toLower();
    if (t.contains(u"посуд")) return QStringLiteral("🥣");
    if (t.contains(u"пил") || t.contains(u"стільниц") || t.contains(u"кімнат")) return QStringLiteral("🧹");
    if (t.contains(u"прат") || t.contains(u"білиз")) return QStringLiteral("👕");
    if (t.contains(u"ванн")) return QStringLiteral("🛁");
    if (t.contains(u"смітт")) return QStringLiteral("🗑️");
    if (t.contains(u"квіт")) return QStringLiteral("🌿");
    if (t.contains(u"їж") || t.contains(u"вечер")) return QStringLiteral("🍳");
    if (t.contains(u"заряд") || t.contains(u"прогул")) return QStringLiteral("🚶");
    if (t.contains(u"двір") || t.contains(u"двор") || t.contains(u"газон") || t.contains(u"город")) return QStringLiteral("🌳");
    if (t.contains(u"вітальн") || t.contains(u"пилосос")) return QStringLiteral("🛋️");
    return QStringLiteral("✨");
}

void QuestCard::refresh()
{
    if (layout()) {
        QLayout *old = layout();
        QLayoutItem *child = nullptr;
        while ((child = old->takeAt(0)) != nullptr) {
            if (child->widget())
                child->widget()->deleteLater();
            delete child;
        }
        delete old;
    }

    auto q = session_->quests().findById(questId_);
    if (!q)
        return;

    const bool done = q->isCompletedToday();
    setProperty("done", done);

    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(14, 12, 14, 12);
    row->setSpacing(12);

    auto *icon = new QLabel(q->isCustom() ? roomIcon(roomFor(*q)) : iconFor(QString::fromStdString(q->title())));
    icon->setObjectName(QStringLiteral("questIcon"));
    icon->setFixedSize(44, 44);
    icon->setAlignment(Qt::AlignCenter);

    auto *textCol = new QVBoxLayout();
    textCol->setSpacing(2);
    auto *title = new QLabel(Loc::questTitle(*q));
    title->setObjectName(done ? QStringLiteral("questTitleDone") : QStringLiteral("questTitle"));
    title->setWordWrap(true);
    allowShrink(title); // назва свого квесту може бути одним довгим словом
    const int coins = Economy::coinsForDifficulty(q->difficulty());
    QString metaText = durationHint(q->xpReward()) + QStringLiteral("  ·  +%1 🪙").arg(coins);
    if (q->difficulty() == Difficulty::Epic)
        metaText = Loc::tr("quest.epic") + QStringLiteral("  ·  ") + metaText;
    auto *meta = new QLabel(metaText);
    meta->setObjectName(QStringLiteral("questMeta"));
    meta->setWordWrap(true); // без переносу мінімальна ширина = усьому рядку («💎 Epic · 15-20 min · +50 🪙»)
    allowShrink(meta);
    textCol->addWidget(title);
    const QString description = Loc::questDescription(*q);
    if (!description.isEmpty()) {
        auto *desc = new QLabel(description);
        desc->setObjectName(QStringLiteral("questMeta"));
        desc->setWordWrap(true);
        allowShrink(desc);
        textCol->addWidget(desc);
    }
    textCol->addWidget(meta);

    auto *xp = new QLabel(Loc::tr("quest.xp").arg(q->xpReward()));
    xp->setObjectName(QStringLiteral("xpChip"));
    xp->setAlignment(Qt::AlignCenter);

    // Права колонка: чип XP над кнопкою/галочкою. Раніше вони стояли в одному ряду з текстом
    // (≈ +59 px до мінімальної ширини картки) і на вузьких екранах виштовхувалися за край.
    auto *right = new QVBoxLayout();
    right->setSpacing(6);
    right->addStretch();
    right->addWidget(xp, 0, Qt::AlignRight);

    row->addWidget(icon);
    row->addLayout(textCol, 1);
    row->addLayout(right);

    if (done) {
        auto *ok = new QLabel(QStringLiteral("✓"));
        ok->setObjectName(QStringLiteral("doneCircle"));
        ok->setFixedSize(28, 28);
        ok->setAlignment(Qt::AlignCenter);
        right->addWidget(ok, 0, Qt::AlignRight);
    } else {
        auto *btn = new QPushButton(Loc::tr("quest.button"));
        btn->setObjectName(QStringLiteral("doneBtn"));
        btn->setToolTip(Loc::tr("quest.button.tip"));
        btn->setCursor(Qt::PointingHandCursor);
        PlatformUi::touchTarget(btn); // ~34 px за стилем — замало для пальця
        connect(btn, &QPushButton::clicked, this, [this] {
            // Квест зараховується всередині діалогу після перевірки фото. Після успіху
            // AppSession::changed перебудує списки, тож тут `this` більше не чіпаємо.
            PhotoDialog dialog(session_, questId_, window());
            dialog.exec();
        });
        right->addWidget(btn, 0, Qt::AlignRight);
    }
    right->addStretch();

    style()->unpolish(this);
    style()->polish(this);
}
