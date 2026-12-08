#pragma once

#include "BonusSystem.h"
#include "GeminiPhotoAnalyzer.h"
#include "PhotoVerificationService.h"
#include "RoomUtils.h"
#include "ProfileStore.h"
#include "Economy.h"
#include "Player.h"
#include "QuestManager.h"
#include "SaveManager.h"
#include "StreakTracker.h"
#include "UserStats.h"

#include <QImage>
#include <QObject>
#include <QString>
#include <memory>
#include <string>
#include <vector>

// Результат спроби підтвердити квест фото.
struct QuestCompletion {
    bool ok = false;
    QString error;        // причина відмови (коли ok == false)
    int xpGained = 0;     // разом зі стріком
    int streakBonus = 0;
    int newLevel = 0;     // 0 — рівень не змінився
    int levelsGained = 0;
    QString aiNote;       // пояснення ШІ (порожньо, якщо ШІ не використовувався)
    QString title;        // назва квесту
    int coinsGained = 0;  // монети за складність
    int streak = 0;       // поточний стрік після виконання
    std::vector<int> milestoneLevels; // рівні, за які щойно видано нагороди (20, 25, ... 100)
};
Q_DECLARE_METATYPE(QuestCompletion)

// Обгортка GUI над існуючими класами. Бізнес-логіка не змінюється.
class AppSession : public QObject {
    Q_OBJECT
public:
    explicit AppSession(QObject *parent = nullptr);

    Player& player() { return player_; }
    const Player& player() const { return player_; }
    QuestManager& quests() { return quests_; }
    const QuestManager& quests() const { return quests_; }
    StreakTracker& streak() { return streak_; }
    const StreakTracker& streak() const { return streak_; }
    BonusSystem& bonuses() { return bonuses_; }
    const BonusSystem& bonuses() const { return bonuses_; }
    UserStats& stats() { return stats_; }
    const UserStats& stats() const { return stats_; }

    bool loadedExistingSave() const { return loaded_; }

    Economy& economy() { return economy_; }
    const Economy& economy() const { return economy_; }
    int coins() const { return economy_.coins(); }

    // ---- Магазин та інвентар ----
    bool purchase(const QString& itemId, QString *error = nullptr);
    bool equip(const QString& itemId);
    void unequip(ItemCategory category);
    QString equippedId(ItemCategory category) const;
    // «🏠 Chore Beginner» або порожньо, якщо титул не одягнено.
    QString equippedTitleText() const;

    // ---- Власні квести ----
    struct XpEstimateResult {
        int xp = 0;
        bool viaGemini = false;   // false — оцінено локально (немає ключа або збій)
        QString explanation;      // пояснення Gemini
        QString note;             // пояснення, чому оцінка локальна
    };
    // Оцінка XP: Gemini, а за його недоступності — локальна (за довжиною тексту).
    XpEstimateResult estimateQuestXp(const QString& title, const QString& description, RoomKind room);
    // Створює і назавжди зберігає власний квест (складність виводиться з XP).
    std::shared_ptr<Quest> createCustomQuest(const QString& title, const QString& description,
                                             RoomKind room, int xp);

    // ---- Нагороди за рівні 20..100 ----
    // Видає ще не отримані нагороди віх до рівня upToLevel; повертає рівні нових нагород.
    std::vector<int> grantMilestones(int upToLevel);

    // ---- Мова інтерфейсу (зберігається в profile.json) ----
    QString languageCode() const { return profile_.language; }
    void setLanguage(const QString& code);

    // ---- Щоденна нагорода входу ----
    int dailyRewardDay() const;   // день серії, який можна забрати сьогодні (0 — вже забрано)
    int claimDailyReward();       // нараховує монети, повертає їх кількість

    // ---- Налаштування інтерфейсу (зберігаються в profile.json) ----
    bool darkMode() const { return profile_.darkMode; }
    void setDarkMode(bool on);
    bool soundEnabled() const { return profile_.soundEnabled; }
    void setSoundEnabled(bool on);
    bool tutorialCompleted() const { return profile_.tutorialCompleted; }
    void setTutorialCompleted(bool done);
    // Застосовує тему (темний режим + одягнений фон) та звук до всієї програми.
    void applyTheme();

    // Копіює фото в папку photos/ поруч зі збереженням, перевіряє його через
    // PhotoVerificationService і лише тоді зараховує квест (XP, рівні, стрік, історія).
    QuestCompletion completeQuest(const std::string& id, const QString& photoPath);

    QString photosDir() const;
    void persist();

    // Android не завершує процес: застосунок може пережити північ у фоні. Викликати, коли
    // програма знову стає активною. Якщо настала нова доба — скидає виконані квести, стрік і
    // щоденні квести (як при запуску), зберігає й надсилає changed(). Повертає true, якщо оновило.
    bool refreshForNewDay();

    // ---- Профіль (profile.json поруч зі збереженням) ----
    bool hasProfile() const { return hasProfile_; }
    const UserProfile& profile() const { return profile_; }
    QString profilePath() const;
    // Нікнейм для підказки на екрані реєстрації (із старого збереження, якщо є).
    QString suggestedNickname() const;
    // Поточний аватар (порожнє зображення, якщо його немає або файл зник).
    QImage loadAvatar() const;
    // Зберігає profile.json. Якщо newAvatar не порожній — записує його в avatars/avatar.png.
    // Нікнейм дублюється в Player, щоб решта інтерфейсу працювала без змін.
    bool saveProfile(UserProfile profile, const QImage& newAvatar, QString *error = nullptr);

    // Перечитує gemini_config.json (можна змінити ключ без перезапуску програми).
    void refreshAiConfig();
    // Короткий опис стану ШІ-перевірки для інтерфейсу.
    QString aiStatusText() const;
    bool aiActive() const { return aiConfig_.usable(); }

signals:
    void changed();
    void profileChanged();
    // Показати користувачу підсумок (його ловить MainWindow).
    void questCompleted(const QuestCompletion& result);
    void cosmeticsChanged();
    void languageChanged();

private:
    static std::string resolveSavePath();
    QString aiConfigPath() const;
    void saveProfileFile();
    QString storePhoto(const QString& source, const std::string& questId, QString& error) const;

    Player player_;
    QuestManager quests_;
    StreakTracker streak_;
    BonusSystem bonuses_;
    UserStats stats_;
    PhotoVerificationService photos_;
    Economy economy_;
    UserProfile profile_;
    bool hasProfile_ = false;
    GeminiConfig aiConfig_;
    QString aiWarning_;
    SaveManager save_;
    bool loaded_ = false;
    // Аватар читається з диска лише раз (раніше — при кожному changed(): головна, профіль і
    // 5 прев'ю рамок у магазині). Скидається в saveProfile().
    mutable QImage avatarCache_;
    mutable bool avatarCached_ = false;
};
