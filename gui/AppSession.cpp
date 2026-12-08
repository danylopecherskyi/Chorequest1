#include "AppSession.h"
#include "Localization.h"
#include "AvatarWidget.h"
#include "FileImport.h"
#include "GeminiXpEstimator.h"
#include "Milestones.h"
#include "RoomUtils.h"
#include "XpEstimate.h"
#include "SoundManager.h"
#include "ThemeManager.h"

#include <algorithm>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaType>
#include <memory>
#include <QRegularExpression>
#include <QStandardPaths>

namespace {

// Базова тека даних + photos/ і avatars/. Безпечно викликати повторно.
void ensureDataLayout(const QString& baseDir)
{
    QDir().mkpath(baseDir);
    QDir base(baseDir);
    base.mkpath(QStringLiteral("photos"));
    base.mkpath(QStringLiteral("avatars"));
}

} // namespace

AppSession::AppSession(QObject *parent)
    : QObject(parent), save_(resolveSavePath())
{
    ensureDataLayout(QFileInfo(QString::fromStdString(save_.path())).absolutePath());
    loaded_ = save_.load(player_, quests_, streak_, stats_, economy_);
    GeminiConfig::writeTemplateIfMissing(aiConfigPath()); // щоб було що відкрити й заповнити
    refreshAiConfig();

    // Профіль — джерело правди для нікнейма.
    hasProfile_ = ProfileStore::load(profilePath(), profile_);
    if (hasProfile_)
        player_.setNickname(profile_.nickname.toStdString());
    Loc::setLanguage(Loc::fromCode(profile_.language)); // за замовчуванням — англійська

    streak_.refreshForToday();
    quests_.ensureDailyQuestsForToday(StreakTracker::toString(StreakTracker::today()));
    persist();

    // Нагороди за рівні, яких гравець уже досяг, але ще не отримав (старі збереження).
    if (!grantMilestones(player_.level()).empty())
        persist();

    qRegisterMetaType<QuestCompletion>("QuestCompletion");
    applyTheme();
}

void AppSession::persist()
{
    if (!save_.save(player_, quests_, streak_, stats_, economy_))
        qWarning("ChoreQuest: could not write save file %s", save_.path().c_str());
}

bool AppSession::refreshForNewDay()
{
    const std::string today = StreakTracker::toString(StreakTracker::today());
    if (quests_.dailyDate() == today)
        return false;
    streak_.refreshForToday();
    quests_.ensureDailyQuestsForToday(today);
    persist();
    emit changed();
    return true;
}

QString AppSession::profilePath() const
{
    const QFileInfo save(QString::fromStdString(save_.path()));
    return QDir(save.absolutePath()).filePath(QStringLiteral("profile.json"));
}

QString AppSession::suggestedNickname() const
{
    const QString nick = QString::fromStdString(player_.nickname());
    return nick == QStringLiteral("Герой") ? QString() : nick; // "Герой" — значення за замовчуванням
}

QImage AppSession::loadAvatar() const
{
    if (profile_.avatar.isEmpty())
        return {};
    if (!avatarCached_) {
        const QDir base(QFileInfo(profilePath()).absolutePath());
        avatarCache_ = QImage(base.filePath(profile_.avatar));
        avatarCached_ = true;
    }
    return avatarCache_; // null, якщо файл зник — інтерфейс покаже літеру
}

bool AppSession::saveProfile(UserProfile profile, const QImage& newAvatar, QString *error)
{
    profile.nickname = profile.nickname.trimmed();
    profile.hobbies = profile.hobbies.trimmed();
    profile.goal = profile.goal.trimmed();
    if (!profile.isValid()) {
        if (error) *error = Loc::tr("err.nickname");
        return false;
    }

    const QDir base(QFileInfo(profilePath()).absolutePath());
    if (!newAvatar.isNull()) {
        const QString relative = QStringLiteral("avatars/avatar.png");
        if (!Avatar::saveTo(newAvatar, base.filePath(relative))) {
            if (error) *error = Loc::tr("err.avatarSave");
            return false;
        }
        profile.avatar = relative;
    } else {
        profile.avatar = profile_.avatar; // аватар не змінювали
    }

    if (!ProfileStore::save(profilePath(), profile)) {
        if (error) *error = Loc::tr("err.profileWrite");
        return false;
    }

    profile_ = profile;
    hasProfile_ = true;
    avatarCached_ = false; // файл аватара міг змінитися
    player_.setNickname(profile_.nickname.toStdString());
    persist();
    emit profileChanged();
    emit changed();
    return true;
}

