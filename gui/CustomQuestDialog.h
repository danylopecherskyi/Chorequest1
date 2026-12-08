#pragma once

#include <QDialog>

class AppSession;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

// «➕ Create Custom Quest»: назва, опис, кімната, оцінка XP від Gemini, постійне збереження.
class CustomQuestDialog : public QDialog {
    Q_OBJECT
public:
    explicit CustomQuestDialog(AppSession *session, QWidget *parent = nullptr);

private:
    bool estimate();   // повертає true, якщо оцінка готова (Gemini або локальна)
    void submit();
    void invalidateEstimate();
    void showStatus(const QString& text, bool error);

    AppSession *session_ = nullptr;
    QLineEdit *title_ = nullptr;
    QPlainTextEdit *description_ = nullptr;
    QComboBox *room_ = nullptr;
    QLabel *status_ = nullptr;
    QPushButton *estimateBtn_ = nullptr;
    QPushButton *cancelBtn_ = nullptr;
    QPushButton *createBtn_ = nullptr;
    int estimatedXp_ = 0; // 0 — оцінки ще немає або вона застаріла
};
