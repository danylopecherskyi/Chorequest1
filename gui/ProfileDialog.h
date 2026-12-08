#pragma once

#include <QDialog>
#include <QImage>
#include <QString>

class AppSession;
class AvatarWidget;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QVBoxLayout;

// Один діалог для двох сценаріїв:
//  - Onboarding: екран вітання при першому запуску (логотип, опис, мова, створення профілю);
//  - Edit: редагування існуючого профілю (нікнейм, аватар, хобі, ціль, вік).
// Профіль записується через AppSession::saveProfile лише після натискання «Зберегти».
// У режимі Onboarding діалог перебудовується при зміні мови, зберігаючи введене.
class ProfileDialog : public QDialog {
    Q_OBJECT
public:
    enum Mode { Onboarding, Edit };

    ProfileDialog(AppSession *session, Mode mode, QWidget *parent = nullptr);

private:
    struct Draft {
        bool valid = false;
        QString nickname, age, hobbies, goal;
    };

    void buildUi();
    void captureDraft();
    void chooseAvatar();
    void updateSubmitState();
    void submit();
    void showMessage(const QString& text, bool error);

    AppSession *session_ = nullptr;
    Mode mode_ = Onboarding;
    QImage pendingAvatar_;       // новий аватар (ще не збережений)
    Draft draft_;
    QVBoxLayout *outer_ = nullptr;
    QScrollArea *scroll_ = nullptr;
    AvatarWidget *avatar_ = nullptr;
    QLineEdit *nickname_ = nullptr;
    QLineEdit *age_ = nullptr;
    QLineEdit *hobbies_ = nullptr;
    QLineEdit *goal_ = nullptr;
    QLabel *message_ = nullptr;
    QPushButton *submitBtn_ = nullptr;
};
