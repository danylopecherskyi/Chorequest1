#include "FileImport.h"
#include "Localization.h"
#include "PhotoVerificationService.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QRegularExpression>
#include <QSize>

#include <cstring>

namespace {

constexpr int kRecompressMaxSide = 2560;
constexpr int kJpegQuality = 85;

void setError(QString *error, const QString& text)
{
    if (error)
        *error = text;
}

// Надто велике фото -> JPEG з довшою стороною до kRecompressMaxSide. Порожній результат — збій.
QByteArray recompressToJpeg(const QByteArray& data)
{
    QBuffer in;
    in.setData(data);
    if (!in.open(QIODevice::ReadOnly))
        return {};

    QImageReader reader(&in);
    reader.setAutoTransform(true); // поворот із EXIF «запікається» в піксели
    QSize size = reader.size();
    if (size.isValid() && qMax(size.width(), size.height()) > kRecompressMaxSide) {
        size.scale(kRecompressMaxSide, kRecompressMaxSide, Qt::KeepAspectRatio);
        reader.setScaledSize(size);
    }
    const QImage image = reader.read();
    if (image.isNull())
        return {};

    QByteArray out;
    QBuffer outBuffer(&out);
    if (!outBuffer.open(QIODevice::WriteOnly))
        return {};
    if (!image.save(&outBuffer, "JPG", kJpegQuality))
        return {};
    return out;
}

// Розширення з імені — лише запасний варіант для не-JPEG/PNG (його відхилить PhotoVerificationService).
QString guessSuffix(const QString& source)
{
    QString suffix = QFileInfo(source).suffix().toLower();
    suffix.remove(QRegularExpression(QStringLiteral("[^a-z0-9]")));
    return (suffix.isEmpty() || suffix.size() > 5) ? QStringLiteral("bin") : suffix;
}

} // namespace

bool FileImport::isContentUri(const QString& pathOrUri)
{
    return pathOrUri.startsWith(QLatin1String("content:"), Qt::CaseInsensitive);
}

QByteArray FileImport::readAll(const QString& pathOrUri, qint64 maxBytes, QString *error)
{
    // QFile на Android розуміє content:// (через ContentResolver), std::ifstream — ні.
    QFile in(pathOrUri);
    if (pathOrUri.isEmpty() || !in.open(QIODevice::ReadOnly)) {
        setError(error, Loc::tr("err.fileNotFound"));
        return {};
    }

    // size() у деяких провайдерів content:// недостовірний — читаємо шматками до кінця.
    QByteArray data;
    for (;;) {
        const QByteArray chunk = in.read(1 << 20);
        if (chunk.isEmpty())
            break;
        data += chunk;
        if (data.size() > maxBytes) {
            setError(error, Loc::tr("err.photoTooBig"));
            return {};
        }
    }
    if (data.isEmpty())
        setError(error, Loc::tr("err.fileNotFound"));
    return data;
}

QString FileImport::detectImageSuffix(const QByteArray& data)
{
    static const char kPng[8] = {char(0x89), 'P', 'N', 'G', '\r', '\n', char(0x1A), '\n'};
    if (data.size() >= 3 && static_cast<unsigned char>(data[0]) == 0xFF
        && static_cast<unsigned char>(data[1]) == 0xD8 && static_cast<unsigned char>(data[2]) == 0xFF)
        return QStringLiteral("jpg");
    if (data.size() >= 8 && std::memcmp(data.constData(), kPng, 8) == 0)
        return QStringLiteral("png");
    return {};
}

QString FileImport::importImage(const QString& source, const QString& destDir,
                                const QString& baseName, QString *error)
{
    QByteArray data = readAll(source, kMaxReadBytes, error);
    if (data.isEmpty())
        return {};

    QString suffix = detectImageSuffix(data);
    const bool tooBig = data.size() > PhotoVerificationService::kMaxImageBytes;
    if (tooBig || suffix.isEmpty()) {
        // Завелике фото або не JPEG/PNG (WebP, GIF, HEIC із деяких вибирачів Android): якщо Qt уміє
        // його декодувати — перекодуємо в JPEG, інакше воно потрапило б у сховище як «.bin»
        // і було б відхилене через формат.
        const QByteArray jpeg = recompressToJpeg(data);
        if (!jpeg.isEmpty() && jpeg.size() <= PhotoVerificationService::kMaxImageBytes) {
            data = jpeg;
            suffix = QStringLiteral("jpg");
        } else if (tooBig) {
            setError(error, Loc::tr("err.photoTooBig"));
            return {};
        }
    }
    if (suffix.isEmpty())
        suffix = guessSuffix(source);

    const QString dest = QDir(destDir).filePath(baseName + QLatin1Char('.') + suffix);
    QFile::remove(dest);
    QFile out(dest);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate) || out.write(data) != data.size()) {
        out.close();
        QFile::remove(dest);
        setError(error, Loc::tr("err.photoCopy"));
        return {};
    }
    out.close();
    return dest;
}
