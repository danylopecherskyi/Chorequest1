#include "MainWindow.h"
#include "AppSession.h"
#include "Celebration.h"
#include "HomePage.h"
#include "Localization.h"
#include "Milestones.h"
#include "PlatformUi.h"
#include "ProfilePage.h"
#include "QuestsPage.h"
#include "RoomQuestsPage.h"
#include "RewardsPage.h"
#include "ShopPage.h"

#include <QApplication>
#include <QButtonGroup>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(AppSession *session, QWidget *parent)
    : QWidget(parent), session_(session)
{
    setObjectName(QStringLiteral("appRoot"));
    setWindowTitle(QStringLiteral("ChoreQuest"));
    PlatformUi::applyFixedSize(this, 430, 860);

    rootLayout_ = new QVBoxLayout(this);
    rootLayout_->setContentsMargins(0, 0, 0, 0);
    rootLayout_->setSpacing(0);
    buildUi(PageHome);

    // Черга: підсумок з'являється після закриття діалогу з фото.
    connect(session_, &AppSession::questCompleted, this, &MainWindow::showCompletion,
            Qt::QueuedConnection);
    // Черга: список мов не знищується всередині власного обробника кліку.
    connect(session_, &AppSession::languageChanged, this, &MainWindow::rebuildForLanguage,
            Qt::QueuedConnection);

    // Android тримає процес живим днями: без цього після півночі лишалися б «виконані» квести,
    // старий стрік і не показувалась щоденна нагорода до перезапуску застосунку.
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            checkForNewDay();
    });
    dayTimer_ = new QTimer(this); // і на випадок, коли застосунок не виходив із форґраунду через північ
    dayTimer_->setInterval(60 * 1000);
    connect(dayTimer_, &QTimer::timeout, this, &MainWindow::checkForNewDay);
    dayTimer_->start();
}

void MainWindow::checkForNewDay()
{
    if (!session_->refreshForNewDay())
        return;
    // Не показуємо нагороду поверх відкритого діалогу (напр. одразу після вибирача фото на Android).
    if (!QApplication::activeModalWidget())
        QTimer::singleShot(0, this, [this] { showDailyRewardIfAvailable(); });
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Back && stack_ && stack_->currentIndex() != PageHome) {
        setPage(PageHome);
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void MainWindow::buildUi(int startPage)
{
    content_ = new QWidget();
    auto *contentLay = new QVBoxLayout(content_);
    contentLay->setContentsMargins(0, 0, 0, 0);
    contentLay->setSpacing(0);

    stack_ = new QStackedWidget();
    stack_->setObjectName(QStringLiteral("stack"));
    auto *home = new HomePage(session_);
    roomPage_ = new RoomQuestsPage(session_);
    stack_->addWidget(home);                       // PageHome
    stack_->addWidget(new QuestsPage(session_));   // PageQuests
    stack_->addWidget(new RewardsPage(session_));  // PageRewards (Achievements)
    stack_->addWidget(new ShopPage(session_));     // PageShop
    stack_->addWidget(new ProfilePage(session_));  // PageProfile
    stack_->addWidget(roomPage_);                  // PageRoom

    connect(home, &HomePage::roomRequested, this, &MainWindow::openRoom);
    connect(roomPage_, &RoomQuestsPage::backRequested, this, [this] { setPage(PageHome); });

    auto *bar = new QWidget();
    bar->setObjectName(QStringLiteral("bottomNav"));
    auto *navLay = new QHBoxLayout(bar);
    navLay->setContentsMargins(6, 8, 6, 12);
    navLay->setSpacing(2);

    nav_ = new QButtonGroup(content_);
    nav_->setExclusive(true);

    struct Item { QString text; int page; };
    const Item items[] = {
        {QStringLiteral("🏠\n") + Loc::tr("nav.rooms"), PageHome},
        {QStringLiteral("📜\n") + Loc::tr("nav.quests"), PageQuests},
        {QStringLiteral("🏆\n") + Loc::tr("nav.achievements"), PageRewards},
        {QStringLiteral("🛒\n") + Loc::tr("nav.shop"), PageShop},
        {QStringLiteral("👤\n") + Loc::tr("nav.profile"), PageProfile},
    };

    for (const auto& it : items) {
        auto *btn = new QPushButton(it.text);
        btn->setObjectName(QStringLiteral("navBtn"));
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(64);
        nav_->addButton(btn, it.page);
        navLay->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [this, page = it.page] { setPage(page); });
    }

    contentLay->addWidget(stack_, 1);
    contentLay->addWidget(bar);
    rootLayout_->addWidget(content_);

    setPage(startPage);
}

