#pragma once

#include "RoomUtils.h"
#include <QFrame>

class QLabel;
class QMouseEvent;

// Клікабельна картка кімнати. Клік (натиснути й відпустити всередині картки)
// випромінює clicked(kind).
class RoomCard : public QFrame {
    Q_OBJECT
public:
    RoomCard(RoomKind kind, QWidget *parent = nullptr);
    RoomKind kind() const { return kind_; }
    void setAvailableCount(int count);

signals:
    void clicked(RoomKind kind);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    RoomKind kind_;
    QLabel *countLabel_ = nullptr;
    bool pressed_ = false;
};
