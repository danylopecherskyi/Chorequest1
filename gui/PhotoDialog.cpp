#include "PhotoDialog.h"
#include "Localization.h"
#include "AppSession.h"
#include "FileImport.h"
#include "PlatformUi.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImage>
#include <QImageReader>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QStandardPaths>
#include <QStyle>
#include <QVBoxLayout>

namespace {
constexpr int kPreviewW = 320;
constexpr int kPreviewH = 210;

// Прев'ю на Android не ширше за екран: фіксовані 320 px + поля 40 px не вміщаються у вузькі телефони.
int previewWidth()
{
    const int screen = PlatformUi::screenWidth();
    if (!PlatformUi::isAndroid() || screen <= 0)
        return kPreviewW;
    return qBound(160, screen - 76, kPreviewW); // екран − 32 (стеля діалогу) − 2×20 (поля) − запас
}

QString& lastDirectory()
{
    static QString dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    return dir;
}
}

PhotoDialog::PhotoDialog(AppSession *session, const std::string& questId, QWidget *parent)
    : QDialog(parent), session_(session), questId_(questId)
{
    setObjectName(QStringLiteral("photoDialog"));
    setWindowTitle(Loc::tr("photo.title"));
    setModal(true);
    PlatformUi::applyFixedWidth(this, 380);
    PlatformUi::limitToScreenWidth(this);

    auto quest = session_->quests().findById(questId_);
    const QString title = quest ? QString::fromStdString(quest->title()) : QString();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto *caption = new QLabel(Loc::tr("photo.caption"));
    caption->setObjectName(QStringLiteral("greeting"));
    auto *name = new QLabel(title);
    name->setObjectName(QStringLiteral("profileName"));
    name->setWordWrap(true);
    root->addWidget(caption);
    root->addWidget(name);

    session_->refreshAiConfig();
    auto *aiInfo = new QLabel(session_->aiStatusText());
    aiInfo->setObjectName(QStringLiteral("photoStatus"));
    aiInfo->setWordWrap(true);
    root->addWidget(aiInfo);

    preview_ = new QLabel(Loc::tr("photo.none"));
    preview_->setObjectName(QStringLiteral("photoPreview"));
    preview_->setAlignment(Qt::AlignCenter);
    previewW_ = previewWidth();
    preview_->setFixedSize(previewW_, kPreviewH);
    root->addWidget(preview_, 0, Qt::AlignHCenter);

    chooseBtn_ = new QPushButton(Loc::tr("photo.choose"));
    chooseBtn_->setObjectName(QStringLiteral("secondaryBtn"));
    chooseBtn_->setCursor(Qt::PointingHandCursor);
    PlatformUi::touchTarget(chooseBtn_);
    root->addWidget(chooseBtn_);

    status_ = new QLabel();
    status_->setObjectName(QStringLiteral("photoStatus"));
    status_->setWordWrap(true);
    status_->setVisible(false);
    root->addWidget(status_);

    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    cancelBtn_ = new QPushButton(Loc::tr("btn.cancel"));
    cancelBtn_->setObjectName(QStringLiteral("secondaryBtn"));
    cancelBtn_->setCursor(Qt::PointingHandCursor);
    PlatformUi::touchTarget(cancelBtn_);
    submitBtn_ = new QPushButton(Loc::tr("btn.confirm"));
    submitBtn_->setObjectName(QStringLiteral("doneBtn"));
    submitBtn_->setCursor(Qt::PointingHandCursor);
    submitBtn_->setEnabled(false);
    PlatformUi::touchTarget(submitBtn_);
    buttons->addWidget(cancelBtn_);
    buttons->addWidget(submitBtn_, 1);
    root->addLayout(buttons);

    connect(chooseBtn_, &QPushButton::clicked, this, &PhotoDialog::choosePhoto);
    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);
    connect(submitBtn_, &QPushButton::clicked, this, &PhotoDialog::submit);
}

void PhotoDialog::choosePhoto()
{
    const QString path = QFileDialog::getOpenFileName(
        this, Loc::tr("photo.pick"), lastDirectory(),
        Loc::tr("photo.filter"));
    if (path.isEmpty())
        return;

    // На Android path — content:// URI: теки в нього немає, запам'ятовувати нічого.
    if (!FileImport::isContentUri(path))
        lastDirectory() = QFileInfo(path).absolutePath();
    photoPath_ = path;
    submitBtn_->setEnabled(true);
    setStatus(QString(), false);
    showPreview(path); // якщо файл не прочитався — сам покаже помилку й вимкне «Submit»
}

void PhotoDialog::showPreview(const QString& path)
{
    // Читаємо байти через QFile (працює і з content://), а QImageReader — з пам'яті.
    QString readError;
    const QByteArray bytes = FileImport::readAll(path, FileImport::kMaxReadBytes, &readError);
    if (bytes.isEmpty()) {
        photoPath_.clear();
        submitBtn_->setEnabled(false);
        preview_->setPixmap(QPixmap());
        preview_->setText(Loc::tr("photo.noPreview"));
        setStatus(readError, true);
        return;
    }
    QBuffer buffer;
    buffer.setData(bytes);
    buffer.open(QIODevice::ReadOnly);

    // QImageReader декодує одразу в зменшений розмір і враховує поворот із EXIF.
    QImageReader reader(&buffer);
    reader.setAutoTransform(true);
    QSize size = reader.size();
    if (size.isValid()) {
        size.scale(previewW_, kPreviewH, Qt::KeepAspectRatio);
        reader.setScaledSize(size);
    }
    const QImage image = reader.read();
    if (image.isNull()) {
        preview_->setPixmap(QPixmap());
        preview_->setText(Loc::tr("photo.noPreview"));
        return;
    }
    preview_->setText(QString());
    preview_->setPixmap(QPixmap::fromImage(image));
}

void PhotoDialog::submit()
{
    if (photoPath_.isEmpty())
        return;

    // Перевірка синхронна й обробляє події: без цього «Скасувати» під час перевірки закрив би
    // діалог, а квест усе одно був би зарахований.
    chooseBtn_->setEnabled(false);
    cancelBtn_->setEnabled(false);
    submitBtn_->setEnabled(false);
    setProperty("cqBusy", true); // Android «Назад» не закриває діалог під час перевірки
    setStatus(session_->aiActive() ? Loc::tr("photo.checkingAi")
                                    : Loc::tr("photo.checking"), false);
    QCoreApplication::processEvents(); // синхронний виклик: покажемо статус до початку перевірки

    const QuestCompletion result = session_->completeQuest(questId_, photoPath_);
    if (result.ok) {
        accept();
        return;
    }

    setProperty("cqBusy", false);
    chooseBtn_->setEnabled(true);
    cancelBtn_->setEnabled(true);
    submitBtn_->setEnabled(true);
    setStatus(result.error, true);
}

void PhotoDialog::setStatus(const QString& text, bool error)
{
    status_->setText(text);
    status_->setVisible(!text.isEmpty());
    status_->setProperty("error", error);
    status_->style()->unpolish(status_);
    status_->style()->polish(status_);
}
