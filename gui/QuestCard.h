#pragma once

#include <QFrame>
#include <string>

class AppSession;

class QuestCard : public QFrame {
    Q_OBJECT
public:
    QuestCard(AppSession *session, const std::string& questId, QWidget *parent = nullptr);
    void refresh();

private:
    static QString durationHint(int xp);
    static QString iconFor(const QString& title);

    AppSession *session_ = nullptr;
    std::string questId_;
};
