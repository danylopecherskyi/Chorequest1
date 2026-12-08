#include "ProfileDialog.h"
#include "AppSession.h"
#include "AvatarWidget.h"
#include "FileImport.h"
#include "LanguageBox.h"
#include "LayoutGuards.h"
#include "Localization.h"
#include "PlatformUi.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QStandardPaths>
#include <QStyle>
#include <QVBoxLayout>

namespace {

QLabel *makeFieldLabel(const QString& text)
{
    auto *label = new QLabel(text);
    label->setObjectName(QStringLiteral("formLabel"));
    return label;
}

QString& lastAvatarDirectory()
{
    static QString dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    return dir;
}

} // namespace

ProfileDialog::ProfileDialog(AppSession *session, Mode mode, QWidget *parent)
    : QDialog(parent), session_(session), mode_(mode)
{
    setObjectName(QStringLiteral("profileDialog"));
    setModal(true);

    // Вікно того ж розміру, що й головне, але не вище за екран — решта прокручується.
    const int availableHeight = QGuiApplication::primaryScreen()
                                    ? QGuiApplication::primaryScreen()->availableGeometry().height()
                                    : 860;
    PlatformUi::applyFixedSize(this, 430, qMin(mode_ == Onboarding ? 900 : 720, availableHeight - 60));
    PlatformUi::makeFullScreenDialog(this);

    outer_ = new QVBoxLayout(this);
    outer_->setContentsMargins(0, 0, 0, 0);
    buildUi();

    if (mode_ == Onboarding) {
        // Мова змінилася на екрані реєстрації — перебудовуємо екран, зберігши введене.
        connect(session_, &AppSession::languageChanged, this, &ProfileDialog::buildUi,
                Qt::QueuedConnection);
    }
}

void ProfileDialog::captureDraft()
{
    if (!nickname_)
        return;
    draft_.valid = true;
    draft_.nickname = nickname_->text();
    draft_.age = age_->text();
    draft_.hobbies = hobbies_->text();
    draft_.goal = goal_->text();
}

