#pragma once

#include "RoomUtils.h"

#include <QWidget>

class AppSession;
class QButtonGroup;
class QKeyEvent;
class QStackedWidget;
class QTimer;
class QVBoxLayout;
struct QuestCompletion;
class RoomQuestsPage;

class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(AppSession *session, QWidget *parent = nullptr);

    // Показує «DAILY REWARD», якщо нагороду за сьогодні ще не забрано.
    void showDailyRewardIfAvailable();

protected:
    // Android: системна кнопка «Назад» повертає на головну вкладку, а не закриває застосунок.
    void keyPressEvent(QKeyEvent *event) override;

private:
    // Індекси сторінок у stack_. Сторінка кімнати не має кнопки в нижній панелі.
    enum Page { PageHome = 0, PageQuests, PageRewards, PageShop, PageProfile, PageRoom };

    // Будує всі сторінки й нижню панель. Викликається повторно при зміні мови,
    // щоб увесь інтерфейс одразу перейшов на нову мову.
    void buildUi(int startPage);
    void rebuildForLanguage();

    void setPage(int index);
    void openRoom(RoomKind kind);
    void showCompletion(const QuestCompletion& result);
    void checkForNewDay();

    AppSession *session_ = nullptr;
    QVBoxLayout *rootLayout_ = nullptr;
    QWidget *content_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    RoomQuestsPage *roomPage_ = nullptr;
    QButtonGroup *nav_ = nullptr;
    QTimer *dayTimer_ = nullptr;
};
