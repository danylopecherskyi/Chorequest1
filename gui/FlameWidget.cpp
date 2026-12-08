#include "FlameWidget.h"
#include "PlatformUi.h"

#include <QColor>
#include <QGuiApplication>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

#include <cmath>

namespace {

// Контур полум'я в координатах 100×120 (низ — по центру).
QPainterPath flamePath()
{
    QPainterPath p;
    p.moveTo(50, 118);
    p.cubicTo(10, 118, 6, 78, 28, 52);
    p.cubicTo(30, 70, 40, 72, 44, 62);
    p.cubicTo(48, 40, 40, 20, 56, 2);
    p.cubicTo(60, 30, 96, 50, 94, 82);
    p.cubicTo(92, 104, 74, 118, 50, 118);
    p.closeSubpath();
    return p;
}

struct FlameColors {
    QColor outerTop, outerBottom, innerTop, innerBottom;
};

FlameColors colorsFor(const QString& skin, qreal time)
{
    if (skin == QLatin1String("flame_blue"))
        return {QColor("#5CE0FF"), QColor("#1650FF"), QColor("#E8FCFF"), QColor("#7BD8FF")};
    if (skin == QLatin1String("flame_purple"))
        return {QColor("#E09BFF"), QColor("#6A1FD6"), QColor("#F8E9FF"), QColor("#C58BFF")};
    if (skin == QLatin1String("flame_rainbow")) {
        const qreal h = std::fmod(time * 0.25, 1.0); // колір повільно «пливе» по колу
        return {QColor::fromHsvF(h, 0.85, 1.0),
                QColor::fromHsvF(std::fmod(h + 0.5, 1.0), 0.9, 0.95),
                QColor::fromHsvF(std::fmod(h + 0.15, 1.0), 0.25, 1.0),
                QColor::fromHsvF(std::fmod(h + 0.3, 1.0), 0.6, 1.0)};
    }
    if (skin == QLatin1String("flame_royal"))
        return {QColor("#FFE27A"), QColor("#7B2FF7"), QColor("#FFFFFF"), QColor("#FFD54A")};
    return {QColor("#FFB000"), QColor("#FF5A00"), QColor("#FFF2A0"), QColor("#FFC400")};
}

} // namespace

FlameWidget::FlameWidget(int height, QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(static_cast<int>(height * 0.82), height);
    timer_.setInterval(60);
    connect(&timer_, &QTimer::timeout, this, [this] {
        time_ += 0.06;
        update();
    });
    if (PlatformUi::isAndroid()) {
        // У фоні (згорнутий застосунок) анімація нікому не потрібна, а таймер їсть батарею.
        connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
            if (state == Qt::ApplicationActive) {
                if (isVisible())
                    timer_.start();
            } else {
                timer_.stop();
            }
        });
    }
}

void FlameWidget::setSkin(const QString& flameItemId)
{
    skin_ = flameItemId;
    update();
}

void FlameWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!PlatformUi::isAndroid() || QGuiApplication::applicationState() == Qt::ApplicationActive)
        timer_.start();
}

void FlameWidget::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    timer_.stop();
}

void FlameWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Мерехтіння: легке розтягування по висоті від низу.
    const qreal flicker = 1.0 + 0.04 * std::sin(time_ * 9.0) + 0.02 * std::sin(time_ * 23.0);
    p.translate(width() / 2.0, height());
    p.scale(width() / 100.0, flicker * height() / 120.0);
    p.translate(-50, -120);

    const FlameColors c = colorsFor(skin_, time_);

    QLinearGradient outer(0, 0, 0, 120);
    outer.setColorAt(0.0, c.outerTop);
    outer.setColorAt(1.0, c.outerBottom);
    p.setPen(Qt::NoPen);
    p.setBrush(outer);
    const QPainterPath path = flamePath();
    p.drawPath(path);

    // Внутрішній язичок: те саме полум'я, зменшене до низу по центру.
    p.save();
    p.translate(50, 118);
    p.scale(0.55, 0.55);
    p.translate(-50, -118);
    QLinearGradient inner(0, 0, 0, 120);
    inner.setColorAt(0.0, c.innerTop);
    inner.setColorAt(1.0, c.innerBottom);
    p.setBrush(inner);
    p.drawPath(path);
    p.restore();

    // Королівська енергія: іскорки навколо полум'я.
    if (skin_ == QLatin1String("flame_royal")) {
        for (int i = 0; i < 5; ++i) {
            const qreal a = time_ * 2.2 + i * 1.256;
            const qreal x = 50 + 46 * std::cos(a);
            const qreal y = 60 + 52 * std::sin(a * 0.9 + i);
            const qreal pulse = 0.5 + 0.5 * std::sin(time_ * 6.0 + i * 2.0);
            QColor spark(i % 2 ? "#FFE27A" : "#C9A0FF");
            spark.setAlphaF(0.35 + 0.65 * pulse);
            p.setBrush(spark);
            p.drawEllipse(QPointF(x, y), 3.5 + 3.0 * pulse, 3.5 + 3.0 * pulse);
        }
    }
}