void ProfileDialog::buildUi()
{
    captureDraft();
    if (scroll_) {
        outer_->removeWidget(scroll_);
        delete scroll_; // разом з усіма полями; вказівники нижче обнуляємо
        scroll_ = nullptr;
        avatar_ = nullptr; nickname_ = nullptr; age_ = nullptr; hobbies_ = nullptr;
        goal_ = nullptr; message_ = nullptr; submitBtn_ = nullptr;
    }

    const bool editing = (mode_ == Edit);
    const UserProfile& current = session_->profile();
    setWindowTitle(editing ? Loc::tr("profileEdit.title") : QStringLiteral("ChoreQuest"));

    scroll_ = new PageScrollArea(); // лише вертикальна прокрутка, зсув убік = 0
    outer_->addWidget(scroll_);

    auto *inner = new QWidget();
    inner->setObjectName(QStringLiteral("pageInner"));
    auto *root = new QVBoxLayout(inner);
    root->setContentsMargins(26, 24, 26, 22);
    root->setSpacing(10);
    scroll_->setWidget(inner);

    // ---- шапка ----
    if (!editing) {
        // Вибір мови: екран реєстрації починається англійською, мову можна змінити одразу.
        auto *langRow = new QHBoxLayout();
        langRow->addStretch();
        langRow->addWidget(makeLanguageBox(session_));
        root->addLayout(langRow);

        auto *logo = new QLabel();
        logo->setAlignment(Qt::AlignCenter);
        logo->setPixmap(QPixmap(QStringLiteral(":/images/logo.png"))
                            .scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        root->addWidget(logo);

        auto *title = new QLabel(Loc::tr("welcome.title"));
        title->setObjectName(QStringLiteral("welcomeTitle"));
        title->setAlignment(Qt::AlignCenter);
        title->setWordWrap(true);
        root->addWidget(title);

        auto *text = new QLabel(Loc::tr("welcome.text"));
        text->setObjectName(QStringLiteral("welcomeText"));
        text->setAlignment(Qt::AlignCenter);
        text->setWordWrap(true);
        root->addWidget(text);
        root->addSpacing(8);
    } else {
        auto *title = new QLabel(Loc::tr("profileEdit.title"));
        title->setObjectName(QStringLiteral("homeTitle"));
        title->setWordWrap(true);
        root->addWidget(title);
        root->addSpacing(4);
    }

    // ---- початкові значення полів ----
    QString nick, age, hobbies, goal;
    if (draft_.valid) {
        nick = draft_.nickname; age = draft_.age; hobbies = draft_.hobbies; goal = draft_.goal;
    } else if (editing) {
        nick = current.nickname;
        age = current.age > 0 ? QString::number(current.age) : QString();
        hobbies = current.hobbies;
        goal = current.goal;
    } else {
        nick = session_->suggestedNickname();
    }

    // ---- аватар ----
    avatar_ = new AvatarWidget(120);
    avatar_->setFallbackText(nick);
    if (!pendingAvatar_.isNull())
        avatar_->setImage(pendingAvatar_);
    else if (editing)
        avatar_->setImage(session_->loadAvatar());
    avatar_->setFrame(session_->equippedId(ItemCategory::Frame)); // прев'ю з одягненою рамкою
    root->addWidget(avatar_, 0, Qt::AlignHCenter);

    auto *avatarBtn = new QPushButton(Loc::tr("avatar.choose"));
    avatarBtn->setObjectName(QStringLiteral("secondaryBtn"));
    avatarBtn->setCursor(Qt::PointingHandCursor);
    PlatformUi::touchTarget(avatarBtn);
    root->addWidget(avatarBtn, 0, Qt::AlignHCenter);
    root->addSpacing(6);

    // ---- поля ----
    root->addWidget(makeFieldLabel(Loc::tr("field.nickname")));
    nickname_ = new QLineEdit(nick);
    nickname_->setMaxLength(24);
    nickname_->setPlaceholderText(Loc::tr("field.nicknamePh"));
    root->addWidget(nickname_);

    root->addWidget(makeFieldLabel(Loc::tr("field.age")));
    age_ = new QLineEdit(age);
    age_->setValidator(new QIntValidator(1, 120, age_));
    age_->setMaxLength(3);
    age_->setPlaceholderText(Loc::tr("field.agePh"));
    root->addWidget(age_);

    root->addWidget(makeFieldLabel(Loc::tr("field.hobbies")));
    hobbies_ = new QLineEdit(hobbies);
    hobbies_->setMaxLength(120);
    hobbies_->setPlaceholderText(Loc::tr("field.hobbiesPh"));
    root->addWidget(hobbies_);

    root->addWidget(makeFieldLabel(Loc::tr("field.goal")));
    goal_ = new QLineEdit(goal);
    goal_->setMaxLength(160);
    goal_->setPlaceholderText(Loc::tr("field.goalPh"));
    root->addWidget(goal_);

    message_ = new QLabel();
    message_->setObjectName(QStringLiteral("photoStatus"));
    message_->setWordWrap(true);
    message_->setVisible(false);
    root->addWidget(message_);

    root->addStretch();

    // ---- кнопки ----
    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    QPushButton *cancel = nullptr;
    if (editing) {
        cancel = new QPushButton(Loc::tr("btn.cancel"));
        cancel->setObjectName(QStringLiteral("cancelBtn"));
        cancel->setCursor(Qt::PointingHandCursor);
        PlatformUi::touchTarget(cancel);
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        buttons->addWidget(cancel);
    }
    submitBtn_ = new QPushButton(editing ? Loc::tr("btn.save") : Loc::tr("btn.start"));
    submitBtn_->setObjectName(QStringLiteral("doneBtn"));
    submitBtn_->setCursor(Qt::PointingHandCursor);
    submitBtn_->setMinimumHeight(42);
    buttons->addWidget(submitBtn_, 1);
    root->addSpacing(6);
    root->addLayout(buttons);

    // Enter у полі має зберігати профіль, а не натискати «Choose Avatar» чи «Скасувати».
    avatarBtn->setAutoDefault(false);
    if (cancel)
        cancel->setAutoDefault(false);
    submitBtn_->setAutoDefault(true);
    submitBtn_->setDefault(true);

    connect(avatarBtn, &QPushButton::clicked, this, &ProfileDialog::chooseAvatar);
    connect(nickname_, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (pendingAvatar_.isNull() && session_->profile().avatar.isEmpty())
            avatar_->setFallbackText(text); // літера в колі змінюється разом з нікнеймом
        updateSubmitState();
    });
    connect(submitBtn_, &QPushButton::clicked, this, &ProfileDialog::submit);

    updateSubmitState();
}

void ProfileDialog::chooseAvatar()
{
    const QString path = QFileDialog::getOpenFileName(
        this, Loc::tr("avatar.pick"), lastAvatarDirectory(), Loc::tr("avatar.filter"));
    if (path.isEmpty())
        return;
    if (!FileImport::isContentUri(path)) // на Android це content:// URI без теки
        lastAvatarDirectory() = QFileInfo(path).absolutePath();

    QString error;
    const QImage image = Avatar::fromFile(path, &error);
    if (image.isNull()) {
        showMessage(error, true);
        return;
    }
    pendingAvatar_ = image;      // вже обрізаний до квадрата 256×256
    avatar_->setImage(image);    // кругле прев'ю
    showMessage(QString(), false);
}

void ProfileDialog::updateSubmitState()
{
    submitBtn_->setEnabled(!nickname_->text().trimmed().isEmpty());
}

void ProfileDialog::submit()
{
    if (!submitBtn_->isEnabled())
        return;

    UserProfile profile = session_->profile(); // зберігає мову, тему, прапорці
    profile.nickname = nickname_->text().trimmed();
    profile.age = age_->text().trimmed().toInt(); // порожньо або не число → 0 (не вказано)
    profile.hobbies = hobbies_->text().trimmed();
    profile.goal = goal_->text().trimmed();

    QString error;
    if (!session_->saveProfile(profile, pendingAvatar_, &error)) {
        showMessage(error, true);
        return;
    }
    accept();
}

void ProfileDialog::showMessage(const QString& text, bool error)
{
    message_->setText(text);
    message_->setVisible(!text.isEmpty());
    message_->setProperty("error", error);
    message_->style()->unpolish(message_);
    message_->style()->polish(message_);
}
