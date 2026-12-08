#include "QuestsPage.h"
#include "Localization.h"
#include "AppSession.h"
#include "CustomQuestDialog.h"
#include "LayoutGuards.h"
#include "QuestCard.h"

#include <algorithm>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

QuestsPage::QuestsPage(AppSession *session, QWidget *parent)
    : QWidget(parent), session_(session)
{
    setObjectName(QStringLiteral("page"));

    auto *scroll = new PageScrollArea(this); // лише вертикальна прокрутка, зсув убік = 0

    auto *inner = new QWidget();
    inner->setObjectName(QStringLiteral("pageInner"));
    auto *root = new QVBoxLayout(inner);
    root->setContentsMargins(20, 16, 20, 16);
    root->setSpacing(12);

    auto *title = new QLabel(Loc::tr("quests.title"));
    title->setObjectName(QStringLiteral("homeTitle"));
    auto *sub = new QLabel(Loc::tr("quests.sub"));
    sub->setObjectName(QStringLiteral("greeting"));
    sub->setWordWrap(true);
    root->addWidget(title);
    root->addWidget(sub);

    auto *createBtn = new QPushButton(Loc::tr("home.createQuest"));
    createBtn->setObjectName(QStringLiteral("createQuestBtn"));
    createBtn->setCursor(Qt::PointingHandCursor);
    createBtn->setMinimumHeight(46);
    connect(createBtn, &QPushButton::clicked, this, [this] {
        CustomQuestDialog dialog(session_, window());
        dialog.exec();
    });
    root->addWidget(createBtn);

    progressCaption_ = new QLabel();
    progressCaption_->setObjectName(QStringLiteral("sectionTitle"));
    progressCaption_->setWordWrap(true);
    progress_ = new QProgressBar();
    progress_->setObjectName(QStringLiteral("xpBar"));
    progress_->setTextVisible(false);
    progress_->setFixedHeight(12);
    root->addWidget(progressCaption_);
    root->addWidget(progress_);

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

void QuestsPage::refresh()
{
    discardLayoutItems(list_);

    int done = 0;
    int total = 0;
    for (const auto& q : session_->quests().all()) {
        ++total;
        if (q->isCompletedToday()) ++done;
        list_->addWidget(new QuestCard(session_, q->id()));
    }

    progress_->setRange(0, std::max(1, total));
    progress_->setValue(done);
    progressCaption_->setText(Loc::tr("quests.progress").arg(done).arg(total));
}