void AppSession::setLanguage(const QString& code)
{
    const Loc::Language language = Loc::fromCode(code);
    const QString normalized = Loc::code(language);
    if (profile_.language == normalized && Loc::language() == language)
        return;
    profile_.language = normalized;
    Loc::setLanguage(language);
    saveProfileFile(); // нічого не робить, поки профілю ще немає (екран реєстрації)
    emit languageChanged();
}

std::vector<int> AppSession::grantMilestones(int upToLevel)
{
    std::vector<int> granted;
    for (const MilestoneReward& m : Milestones::all()) {
        if (m.level <= upToLevel && economy_.claimMilestone(m.level))
            granted.push_back(m.level);
    }
    return granted;
}

AppSession::XpEstimateResult AppSession::estimateQuestXp(const QString& title,
                                                         const QString& description,
                                                         RoomKind room)
{
    XpEstimateResult result;
    QString reason;

    refreshAiConfig();
    if (aiConfig_.usable()) {
        const XpEstimate estimate = GeminiXpEstimator::estimate(
            aiConfig_, title, description, roomTitle(room), Loc::englishName(Loc::language()));
        if (estimate.ok) {
            result.xp = estimate.xp;
            result.viaGemini = true;
            result.explanation = estimate.explanation;
            return result;
        }
        reason = estimate.error;
    } else {
        reason = Loc::tr("cq.noKey");
    }

    // Запасний варіант: локальна оцінка, щоб квест можна було створити завжди.
    result.xp = localXpEstimate(title.toStdString(), description.toStdString());
    result.note = Loc::tr("cq.xpLocal").arg(reason, QString::number(result.xp));
    return result;
}

std::shared_ptr<Quest> AppSession::createCustomQuest(const QString& title, const QString& description,
                                                     RoomKind room, int xp)
{
    xp = std::max(5, xp);
    auto quest = quests_.addCustomQuest(title.trimmed().toStdString(), description.trimmed().toStdString(),
                                        xp, Quest::difficultyForXp(xp), roomKey(room).toStdString());
    persist();
    emit changed();
    return quest;
}

void AppSession::saveProfileFile()
{
    if (hasProfile_)
        ProfileStore::save(profilePath(), profile_);
}

void AppSession::applyTheme()
{
    ThemeManager& theme = ThemeManager::instance();
    theme.setDarkMode(profile_.darkMode);
    theme.setBackgroundTheme(QString::fromStdString(economy_.equipped(ItemCategory::Theme)));
    theme.apply();
    SoundManager::instance().setEnabled(profile_.soundEnabled);
}

void AppSession::setDarkMode(bool on)
{
    if (profile_.darkMode == on)
        return;
    profile_.darkMode = on;
    saveProfileFile();
    applyTheme();
    emit changed();
}

void AppSession::setSoundEnabled(bool on)
{
    if (profile_.soundEnabled == on)
        return;
    profile_.soundEnabled = on;
    saveProfileFile();
    SoundManager::instance().setEnabled(on);
}

void AppSession::setTutorialCompleted(bool done)
{
    profile_.tutorialCompleted = done;
    saveProfileFile();
}

bool AppSession::purchase(const QString& itemId, QString *error)
{
    const ShopItem *item = ShopCatalog::find(itemId.toStdString());
    if (!item) {
        if (error) *error = Loc::tr("err.unknownItem");
        return false;
    }
    if (economy_.owns(item->id)) {
        if (error) *error = Loc::tr("err.alreadyOwned");
        return false;
    }
    if (!economy_.canAfford(item->price)) {
        if (error) *error = Loc::tr("err.notEnoughCoins");
        return false;
    }
    if (!economy_.purchase(*item))
        return false;
    persist();
    emit changed();
    return true;
}

bool AppSession::equip(const QString& itemId)
{
    if (!economy_.equip(itemId.toStdString()))
        return false;
    persist();
    const ShopItem *item = ShopCatalog::find(itemId.toStdString());
    if (item && item->category == ItemCategory::Theme)
        applyTheme();
    emit cosmeticsChanged();
    emit changed();
    return true;
}

void AppSession::unequip(ItemCategory category)
{
    economy_.unequip(category);
    persist();
    if (category == ItemCategory::Theme)
        applyTheme();
    emit cosmeticsChanged();
    emit changed();
}

QString AppSession::equippedId(ItemCategory category) const
{
    return QString::fromStdString(economy_.equipped(category));
}

QString AppSession::equippedTitleText() const
{
    const ShopItem *item = ShopCatalog::find(economy_.equipped(ItemCategory::Title));
    if (!item)
        return {};
    return QString::fromStdString(item->icon) + QStringLiteral(" ") + Loc::itemName(item->id);
}