void MainWindow::rebuildForLanguage()
{
    // Лишаємося на тій самій вкладці; сторінка кімнати перебудовується на «Дім».
    int page = stack_ ? stack_->currentIndex() : static_cast<int>(PageHome);
    if (page == PageRoom)
        page = PageHome;

    rootLayout_->removeWidget(content_);
    delete content_; // усі сторінки старою мовою
    content_ = nullptr;
    buildUi(page);
}

void MainWindow::setPage(int index)
{
    stack_->setCurrentIndex(index);
    if (auto *btn = nav_->button(index))
        btn->setChecked(true);
}

void MainWindow::openRoom(RoomKind kind)
{
    roomPage_->setRoom(kind);
    stack_->setCurrentIndex(PageRoom);
    nav_->button(PageHome)->setChecked(true); // кімната — частина вкладки «Rooms»
}

void MainWindow::showCompletion(const QuestCompletion& result)
{
    // 1) ✅ QUEST COMPLETED: XP з анімацією, монети, стрік, конфеті, звук.
    CelebrationSpec quest;
    quest.headline = Loc::tr("celeb.quest");
    quest.icon = QStringLiteral("✅");
    quest.subtitle = result.title;
    quest.xp = result.xpGained;
    quest.coins = result.coinsGained;
    quest.streak = result.streak;
    quest.flameSkin = session_->equippedId(ItemCategory::Flame);
    if (result.streakBonus > 0)
        quest.lines << Loc::tr("celeb.streakBonus").arg(result.streakBonus);
    if (!result.aiNote.isEmpty())
        quest.lines << result.aiNote; // пояснення Gemini
    quest.confetti = 1;
    quest.sound = QStringLiteral("quest");
    CelebrationDialog(quest, this).exec();

    // 2) ⭐ LEVEL UP: сильніше святкування (більше конфеті, інший звук).
    if (result.newLevel > 0) {
        CelebrationSpec level;
        level.headline = Loc::tr("celeb.levelup");
        level.icon = QStringLiteral("⭐");
        level.subtitle = Loc::tr("celeb.reached").arg(result.newLevel);
        for (int lv = result.newLevel - result.levelsGained + 1; lv <= result.newLevel; ++lv) {
            const Bonus b = session_->bonuses().bonusForLevel(lv);
            if (!b.title.empty())
                level.lines << Loc::tr("celeb.unlocked")
                                   .arg(Loc::bonusTitle(lv, b.title), Loc::bonusDescription(lv, b.description));
        }
        // Нагороди-віхи (рівні 20…100): монети, титули, рамки, теми, ефекти.
        for (int lv : result.milestoneLevels) {
            if (const MilestoneReward *reward = Milestones::forLevel(lv))
                level.lines << Loc::tr("celeb.milestone").arg(QString::number(lv), Loc::milestoneSummary(*reward));
        }
        level.confetti = 2;
        level.sound = QStringLiteral("levelup");
        level.buttonText = Loc::tr("celeb.letsgo");
        CelebrationDialog(level, this).exec();
    }
}

void MainWindow::showDailyRewardIfAvailable()
{
    const int day = session_->dailyRewardDay();
    if (day == 0)
        return; // уже забрано сьогодні

    const int coins = session_->claimDailyReward();
    if (coins <= 0)
        return;

    CelebrationSpec spec;
    spec.headline = Loc::tr("celeb.daily");
    spec.icon = QStringLiteral("🎁");
    spec.subtitle = Loc::tr("celeb.dayOf").arg(day);
    spec.coins = coins;
    const int nextDay = (day >= 7) ? 1 : day + 1;
    spec.lines << Loc::tr("celeb.comeBack").arg(Economy::dailyRewardForDay(nextDay)).arg(nextDay);
    spec.confetti = (day == 7) ? 2 : 1; // сьомий день — особливий
    spec.sound = QStringLiteral("daily");
    spec.buttonText = Loc::tr("celeb.claim");
    CelebrationDialog(spec, this).exec();
}
