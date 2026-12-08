#include "QuestManager.h"
#include <algorithm>
#include <random>
#include <sstream>

QuestManager::QuestManager() {
    seedBuiltIn();
}

namespace {
struct Seed {
    const char* id;
    const char* title;
    const char* description;
    int xp;
    Difficulty difficulty;
    int since; // з якої версії набору квест існує
};

const Seed kSeeds[] = {
    {"q1", "Прибрати кімнату", "Застели ліжко, прибери речі з підлоги, протрі поверхні.", 40, Difficulty::Medium, 1},
    {"q2", "Помити посуд", "Раковина порожня, посуд сушиться.", 25, Difficulty::Easy, 1},
    {"q3", "Вийти на прогулянку", "Мінімум 20 хвилин на вулиці.", 35, Difficulty::Easy, 1},
    {"q4", "Зробити зарядку", "10+ хвилин розминки / тренування.", 30, Difficulty::Easy, 1},
    {"q5", "Попрати білизну", "Завантаж пралку або розвішай чисте.", 35, Difficulty::Medium, 1},
    {"q6", "Винести сміття", "Пакети винесені, нові пакети в відрі.", 15, Difficulty::Easy, 1},
    {"q7", "Приготувати їжу", "Повноцінна домашня страва, не снек.", 50, Difficulty::Medium, 1},
    {"q8", "Полити квіти", "Усі домашні рослини политі за потреби.", 15, Difficulty::Easy, 1},
    {"q9", "Протерти пил", "Полиці / техніка без видимого пилу.", 30, Difficulty::Medium, 1},
    {"q10", "Генеральне прибирання ванної", "Раковина, унітаз, підлога, дзеркало.", 70, Difficulty::Hard, 1},
    {"q11", "30 хвилин без телефону", "Таймер. Замість стрічки — реальна справа.", 40, Difficulty::Medium, 1},
    {"q12", "Розібрати завал на столі", "Робоча поверхня вільна.", 45, Difficulty::Hard, 1},
    // версія 2: вітальня, подвір'я та епічні квести
    {"q13", "Пропилососити вітальню", "Килим і підлога вітальні без видимого сміття.", 40, Difficulty::Medium, 2},
    {"q14", "Прибрати у вітальні", "Речі на місцях, диван без крихт.", 25, Difficulty::Easy, 2},
    {"q15", "Прибрати подвір'я", "Листя і сміття зібрані, доріжка чиста.", 65, Difficulty::Hard, 2},
    {"q16", "Підмести доріжку у дворі", "Доріжка біля дому чиста.", 20, Difficulty::Easy, 2},
    {"q17", "Полити город і газон", "Грядки та газон політі.", 20, Difficulty::Easy, 2},
    {"q18", "Генеральне прибирання вітальні", "Пилосос, пил, вікна, килим — вітальня сяє.", 150, Difficulty::Epic, 2},
    {"q19", "Великий день у дворі", "Газон, листя, сміття та доріжки — подвір'я бездоганне.", 160, Difficulty::Epic, 2},
    {"q20", "Генеральне прибирання кухні", "Плита, холодильник, шафи, підлога — кухня блищить.", 140, Difficulty::Epic, 2},
};
} // namespace

void QuestManager::seedBuiltIn() {
    for (const Seed& s : kSeeds)
        quests_.push_back(std::make_shared<Quest>(s.id, s.title, s.description, s.xp, s.difficulty, false, false));
    defaultsVersion_ = kDefaultsVersion;
}

void QuestManager::upgradeDefaults() {
    for (const Seed& s : kSeeds) {
        if (s.since <= defaultsVersion_ || findById(s.id))
            continue;
        quests_.push_back(std::make_shared<Quest>(s.id, s.title, s.description, s.xp, s.difficulty, false, false));
    }
    defaultsVersion_ = kDefaultsVersion;
}

void QuestManager::ensureDailyQuestsForToday(const std::string& todayIso) {
    if (dailyDate_ == todayIso) return;
    pickDaily(todayIso);
}

void QuestManager::pickDaily(const std::string& todayIso) {
    dailyDate_ = todayIso;
    for (auto& q : quests_) {
        q->setDaily(false);
        q->setCompletedToday(false);
    }

    std::vector<std::shared_ptr<Quest>> pool;
    for (auto& q : quests_) {
        if (!q->isCustom()) pool.push_back(q);
    }
    if (pool.empty()) return;

    // Детермінований RNG від дати — одні й ті самі щоденні протягом дня.
    std::seed_seq seed(todayIso.begin(), todayIso.end());
    std::mt19937 rng(seed);
    std::shuffle(pool.begin(), pool.end(), rng);

    const int n = std::min(3, static_cast<int>(pool.size()));
    for (int i = 0; i < n; ++i)
        pool[i]->setDaily(true);
}

std::shared_ptr<Quest> QuestManager::findById(const std::string& id) const {
    for (const auto& q : quests_)
        if (q->id() == id) return q;
    return nullptr;
}

std::vector<std::shared_ptr<Quest>> QuestManager::available() const {
    std::vector<std::shared_ptr<Quest>> out;
    for (const auto& q : quests_)
        if (!q->isCompletedToday()) out.push_back(q);
    return out;
}

std::shared_ptr<Quest> QuestManager::addCustomQuest(const std::string& title,
                                                    const std::string& description,
                                                    int xp,
                                                    Difficulty d,
                                                    const std::string& room) {
    std::ostringstream id;
    id << "custom_" << nextCustomId_++;
    auto quest = std::make_shared<Quest>(id.str(), title, description, std::max(5, xp), d, false, true);
    quest->setRoom(room);
    quests_.push_back(quest);
    return quest;
}

void QuestManager::replaceAll(std::vector<std::shared_ptr<Quest>> q, std::string dailyDate) {
    quests_ = std::move(q);
    dailyDate_ = std::move(dailyDate);
    nextCustomId_ = 1;
    for (const auto& item : quests_) {
        if (item->isCustom() && item->id().rfind("custom_", 0) == 0) {
            try {
                int n = std::stoi(item->id().substr(7));
                if (n >= nextCustomId_) nextCustomId_ = n + 1;
            } catch (...) {}
        }
    }
}
