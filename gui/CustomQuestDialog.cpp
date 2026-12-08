#include "CustomQuestDialog.h"
#include "AppSession.h"
#include "Celebration.h"
#include "Localization.h"
#include "PlatformUi.h"
#include "RoomUtils.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

CustomQuestDialog::CustomQuestDialog(AppSession *session, QWidget *parent)
    : QDialog(parent), session_(session)
{
    setObjectName(QStringLiteral("profileDialog"));
    setWindowTitle(Loc::tr("cq.title"));
    setModal(true);
    PlatformUi::applyFixedWidth(this, 400);
    PlatformUi::limitToScreenWidth(this);

    auto *root = new QVBoxLayout(this);
    // Android: вужчі бічні поля — рядок кнопок «Скасувати | Створити» у німецькій на 320 dp інакше не вміщається.
    const int side = PlatformUi::isAndroid() ? 18 : 24;
    root->setContentsMargins(side, 22, side, 20);
    root->setSpacing(8);

    auto *heading = new QLabel(Loc::tr("home.createQuest"));
    heading->setObjectName(QStringLiteral("homeTitle"));
    heading->setWordWrap(true);
    root->addWidget(heading);
    root->addSpacing(4);

    auto label = [](const QString& text) {
        auto *l = new QLabel(text);
        l->setObjectName(QStringLiteral("formLabel"));
        return l;
    };

    root->addWidget(label(Loc::tr("cq.name")));
    title_ = new QLineEdit();
    title_->setMaxLength(60);
    title_->setPlaceholderText(Loc::tr("cq.namePh"));
    root->addWidget(title_);

    root->addWidget(label(Loc::tr("cq.desc")));
    description_ = new QPlainTextEdit();
    description_->setPlaceholderText(Loc::tr("cq.descPh"));
    description_->setFixedHeight(84);
    root->addWidget(description_);

    root->addWidget(label(Loc::tr("cq.room")));
    room_ = new QComboBox();
    for (RoomKind kind : kAllRooms)
        room_->addItem(roomIcon(kind) + QStringLiteral("  ") + roomTitle(kind), static_cast<int>(kind));
    root->addWidget(room_);

    estimateBtn_ = new QPushButton(Loc::tr("cq.estimate"));
    estimateBtn_->setObjectName(QStringLiteral("secondaryBtn"));
    estimateBtn_->setCursor(Qt::PointingHandCursor);
    PlatformUi::touchTarget(estimateBtn_);
    root->addSpacing(4);
    root->addWidget(estimateBtn_);

    status_ = new QLabel();
    status_->setObjectName(QStringLiteral("photoStatus"));
    status_->setWordWrap(true);
    status_->setVisible(false);
    root->addWidget(status_);

    root->addSpacing(6);
    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    cancelBtn_ = new QPushButton(Loc::tr("btn.cancel"));
    cancelBtn_->setObjectName(QStringLiteral("cancelBtn"));
    cancelBtn_->setCursor(Qt::PointingHandCursor);
    PlatformUi::touchTarget(cancelBtn_);
    createBtn_ = new QPushButton(Loc::tr("cq.create"));
    createBtn_->setObjectName(QStringLiteral("doneBtn"));
    createBtn_->setCursor(Qt::PointingHandCursor);
    createBtn_->setMinimumHeight(42);
    buttons->addWidget(cancelBtn_);
    buttons->addWidget(createBtn_, 1);
    root->addLayout(buttons);

    // Enter у полі назви створює квест, а не натискає «Скасувати» / «Оцінити».
    cancelBtn_->setAutoDefault(false);
    estimateBtn_->setAutoDefault(false);
    createBtn_->setAutoDefault(true);
    createBtn_->setDefault(true);

    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);
    connect(estimateBtn_, &QPushButton::clicked, this, [this] { estimate(); });
    connect(createBtn_, &QPushButton::clicked, this, &CustomQuestDialog::submit);
    // Будь-яка зміна тексту чи кімнати робить попередню оцінку застарілою.
    connect(title_, &QLineEdit::textChanged, this, [this] { invalidateEstimate(); });
    connect(description_, &QPlainTextEdit::textChanged, this, [this] { invalidateEstimate(); });
    connect(room_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { invalidateEstimate(); });
}

void CustomQuestDialog::invalidateEstimate()
{
    estimatedXp_ = 0;
    showStatus(QString(), false);
}

void CustomQuestDialog::showStatus(const QString& text, bool error)
{
    status_->setText(text);
    status_->setVisible(!text.isEmpty());
    status_->setProperty("error", error);
    status_->style()->unpolish(status_);
    status_->style()->polish(status_);
}

bool CustomQuestDialog::estimate()
{
    const QString title = title_->text().trimmed();
    if (title.isEmpty()) {
        showStatus(Loc::tr("cq.needTitle"), true);
        return false;
    }

    // Оцінка синхронна й обробляє події: блокуємо й «Скасувати», щоб діалог не закрився посеред запиту.
    estimateBtn_->setEnabled(false);
    createBtn_->setEnabled(false);
    cancelBtn_->setEnabled(false);
    setProperty("cqBusy", true); // Android «Назад» не закриває діалог під час запиту
    showStatus(Loc::tr("cq.estimating"), false);
    QCoreApplication::processEvents(); // показати статус до початку запиту

    const RoomKind room = static_cast<RoomKind>(room_->currentData().toInt());
    const AppSession::XpEstimateResult result =
        session_->estimateQuestXp(title, description_->toPlainText().trimmed(), room);

    setProperty("cqBusy", false);
    estimateBtn_->setEnabled(true);
    createBtn_->setEnabled(true);
    cancelBtn_->setEnabled(true);
    estimatedXp_ = result.xp;
    QString text = result.viaGemini ? Loc::tr("cq.xpResult").arg(result.xp) : result.note;
    if (result.viaGemini && !result.explanation.isEmpty())
        text += QStringLiteral("\n") + result.explanation;
    showStatus(text, false);
    return true;
}

void CustomQuestDialog::submit()
{
    const QString title = title_->text().trimmed();
    if (title.isEmpty()) {
        showStatus(Loc::tr("cq.needTitle"), true);
        return;
    }
    if (estimatedXp_ <= 0 && !estimate())
        return; // оцінюємо автоматично, якщо користувач не натискав кнопку
    if (!isVisible())
        return; // діалог закрили (Back/Escape) під час оцінки — квест не створюємо

    const RoomKind room = static_cast<RoomKind>(room_->currentData().toInt());
    session_->createCustomQuest(title, description_->toPlainText().trimmed(), room, estimatedXp_);

    CelebrationSpec spec;
    spec.headline = Loc::tr("cq.created");
    spec.icon = QStringLiteral("✨");
    spec.subtitle = Loc::tr("cq.createdBody").arg(title, roomTitle(room));
    spec.xp = estimatedXp_;
    spec.confetti = 1;
    spec.sound = QStringLiteral("daily");
    CelebrationDialog(spec, this).exec();
    accept();
}
