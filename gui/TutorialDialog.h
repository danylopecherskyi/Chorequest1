#pragma once

#include <QDialog>
#include <QList>

class AppSession;
class QLabel;
class QPushButton;
class QStackedWidget;

// Туторіал з 4 екранів. Показується один раз: після «Begin Adventure» (або «Skip»)
// в profile.json записується tutorialCompleted = true.
class TutorialDialog : public QDialog {
    Q_OBJECT
public:
    explicit TutorialDialog(AppSession *session, QWidget *parent = nullptr);

private:
    void goTo(int index);
    void finish();

    AppSession *session_ = nullptr;
    QStackedWidget *pages_ = nullptr;
    QPushButton *nextBtn_ = nullptr;
    QPushButton *skipBtn_ = nullptr;
    QList<QLabel *> dots_;
    int index_ = 0;
};
