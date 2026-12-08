#include "TutorialDialog.h"
#include "AppSession.h"
#include "Localization.h"
#include "PlatformUi.h"
#include "RoomUtils.h"

#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScreen>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>

namespace {

struct Slide {
    const char16_t *icon; // порожньо — показуємо логотип
    const char *titleKey;
    const char *bodyKey;
};

const Slide kSlides[] = {
    {u"", "tut.1.title", "tut.1.body"},
    {u"📸", "tut.2.title", "tut.2.body"},
    {u"🏆", "tut.3.title", "tut.3.body"},
    {u"🏠", "tut.4.title", "tut.4.intro"},
};
constexpr int kSlideCount = static_cast<int>(sizeof(kSlides) / sizeof(kSlides[0]));

QWidget *makeSlide(const Slide& slide)
{
    auto *page = new QWidget();
    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(30, 20, 30, 10);
    lay->setSpacing(14);
    lay->addStretch();

    auto *icon = new QLabel();
    icon->setAlignment(Qt::AlignCenter);
    if (slide.icon[0] == u'\0') {
        icon->setPixmap(QPixmap(QStringLiteral(":/images/logo.png"))
                            .scaled(150, 150, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        icon->setObjectName(QStringLiteral("tutorialIcon"));
        icon->setText(QString::fromUtf16(slide.icon));
    }

    auto *title = new QLabel(Loc::tr(slide.titleKey));
    title->setObjectName(QStringLiteral("tutorialTitle"));
    title->setAlignment(Qt::AlignCenter);
    title->setWordWrap(true);

    QString bodyText = Loc::tr(slide.bodyKey);
    if (QByteArray(slide.bodyKey) == "tut.4.intro") { // четвертий екран: перелік кімнат
        bodyText += QStringLiteral("\n\n");
        for (RoomKind kind : kAllRooms)
            bodyText += QStringLiteral("• ") + roomTitle(kind) + QStringLiteral("\n");
        bodyText.chop(1);
    }
    auto *body = new QLabel(bodyText);
    body->setObjectName(QStringLiteral("tutorialBody"));
    body->setAlignment(Qt::AlignCenter);
    body->setWordWrap(true);

    lay->addWidget(icon);
    lay->addWidget(title);
    lay->addWidget(body);
    lay->addStretch();
    return page;
}

} // namespace

TutorialDialog::TutorialDialog(AppSession *session, QWidget *parent)
    : QDialog(parent), session_(session)
{
    setObjectName(QStringLiteral("tutorialDialog"));
    setWindowTitle(QStringLiteral("ChoreQuest"));
    setModal(true);

    const int availableHeight = QGuiApplication::primaryScreen()
                                    ? QGuiApplication::primaryScreen()->availableGeometry().height()
                                    : 860;
    PlatformUi::applyFixedSize(this, 430, qMin(780, availableHeight - 60));
    PlatformUi::makeFullScreenDialog(this);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 10, 0, 22);
    root->setSpacing(10);

    pages_ = new QStackedWidget();
    for (const Slide& slide : kSlides)
        pages_->addWidget(makeSlide(slide));
    root->addWidget(pages_, 1);

    // Крапки-індикатори.
    auto *dots = new QHBoxLayout();
    dots->setSpacing(8);
    dots->addStretch();
    for (int i = 0; i < kSlideCount; ++i) {
        auto *dot = new QLabel(QStringLiteral("●"));
        dot->setObjectName(QStringLiteral("dot"));
        dots_.push_back(dot);
        dots->addWidget(dot);
    }
    dots->addStretch();
    root->addLayout(dots);

    auto *buttons = new QVBoxLayout();
    buttons->setContentsMargins(30, 6, 30, 0);
    buttons->setSpacing(8);
    nextBtn_ = new QPushButton();
    nextBtn_->setObjectName(QStringLiteral("doneBtn"));
    nextBtn_->setCursor(Qt::PointingHandCursor);
    nextBtn_->setMinimumHeight(46);
    skipBtn_ = new QPushButton(Loc::tr("tut.skip"));
    skipBtn_->setObjectName(QStringLiteral("backBtn"));
    skipBtn_->setCursor(Qt::PointingHandCursor);
    PlatformUi::touchTarget(skipBtn_); // «Skip» — маленька кнопка-посилання
    buttons->addWidget(nextBtn_);
    buttons->addWidget(skipBtn_, 0, Qt::AlignHCenter);
    root->addLayout(buttons);

    connect(nextBtn_, &QPushButton::clicked, this, [this] {
        if (index_ + 1 >= kSlideCount)
            finish();
        else
            goTo(index_ + 1);
    });
    connect(skipBtn_, &QPushButton::clicked, this, &TutorialDialog::finish);

    goTo(0);
}

void TutorialDialog::goTo(int index)
{
    index_ = index;
    pages_->setCurrentIndex(index);
    const bool last = (index == kSlideCount - 1);
    nextBtn_->setText(last ? Loc::tr("tut.begin") : Loc::tr("tut.next"));
    skipBtn_->setVisible(!last);
    for (int i = 0; i < dots_.size(); ++i) {
        dots_[i]->setProperty("active", i == index);
        dots_[i]->style()->unpolish(dots_[i]);
        dots_[i]->style()->polish(dots_[i]);
    }
}

void TutorialDialog::finish()
{
    session_->setTutorialCompleted(true); // записується в profile.json
    accept();
}
