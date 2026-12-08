#pragma once

#include <QWidget>

class AppSession;
class QVBoxLayout;

class RewardsPage : public QWidget {
    Q_OBJECT
public:
    explicit RewardsPage(AppSession *session, QWidget *parent = nullptr);
    void refresh();

private:
    AppSession *session_ = nullptr;
    QVBoxLayout *list_ = nullptr;
};
