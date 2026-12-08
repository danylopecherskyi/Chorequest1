#pragma once

#include <QWidget>

class AppSession;
class AvatarWidget;
class FlameWidget;
class QPushButton;
class QLabel;
class QVBoxLayout;
class WeekChart;

class ProfilePage : public QWidget {
    Q_OBJECT
public:
    explicit ProfilePage(AppSession *session, QWidget *parent = nullptr);
    void refresh();

private:
    AppSession *session_ = nullptr;
    AvatarWidget *avatar_ = nullptr;
    QLabel *nameLabel_ = nullptr;
    QLabel *ageLabel_ = nullptr;
    QLabel *hobbiesLabel_ = nullptr;
    QLabel *goalLabel_ = nullptr;
    QLabel *levelLabel_ = nullptr;
    QLabel *xpLabel_ = nullptr;
    QLabel *doneLabel_ = nullptr;
    QLabel *streakLabel_ = nullptr;
    QLabel *coinsLabel_ = nullptr;
    FlameWidget *flame_ = nullptr;
    QPushButton *lightBtn_ = nullptr;
    QPushButton *darkBtn_ = nullptr;
    QPushButton *soundBtn_ = nullptr;
    QLabel *titleLabel_ = nullptr;
    // Статистика
    QLabel *totalXpLabel_ = nullptr;
    QLabel *bestStreakLabel_ = nullptr;
    QLabel *todayLabel_ = nullptr;
    QLabel *weekLabel_ = nullptr;
    WeekChart *weekChart_ = nullptr;
    QVBoxLayout *roomsList_ = nullptr;
    QVBoxLayout *recentList_ = nullptr;
};
