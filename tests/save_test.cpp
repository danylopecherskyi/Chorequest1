#include "Economy.h"
#include "Player.h"
#include "QuestManager.h"
#include "SaveManager.h"
#include "StreakTracker.h"
#include "UserStats.h"
#include <cstdio>
#include <filesystem>
#include <chrono>
#include <fstream>
#include <sstream>

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { ++failures; std::printf("FAIL: %s\n", msg); } } while (0)
namespace fs = std::filesystem;

static void writeFile(const fs::path& p, const std::string& s) { std::ofstream(p, std::ios::binary) << s; }
static std::string readFile(const fs::path& p) { std::ifstream f(p, std::ios::binary); std::stringstream ss; ss << f.rdbuf(); return ss.str(); }

struct World {
    Player player; QuestManager quests; StreakTracker streak; UserStats stats; Economy economy;
};

int main() {
    const fs::path dir = fs::temp_directory_path() / "cq_save_test";
    fs::remove_all(dir); fs::create_directories(dir);
    const fs::path file = dir / "chorequest_save.json";
    SaveManager sm(file.string());

    // ---------- round trip ----------
    World a;
    a.player.loadState("Лук'ян \"Тест\" 🏠\n\\", 7, 33, 41);
    a.quests.ensureDailyQuestsForToday("2026-11-27");
    a.quests.findById("q2")->setCompletedToday(true);
    auto c1 = a.quests.addCustomQuest("Свій квест 1", "опис з \"лапками\" і\nпереносом", 77, Quest::difficultyForXp(77), "yard");
    auto c2 = a.quests.addCustomQuest("Quest 2", "", 12, Difficulty::Easy, "kitchen");
    a.streak.load(5, "2026-11-27", true);
    CompletionRecord r; r.date="2026-11-27"; r.questId="q2"; r.title="Помити посуд"; r.room="kitchen"; r.xp=42; r.photo="photos/q2_20261127_101010.jpg";
    a.stats.recordCompletion(r, 5);
    VerificationRecord v; v.timestamp="2026-11-27 10:10:10"; v.questId="q2"; v.title="Помити посуд"; v.provider="gemini:x"; v.status="accepted"; v.confidencePercent=91; v.explanation="ok \"так\""; v.photo=r.photo;
    a.stats.addVerification(v);
    a.economy.addCoins(1234);
    a.economy.purchase(*ShopCatalog::find("frame_orange"));
    a.economy.equip("frame_orange");
    a.economy.claimMilestone(20);
    a.economy.claimDaily("2026-11-27", "2026-11-26");

    CHECK(sm.save(a.player, a.quests, a.streak, a.stats, a.economy), "save failed");
    CHECK(!fs::exists(file.string() + ".tmp"), "temp file left behind");

    World b;
    CHECK(sm.load(b.player, b.quests, b.streak, b.stats, b.economy), "load failed");
    CHECK(b.player.nickname() == a.player.nickname(), "nickname (unicode/escapes) mismatch");
    CHECK(b.player.level()==7 && b.player.xp()==33 && b.player.completedQuests()==41, "player state mismatch");
    CHECK(b.quests.dailyDate()=="2026-11-27", "daily date lost");
    CHECK(b.quests.findById("q2") && b.quests.findById("q2")->isCompletedToday(), "completed flag lost");
    auto lc1 = b.quests.findById(c1->id());
    CHECK(lc1 && lc1->title()==c1->title() && lc1->description()==c1->description() && lc1->xpReward()==77 && lc1->room()=="yard" && lc1->isCustom(), "custom quest mismatch");
    CHECK(b.quests.findById(c2->id()) && b.quests.findById(c2->id())->room()=="kitchen", "custom quest 2 mismatch");
    auto c3 = b.quests.addCustomQuest("after reload", "", 20, Difficulty::Easy);
    CHECK(c3->id() != c1->id() && c3->id() != c2->id(), "custom quest id collision after reload");
    CHECK(b.streak.currentStreak()==5 && b.streak.hasLastDate(), "streak mismatch");
    CHECK(b.stats.history().size()==1 && b.stats.history()[0].photo==r.photo && b.stats.history()[0].xp==42, "history mismatch");
    CHECK(b.stats.verifications().size()==1 && b.stats.verifications()[0].explanation==v.explanation, "verification mismatch");
    CHECK(b.stats.bestStreak()==5 && b.stats.roomCounts().at("kitchen")==1, "stats counters mismatch");
    CHECK(b.economy.coins()==a.economy.coins(), "coins mismatch");
    CHECK(b.economy.owns("frame_orange") && b.economy.equipped(ItemCategory::Frame)=="frame_orange", "inventory mismatch");
    CHECK(b.economy.milestoneClaimed(20) && b.economy.owns("title_rising"), "milestone state mismatch");
    CHECK(b.economy.daily().lastClaimDate=="2026-11-27" && b.economy.daily().day==1, "daily reward state mismatch");
    CHECK(b.economy.nextDailyDay("2026-11-27","2026-11-26")==0, "daily reward claimable twice after reload");

    // ---------- damaged files must never crash, and must not lose the original silently ----------
    const std::string good = readFile(file);
    struct Case { const char* name; std::string content; };
    std::vector<Case> cases = {
        {"empty file", ""},
        {"truncated in the middle", good.substr(0, good.size()/2)},
        {"truncated one byte before end", good.substr(0, good.size()-2)},
        {"garbage", "\x01\x02\xff\xfe not json at all"},
        {"only whitespace", "   \n\t "},
        {"wrong top-level type", "[1,2,3]"},
        {"empty object", "{}"},
        {"nulls everywhere", "{\"player\":null,\"quests\":null,\"streak\":null,\"stats\":null,\"economy\":null}"},
        {"huge numbers", "{\"player\":{\"level\":999999999999999999999,\"xp\":-5,\"completed\":-1}}"},
        {"UTF-8 BOM + valid", std::string("\xEF\xBB\xBF") + good},
        {"absurd level INT_MAX", "{\"player\":{\"level\":2147483647,\"xp\":0,\"completed\":0}}"},
    };
    for (const auto& c : cases) {
        fs::remove_all(dir); fs::create_directories(dir);
        writeFile(file, c.content);
        World w;
        bool ok = false;
        try { ok = sm.load(w.player, w.quests, w.streak, w.stats, w.economy); }
        catch (const std::exception& e) { std::printf("FAIL: '%s' threw %s\n", c.name, e.what()); ++failures; continue; }
        catch (...) { std::printf("FAIL: '%s' threw\n", c.name); ++failures; continue; }
        // invariants after ANY load outcome: sane state
        CHECK(w.player.xp() < w.player.xpToNextLevel(), "xp must stay below the current level's requirement");
        CHECK(w.player.level() >= 1 && w.player.xp() >= 0 && w.player.completedQuests() >= 0, "insane player state after damaged load");
        CHECK(w.economy.coins() >= 0, "negative coins after damaged load");
        CHECK(!w.quests.all().empty(), "built-in quests missing after damaged load");
        if (std::string(c.name) == "UTF-8 BOM + valid") CHECK(ok && w.player.level()==7, "BOM file should load");
        if (std::string(c.name) == "huge numbers") {
            // same result on x86 and ARM: saturate, then clamp to the level ceiling
            CHECK(w.player.level() == 10000, "out-of-range level must saturate+clamp to the level ceiling (used to wrap modulo 2^32 into an arbitrary value)");
        }
        // every page reads totalXp(); it must stay instant whatever the file contained
        const auto t0 = std::chrono::steady_clock::now();
        volatile int total = w.player.totalXp(); (void)total;
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        CHECK(ms < 50.0, "Player::totalXp() too slow after loading this file (UI would freeze)");
        std::printf("  %-34s -> load()=%s  totalXp() %.1f ms\n", c.name, ok ? "true " : "false", ms);
    }

    // ---------- a failed load followed by save must not corrupt: save again, load again ----------
    fs::remove_all(dir); fs::create_directories(dir);
    writeFile(file, good.substr(0, good.size()/2));
    World w;
    sm.load(w.player, w.quests, w.streak, w.stats, w.economy);
    CHECK(sm.save(w.player, w.quests, w.streak, w.stats, w.economy), "save after failed load");
    World w2;
    CHECK(sm.load(w2.player, w2.quests, w2.streak, w2.stats, w2.economy), "load after re-save");
    bool backup = false; for (auto& e : fs::directory_iterator(dir)) if (e.path().filename().string().find("corrupt") != std::string::npos || e.path().extension()==".bak") backup = true;
    std::printf("  corrupted original preserved as backup: %s\n", backup ? "yes" : "no");

    fs::remove_all(dir);
    std::printf(failures ? "RESULT: %d FAILURE(S)\n" : "RESULT: all persistence checks passed\n", failures);
    return failures ? 1 : 0;
}
