#pragma once

#include <QDialog>
#include <QString>
#include <string>

class AppSession;
class QLabel;
class QPushButton;

// Діалог підтвердження квесту фото: вибір файлу, прев'ю, відправка на перевірку.
// Кнопка «Підтвердити» викликає AppSession::completeQuest; при відмові причина
// показується в діалозі, і можна одразу вибрати інше фото.
class PhotoDialog : public QDialog {
    Q_OBJECT
public:
    PhotoDialog(AppSession *session, const std::string& questId, QWidget *parent = nullptr);

private:
    void choosePhoto();
    void showPreview(const QString& path);
    void submit();
    void setStatus(const QString& text, bool error);

    AppSession *session_ = nullptr;
    std::string questId_;
    QString photoPath_;
    QLabel *preview_ = nullptr;
    QLabel *status_ = nullptr;
    QPushButton *chooseBtn_ = nullptr;
    QPushButton *cancelBtn_ = nullptr;
    QPushButton *submitBtn_ = nullptr;
    int previewW_ = 320;
};
