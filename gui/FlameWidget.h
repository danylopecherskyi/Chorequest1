#pragma once

#include <QString>
#include <QTimer>
#include <QWidget>

// Полум'я стріку. Скін — id предмета магазину: "" (звичайне), "flame_blue",
// "flame_purple", "flame_rainbow", "flame_royal". Мерехтить, поки віджет видно.
// Q_OBJECT не потрібен: віджет лише малює себе.
class FlameWidget : public QWidget {
public:
    explicit FlameWidget(int height = 28, QWidget *parent = nullptr);

    void setSkin(const QString& flameItemId);

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QString skin_;
    QTimer timer_;
    qreal time_ = 0.0;
};
