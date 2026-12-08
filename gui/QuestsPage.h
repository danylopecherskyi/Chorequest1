#pragma once

#include <QWidget>

class AppSession;
class QLabel;
class QProgressBar;
class QVBoxLayout;

class QuestsPage : public QWidget {
    Q_OBJECT
public:
    explicit QuestsPage(AppSession *session, QWidget *parent = nullptr);
    void refresh();

private:
    AppSession *session_ = nullptr;
    QLabel *progressCaption_ = nullptr;
    QProgressBar *progress_ = nullptr;
    QVBoxLayout *list_ = nullptr;
};
