#pragma once

#include <QByteArray>
#include <QString>

// Читання фото й аватарів і зі звичайних шляхів, і з content:// URI (Android Storage Access
// Framework). std::ifstream та std::filesystem content:// не відкривають — лише QFile.
namespace FileImport {

// Верхня межа читання. Фото більше за PhotoVerificationService::kMaxImageBytes стискаються
// до JPEG під час імпорту (камери телефонів дають 20-40 МБ).
constexpr qint64 kMaxReadBytes = 64LL * 1024 * 1024;

bool isContentUri(const QString& pathOrUri);

// Читає весь файл або URI. Порожній результат — помилка (текст — в error, якщо він не nullptr).
QByteArray readAll(const QString& pathOrUri, qint64 maxBytes, QString *error = nullptr);

// "jpg" / "png" за сигнатурою файлу або порожній рядок.
QString detectImageSuffix(const QByteArray& data);

// Копіює фото (шлях або content:// URI) у destDir/baseName.<jpg|png>. Формат визначається за
// вмістом, а не за іменем (в URI розширення зазвичай немає). Повертає локальний шлях
// або порожній рядок (тоді error заповнено).
QString importImage(const QString& source, const QString& destDir, const QString& baseName,
                    QString *error = nullptr);

} // namespace FileImport
