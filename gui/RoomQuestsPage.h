#pragma once

#include "RoomUtils.h"
#include <QWidget>

class AppSession;
class QFrame;
class QLabel;
class QProgressBar;
class QScrollArea;
class QVBoxLayout;

// Сторінка зі списком квестів однієї кімнати. Відкривається кліком по RoomCard.
class RoomQuestsPage : public QWidget {
    Q_OBJECT
public:
    explicit RoomQuestsPage(AppSession *session, QWidget *parent = nullptr);
    void setRoom(RoomKind kind);

signals:
    void backRequested();

private:
    void refresh();

    AppSession *session_ = nullptr;
    RoomKind kind_ = RoomKind::Kitchen;
    QFrame *hero_ = nullptr;
    QLabel *iconLabel_ = nullptr;
    QLabel *titleLabel_ = nullptr;
    QLabel *captionLabel_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QScrollArea *scroll_ = nullptr;
    QVBoxLayout *list_ = nullptr;
};