int AppSession::dailyRewardDay() const
{
    const CalendarDate today = StreakTracker::today();
    return economy_.nextDailyDay(StreakTracker::toString(today),
                                 StreakTracker::toString(StreakTracker::yesterdayOf(today)));
}

int AppSession::claimDailyReward()
{
    const CalendarDate today = StreakTracker::today();
    const int coins = economy_.claimDaily(StreakTracker::toString(today),
                                          StreakTracker::toString(StreakTracker::yesterdayOf(today)));
    if (coins > 0) {
        persist();
        emit changed();
    }
    return coins;
}

QString AppSession::aiConfigPath() const
{
    const QFileInfo save(QString::fromStdString(save_.path()));
    return QDir(save.absolutePath()).filePath(QStringLiteral("gemini_config.json"));
}

void AppSession::refreshAiConfig()
{
    aiWarning_.clear();
    aiConfig_ = GeminiConfig::load(aiConfigPath(), &aiWarning_);
    photos_.setMinConfidence(aiConfig_.minConfidence);
    if (aiConfig_.usable())
        photos_.setAnalyzer(std::make_shared<GeminiPhotoAnalyzer>(aiConfig_));
    else
        photos_.setAnalyzer(nullptr);
}

QString AppSession::aiStatusText() const
{
    if (!aiWarning_.isEmpty())
        return Loc::tr("ai.status.warning").arg(aiWarning_);
    if (!aiConfig_.enabled)
        return Loc::tr("ai.status.disabled");
    if (!aiConfig_.usable())
        return aiConfig_.requireAi
                   ? Loc::tr("ai.status.requireKey")
                   : Loc::tr("ai.status.noKey");
    return Loc::tr("ai.status.on")
        .arg(aiConfig_.model, QString::number(qRound(aiConfig_.minConfidence * 100)));
}

QString AppSession::photosDir() const
{
    const QFileInfo save(QString::fromStdString(save_.path()));
    return QDir(save.absolutePath()).filePath(QStringLiteral("photos"));
}

QString AppSession::storePhoto(const QString& source, const std::string& questId, QString& error) const
{
    if (source.isEmpty()) {
        error = Loc::tr("err.fileNotFound");
        return {};
    }

    const QString dirPath = photosDir();
    if (!QDir().mkpath(dirPath)) {
        error = Loc::tr("err.photosDir");
        return {};
    }

    QString safeId = QString::fromStdString(questId);
    safeId.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9_-]")), QStringLiteral("_"));
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));

    // source — звичайний шлях або content:// URI (Android). Читаємо через QFile, формат
    // визначаємо за вмістом, надто великі фото стискаємо. Результат — завжди локальний файл у photos/.
    return FileImport::importImage(source, dirPath, QStringLiteral("%1_%2").arg(safeId, stamp), &error);
}

