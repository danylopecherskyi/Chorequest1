#pragma once

#include <QImage>
#include <QString>
#include <QWidget>

namespace Avatar {

constexpr int kSize = 256; // аватар зберігається як квадрат 256×256

// Читає PNG/JPG (з урахуванням повороту EXIF), обрізає по центру до квадрата
// і зменшує до kSize×kSize. Порожнє зображення — помилка (error заповнюється).
QImage fromFile(const QString& path, QString *error = nullptr);

// Записує аватар у PNG (створюючи папки, якщо треба).
bool saveTo(const QImage& image, const QString& destPath);

} // namespace Avatar

// Круглий аватар із рамкою. Якщо зображення немає — коло з першою літерою нікнейма.
// Рамка — id предмета магазину ("frame_orange", "frame_royal" ...) або "" (стандартна).
// Q_OBJECT не потрібен: віджет лише малює себе.
class AvatarWidget : public QWidget {
public:
    explicit AvatarWidget(int diameter, QWidget *parent = nullptr);

    void setImage(const QImage& image);
    void setFallbackText(const QString& nickname); // береться перша літера
    void setFrame(const QString& frameItemId);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QImage image_;
    QString fallback_;
    QString frame_;
};
