#pragma once

#include "RoomUtils.h"

#include <QWidget>

#include <utility>
#include <vector>

class AppSession;
class AvatarWidget;
class FlameWidget;
class RoomCard;
class QLabel;
class QProgressBar;
class QVBoxLayout;

class HomePage : public QWidget {
    Q_OBJECT
public:
    explicit HomePage(AppSession *session, QWidget *parent = nullptr);
    void refresh();

signals:
    // Користувач клікнув кімнату — MainWindow відкриє список її квестів.
    void roomRequested(RoomKind kind);

private:
    static QString greetingFor(const QString& nick);

    AppSession *session_ = nullptr;
    QLabel *nameLabel_ = nullptr;
    AvatarWidget *avatar_ = nullptr;
    QLabel *helloLabel_ = nullptr;
    QLabel *levelLabel_ = nullptr;
    QLabel *xpLabel_ = nullptr;
    QLabel *coinsLabel_ = nullptr;
    QLabel *streakLabel_ = nullptr; // текст у пілюлі стріку
    QProgressBar *xpBar_ = nullptr;
    FlameWidget *flame_ = nullptr;
    std::vector<std::pair<RoomKind, RoomCard *>> roomCards_;
};