QuestCompletion AppSession::completeQuest(const std::string& id, const QString& photoPath)
{
    QuestCompletion res;

    auto q = quests_.findById(id);
    if (!q) {
        res.error = Loc::tr("err.questNotFound");
        return res;
    }
    if (q->isCompletedToday()) {
        res.error = Loc::tr("err.alreadyDone");
        return res;
    }

    refreshAiConfig();
    if (aiConfig_.requireAi && !aiConfig_.usable()) {
        res.error = aiStatusText();
        return res;
    }

    const QString stored = storePhoto(photoPath, id, res.error);
    if (stored.isEmpty())
        return res;

    const VerificationResult verdict = photos_.verify(stored.toStdString(), *q);

    // Журнал перевірок у JSON — і для прийнятих, і для відхилених спроб.
    const bool usedAi = (verdict.provider != "local");
    const int percent = qRound(verdict.confidence * 100.0);
    VerificationRecord log;
    log.timestamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")).toStdString();
    log.questId = id;
    log.title = q->title();
    log.provider = verdict.provider;
    log.status = verdict.accepted() ? "accepted"
                 : (verdict.status == VerificationStatus::Error ? "error" : "rejected");
    log.confidencePercent = usedAi ? percent : 0;
    log.explanation = verdict.message;
    if (verdict.accepted()) {
        const QDir logBase(QFileInfo(QString::fromStdString(save_.path())).absolutePath());
        log.photo = logBase.relativeFilePath(stored).toStdString();
    }
    stats_.addVerification(std::move(log));

    if (!verdict.accepted()) {
        QFile::remove(stored);
        QString text = Loc::translateMessage(verdict.message);
        if (text.isEmpty())
            text = Loc::tr("err.notProven");
        if (usedAi && verdict.status == VerificationStatus::Rejected) {
            text = Loc::tr("ai.reject")
                       .arg(text, QString::number(percent),
                            QString::number(qRound(aiConfig_.minConfidence * 100)));
        } else if (usedAi) {
            text += Loc::tr("ai.noXp");
        }
        res.error = text;
        persist(); // зберігаємо журнал спроби
        return res;
    }

    if (usedAi) {
        res.aiNote = Loc::tr("ai.note")
                         .arg(QString::fromStdString(verdict.message), QString::number(percent));
    }

    // Та сама формула, що в консольному Game::completeQuest.
    const int oldLevel = player_.level();
    const double mul = bonuses_.currentXpMultiplier(oldLevel);
    res.streakBonus = streak_.recordCompletionToday();
    res.xpGained = static_cast<int>(q->xpReward() * mul) + res.streakBonus;

    q->setCompletedToday(true);
    res.title = QString::fromStdString(q->title());
    res.coinsGained = Economy::coinsForDifficulty(q->difficulty());
    economy_.addCoins(res.coinsGained);
    res.streak = streak_.currentStreak();
    player_.incrementCompletedQuests();
    const std::vector<int> levels = player_.addXp(res.xpGained);
    if (!levels.empty()) {
        res.levelsGained = static_cast<int>(levels.size());
        res.newLevel = levels.back();
        res.milestoneLevels = grantMilestones(player_.level());
    }

    CompletionRecord record;
    record.date = StreakTracker::toString(StreakTracker::today());
    record.questId = q->id();
    record.title = q->title();
    record.room = roomKey(roomFor(*q)).toStdString();
    record.xp = res.xpGained;
    const QDir base(QFileInfo(QString::fromStdString(save_.path())).absolutePath());
    record.photo = base.relativeFilePath(stored).toStdString();

    // Історія обрізається до kMaxHistory записів, а файли витіснених фото лишалися б у сховищі
    // застосунку назавжди (до 15 МБ кожен). Журнал перевірок коротший (200), тож найстаріше
    // фото вже ніде не згадується. Видаляємо лише файли всередині photos/.
    QString evictedPhoto;
    const auto& oldHistory = stats_.history();
    if (oldHistory.size() >= UserStats::kMaxHistory && !oldHistory.front().photo.empty()) {
        const QString candidate = QFileInfo(base.filePath(QString::fromStdString(oldHistory.front().photo)))
                                      .absoluteFilePath();
        if (candidate.startsWith(QDir(photosDir()).absolutePath() + QLatin1Char('/')))
            evictedPhoto = candidate;
    }
    stats_.recordCompletion(std::move(record), streak_.currentStreak());
    if (!evictedPhoto.isEmpty())
        QFile::remove(evictedPhoto);

    persist();
    res.ok = true;
    emit changed();
    emit questCompleted(res);
    return res;
}

std::string AppSession::resolveSavePath()
{
#ifdef Q_OS_ANDROID
    // Android: тека з бібліотеками (applicationDirPath) лише для читання. Усі дані живуть у
    // приватній внутрішній теці застосунку (/data/user/0/<package>/files): дозволи не потрібні,
    // файли видаляються разом із застосунком. Тут же лежать photos/, avatars/, profile.json,
    // gemini_config.json — вони будуються від теки файлу збереження.
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty())
        base = QDir::homePath();
    ensureDataLayout(base); // збереження створюється вже в конструкторі SaveManager/persist()
    return QDir(base).filePath(QStringLiteral("chorequest_save.json")).toStdString();
#else
    const QString exeDir = QCoreApplication::applicationDirPath();

    // Портативна збірка (dist\ChoreQuest): поруч з exe лежить portable.txt —
    // усі дані (збереження, профіль, фото, ключ) живуть у цій же папці.
    if (QFile::exists(QDir(exeDir).filePath(QStringLiteral("portable.txt"))))
        return QDir(exeDir).filePath(QStringLiteral("chorequest_save.json")).toStdString();

    // Режим розробки (Qt Creator): піднімаємось від папки збірки до кореня проєкту.
    QDir dir(exeDir);
    for (int i = 0; i < 6; ++i) {
        const QString here = dir.filePath(QStringLiteral("chorequest_save.json"));
        const QString legacy = dir.filePath(QStringLiteral("chorequest_save.txt"));
        if (QFile::exists(here) || QFile::exists(legacy) || QFile::exists(dir.filePath(QStringLiteral("CMakeLists.txt"))))
            return here.toStdString();
        if (!dir.cdUp())
            break;
    }
    return QDir(exeDir).filePath(QStringLiteral("chorequest_save.json")).toStdString();
#endif
}
