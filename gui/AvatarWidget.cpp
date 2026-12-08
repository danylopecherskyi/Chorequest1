#include "AvatarWidget.h"
#include "FileImport.h"
#include "Localization.h"

#include "ThemeManager.h"

#include <QBrush>
#include <QBuffer>
#include <QColor>
#include <QConicalGradient>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QImageReader>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QSaveFile>

#include <algorithm>

namespace Avatar {

QImage fromFile(const QString& path, QString *error)
{
    // Байти читаємо самі: так працюють і звичайні шляхи, і content:// URI на Android.
    QString readError;
    const QByteArray bytes = FileImport::readAll(path, FileImport::kMaxReadBytes, &readError);
    if (bytes.isEmpty()) {
        if (error)
            *error = Loc::tr("avatar.openError").arg(readError);
        return {};
    }
    QBuffer buffer;
    buffer.setData(bytes);
    buffer.open(QIODevice::ReadOnly);

    QImageReader reader(&buffer);
    reader.setAutoTransform(true);

    // Для великих фото декодуємо одразу в зменшений розмір (коротша сторона ≈ kSize).
    const QSize original = reader.size();
    if (original.isValid() && std::min(original.width(), original.height()) > kSize) {
        QSize target = original;
        target.scale(kSize, kSize, Qt::KeepAspectRatioByExpanding);
        reader.setScaledSize(target);
    }

    QImage image = reader.read();
    if (image.isNull()) {
        if (error)
            *error = Loc::tr("avatar.openError").arg(reader.errorString());
        return {};
    }

    // Обрізаємо по центру до квадрата й приводимо до єдиного розміру.
    const int side = std::min(image.width(), image.height());
    image = image.copy((image.width() - side) / 2, (image.height() - side) / 2, side, side);
    if (side != kSize)
        image = image.scaled(kSize, kSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    return image.convertToFormat(QImage::Format_ARGB32);
}

bool saveTo(const QImage& image, const QString& destPath)
{
    if (image.isNull())
        return false;
    if (!QDir().mkpath(QFileInfo(destPath).absolutePath()))
        return false;
    // Атомарний запис (як у ProfileStore): збій або завершення процесу посеред запису не лишає
    // напівзаписаний avatar.png, на який посилається profile.json.
    QSaveFile file(destPath);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    if (!image.save(&file, "PNG")) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}

} // namespace Avatar

AvatarWidget::AvatarWidget(int diameter, QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(diameter, diameter);
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, [this] { update(); });
}

void AvatarWidget::setImage(const QImage& image)
{
    image_ = image;
    update();
}

void AvatarWidget::setFallbackText(const QString& nickname)
{
    const QString trimmed = nickname.trimmed();
    fallback_ = trimmed.isEmpty() ? QStringLiteral("🙂") : trimmed.left(1).toUpper();
    update();
}

void AvatarWidget::setFrame(const QString& frameItemId)
{
    frame_ = frameItemId;
    update();
}

void AvatarWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    const ThemeManager& theme = ThemeManager::instance();
    const bool royal = (frame_ == QLatin1String("frame_royal"));
    const bool platinum = (frame_ == QLatin1String("frame_platinum"));

    // Товщина рамки: престижні рамки товстіші. Королівська ще й має корону зверху.
    qreal ring = std::max<qreal>(3.0, width() / 36.0);
    if (platinum) ring *= 1.5;
    if (royal) ring *= 1.8;
    else if (!frame_.isEmpty()) ring *= 1.25;

    QRectF area = QRectF(rect());
    if (royal) {
        // Корона займає верхні 18 %, коло — решту й притиснуте до низу. Раніше коло починалося на
        // 0.16·w і мало висоту 0.88·w, тобто низ виходив за віджет (1.04·w) і рамка обрізалася.
        const qreal crownBand = width() * 0.18;
        const qreal side = width() - crownBand;
        area = QRectF((width() - side) / 2.0, crownBand, side, side);
    }
    const QRectF r = area.adjusted(ring / 2, ring / 2, -ring / 2, -ring / 2);

    QPainterPath circle;
    circle.addEllipse(r);

    p.save();
    p.setClipPath(circle);
    if (!image_.isNull()) {
        p.drawImage(r, image_);
    } else {
        p.fillRect(r, theme.color(QStringLiteral("primarySoft")));
        QFont f = font();
        f.setPixelSize(static_cast<int>(width() * 0.42));
        f.setBold(true);
        p.setFont(f);
        p.setPen(theme.color(QStringLiteral("primary")));
        p.drawText(r, Qt::AlignCenter, fallback_);
    }
    p.restore();

    // Рамка: однотонна або металевий конічний градієнт.
    QBrush ringBrush(theme.color(QStringLiteral("primary")));
    if (frame_ == QLatin1String("frame_orange"))
        ringBrush = QBrush(QColor("#FF8A1F"));
    else if (frame_ == QLatin1String("frame_red"))
        ringBrush = QBrush(QColor("#E5484D"));
    else if (frame_ == QLatin1String("frame_green"))
        ringBrush = QBrush(QColor("#2EC27E"));
    else if (platinum || royal) {
        QConicalGradient metal(r.center(), 45);
        if (platinum) {
            metal.setColorAt(0.00, QColor("#F8FBFD"));
            metal.setColorAt(0.25, QColor("#AEBBC6"));
            metal.setColorAt(0.50, QColor("#FFFFFF"));
            metal.setColorAt(0.75, QColor("#9FB0BD"));
            metal.setColorAt(1.00, QColor("#F8FBFD"));
        } else {
            metal.setColorAt(0.00, QColor("#FFE27A"));
            metal.setColorAt(0.25, QColor("#FF9F1C"));
            metal.setColorAt(0.50, QColor("#FFF1A8"));
            metal.setColorAt(0.75, QColor("#E08A00"));
            metal.setColorAt(1.00, QColor("#FFE27A"));
        }
        ringBrush = QBrush(metal);
    }
    p.setPen(QPen(ringBrush, ring));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(r);

    if (royal) {
        QFont f = font();
        f.setPixelSize(static_cast<int>(width() * 0.22));
        p.setFont(f);
        p.setPen(QColor("#FFC107"));
        p.drawText(QRectF(0, 0, width(), width() * 0.26), Qt::AlignHCenter | Qt::AlignVCenter,
                   QStringLiteral("👑"));
    }
}
