#include "SaveManager.h"
#include <cstdint>
#include <filesystem>
#include <limits>
#include <fstream>
#include <iterator>
#include <memory>
#include <set>
#include <sstream>

namespace {

// long long -> int з насиченням. Проста static_cast<int> «загортає» значення за модулем 2^32, тож
// велике число зі зламаного файлу перетворювалося б на довільне (навіть від'ємне) значення.
int toIntSaturated(long long value) {
    if (value >= std::numeric_limits<int>::max()) return std::numeric_limits<int>::max();
    if (value <= std::numeric_limits<int>::min()) return std::numeric_limits<int>::min();
    return static_cast<int>(value);
}

// ---------------------------------------------------------------------------
// Мінімальний JSON (без залежностей, щоб збиралось і в консольній версії).
// Числа — лише цілі: інших ми не пишемо.
// ---------------------------------------------------------------------------
struct Json {
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool boolean = false;
    long long number = 0;
    std::string string;
    std::vector<std::string> keys; // лише для Object
    std::vector<Json> items;       // елементи Array / значення Object

    static Json makeObject() { Json j; j.type = Type::Object; return j; }
    static Json makeArray() { Json j; j.type = Type::Array; return j; }
    static Json makeString(std::string s) { Json j; j.type = Type::String; j.string = std::move(s); return j; }
    static Json makeNumber(long long n) { Json j; j.type = Type::Number; j.number = n; return j; }
    static Json makeBool(bool b) { Json j; j.type = Type::Bool; j.boolean = b; return j; }

    Json& set(const std::string& key, Json value) {
        keys.push_back(key);
        items.push_back(std::move(value));
        return *this;
    }
    Json& push(Json value) {
        items.push_back(std::move(value));
        return *this;
    }

    const Json* find(const std::string& key) const {
        if (type != Type::Object) return nullptr;
        for (std::size_t i = 0; i < keys.size(); ++i)
            if (keys[i] == key) return &items[i];
        return nullptr;
    }

    std::string str(const std::string& key, const std::string& def = {}) const {
        const Json* v = find(key);
        return (v && v->type == Type::String) ? v->string : def;
    }
    int num(const std::string& key, int def = 0) const {
        const Json* v = find(key);
        return (v && v->type == Type::Number) ? toIntSaturated(v->number) : def;
    }
    bool boolean_(const std::string& key, bool def = false) const {
        const Json* v = find(key);
        return (v && v->type == Type::Bool) ? v->boolean : def;
    }
    const Json* child(const std::string& key, Type t) const {
        const Json* v = find(key);
        return (v && v->type == t) ? v : nullptr;
    }
};

void writeString(std::string& out, const std::string& s) {
    static const char* hex = "0123456789abcdef";
    out += '"';
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                out += "\\u00";
                out += hex[c >> 4];
                out += hex[c & 0xF];
            } else {
                out += static_cast<char>(c); // UTF-8 лишаємо як є
            }
        }
    }
    out += '"';
}

void dump(const Json& v, std::string& out, int depth) {
    const std::string pad(static_cast<std::size_t>(depth) * 2, ' ');
    const std::string padIn(static_cast<std::size_t>(depth + 1) * 2, ' ');
    switch (v.type) {
    case Json::Type::Null:   out += "null"; break;
    case Json::Type::Bool:   out += v.boolean ? "true" : "false"; break;
    case Json::Type::Number: out += std::to_string(v.number); break;
    case Json::Type::String: writeString(out, v.string); break;
    case Json::Type::Array:
        if (v.items.empty()) { out += "[]"; break; }
        out += "[\n";
        for (std::size_t i = 0; i < v.items.size(); ++i) {
            out += padIn;
            dump(v.items[i], out, depth + 1);
            out += (i + 1 < v.items.size()) ? ",\n" : "\n";
        }
        out += pad + "]";
        break;
    case Json::Type::Object:
        if (v.items.empty()) { out += "{}"; break; }
        out += "{\n";
        for (std::size_t i = 0; i < v.items.size(); ++i) {
            out += padIn;
            writeString(out, v.keys[i]);
            out += ": ";
            dump(v.items[i], out, depth + 1);
            out += (i + 1 < v.items.size()) ? ",\n" : "\n";
        }
        out += pad + "}";
        break;
    }
}

class JsonParser {
public:
    explicit JsonParser(const std::string& text) : s_(text) {}

    bool parse(Json& out) {
        if (s_.compare(0, 3, "\xEF\xBB\xBF") == 0) pos_ = 3; // BOM
        skipWs();
        if (!value(out, 0)) return false;
        skipWs();
        return pos_ == s_.size();
    }

private:
    static constexpr int kMaxDepth = 64;

    void skipWs() {
        while (pos_ < s_.size() &&
               (s_[pos_] == ' ' || s_[pos_] == '\n' || s_[pos_] == '\r' || s_[pos_] == '\t'))
            ++pos_;
    }

    bool literal(const char* word) {
        const std::string w(word);
        if (s_.compare(pos_, w.size(), w) != 0) return false;
        pos_ += w.size();
        return true;
    }

    bool value(Json& out, int depth) {
        if (depth > kMaxDepth || pos_ >= s_.size()) return false;
        const char c = s_[pos_];
        if (c == '{') return object(out, depth);
        if (c == '[') return array(out, depth);
        if (c == '"') {
            std::string str;
            if (!string(str)) return false;
            out = Json::makeString(std::move(str));
            return true;
        }
        if (c == 't') { if (!literal("true")) return false; out = Json::makeBool(true); return true; }
        if (c == 'f') { if (!literal("false")) return false; out = Json::makeBool(false); return true; }
        if (c == 'n') { if (!literal("null")) return false; out = Json{}; return true; }
        return number(out);
    }

    bool number(Json& out) {
        const std::size_t start = pos_;
        bool neg = false;
        if (pos_ < s_.size() && s_[pos_] == '-') { neg = true; ++pos_; }
        const std::size_t digits = pos_;
        long long n = 0;
        while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') {
            if (n < 100000000000LL) n = n * 10 + (s_[pos_] - '0');
            ++pos_;
        }
        if (pos_ == digits) { pos_ = start; return false; }
        // дробову частину й експоненту пропускаємо (ми їх не пишемо)
        if (pos_ < s_.size() && s_[pos_] == '.') {
            ++pos_;
            while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') ++pos_;
        }
        if (pos_ < s_.size() && (s_[pos_] == 'e' || s_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < s_.size() && (s_[pos_] == '+' || s_[pos_] == '-')) ++pos_;
            while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') ++pos_;
        }
        out = Json::makeNumber(neg ? -n : n);
        return true;
    }

    static void appendUtf8(std::string& out, std::uint32_t cp) {
        if (cp < 0x80) {
            out += static_cast<char>(cp);
        } else if (cp < 0x800) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }

    bool hex4(std::uint32_t& cp) {
        if (pos_ + 4 > s_.size()) return false;
        cp = 0;
        for (int i = 0; i < 4; ++i) {
            const char h = s_[pos_++];
            cp <<= 4;
            if (h >= '0' && h <= '9') cp |= static_cast<std::uint32_t>(h - '0');
            else if (h >= 'a' && h <= 'f') cp |= static_cast<std::uint32_t>(h - 'a' + 10);
            else if (h >= 'A' && h <= 'F') cp |= static_cast<std::uint32_t>(h - 'A' + 10);
            else return false;
        }
        return true;
    }

    bool string(std::string& out) {
        ++pos_; // відкриваюча лапка
        while (pos_ < s_.size()) {
            const char c = s_[pos_++];
            if (c == '"') return true;
            if (c != '\\') { out += c; continue; }
            if (pos_ >= s_.size()) return false;
            const char e = s_[pos_++];
            switch (e) {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u': {
                std::uint32_t cp = 0;
                if (!hex4(cp)) return false;
                if (cp >= 0xD800 && cp <= 0xDBFF) { // сурогатна пара
                    std::uint32_t lo = 0;
                    if (pos_ + 1 < s_.size() && s_[pos_] == '\\' && s_[pos_ + 1] == 'u') {
                        pos_ += 2;
                        if (!hex4(lo) || lo < 0xDC00 || lo > 0xDFFF) return false;
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    } else {
                        return false;
                    }
                }
                appendUtf8(out, cp);
                break;
            }
            default: return false;
            }
        }
        return false; // рядок не закрито
    }

    bool array(Json& out, int depth) {
        ++pos_; // [
        out = Json::makeArray();
        skipWs();
        if (pos_ < s_.size() && s_[pos_] == ']') { ++pos_; return true; }
        while (true) {
            skipWs();
            Json item;
            if (!value(item, depth + 1)) return false;
            out.push(std::move(item));
            skipWs();
            if (pos_ >= s_.size()) return false;
            if (s_[pos_] == ',') { ++pos_; continue; }
            if (s_[pos_] == ']') { ++pos_; return true; }
            return false;
        }
    }

    bool object(Json& out, int depth) {
        ++pos_; // {
        out = Json::makeObject();
        skipWs();
        if (pos_ < s_.size() && s_[pos_] == '}') { ++pos_; return true; }
        while (true) {
            skipWs();
            if (pos_ >= s_.size() || s_[pos_] != '"') return false;
            std::string key;
            if (!string(key)) return false;
            skipWs();
            if (pos_ >= s_.size() || s_[pos_] != ':') return false;
            ++pos_;
            skipWs();
            Json item;
            if (!value(item, depth + 1)) return false;
            out.set(key, std::move(item));
            skipWs();
            if (pos_ >= s_.size()) return false;
            if (s_[pos_] == ',') { ++pos_; continue; }
            if (s_[pos_] == '}') { ++pos_; return true; }
            return false;
        }
    }

    const std::string& s_;
    std::size_t pos_ = 0;
};

// ---------------------------------------------------------------------------
// Перетворення гра <-> JSON
// ---------------------------------------------------------------------------
const char* difficultyKey(Difficulty d) {
    switch (d) {
    case Difficulty::Easy:   return "easy";
    case Difficulty::Medium: return "medium";
    case Difficulty::Hard:   return "hard";
    case Difficulty::Epic:   return "epic";
    }
    return "easy";
}

std::string toJsonText(const Player& player,
                       const QuestManager& quests,
                       const StreakTracker& streak,
                       const UserStats& stats,
                       const Economy& economy) {
    Json root = Json::makeObject();
    root.set("format", Json::makeString("chorequest"));
    root.set("version", Json::makeNumber(2));

    Json p = Json::makeObject();
    p.set("nickname", Json::makeString(player.nickname()));
    p.set("level", Json::makeNumber(player.level()));
    p.set("xp", Json::makeNumber(player.xp()));
    p.set("completedQuests", Json::makeNumber(player.completedQuests()));
    root.set("player", std::move(p));

    Json st = Json::makeObject();
    st.set("current", Json::makeNumber(streak.currentStreak()));
    st.set("hasLastDate", Json::makeBool(streak.hasLastDate()));
    st.set("lastDate", Json::makeString(StreakTracker::toString(streak.lastCompletion())));
    root.set("streak", std::move(st));

    root.set("dailyDate", Json::makeString(quests.dailyDate()));
    root.set("defaultsVersion", Json::makeNumber(quests.defaultsVersion()));

    Json qs = Json::makeArray();
    for (const auto& q : quests.all()) {
        Json o = Json::makeObject();
        o.set("id", Json::makeString(q->id()));
        o.set("title", Json::makeString(q->title()));
        o.set("description", Json::makeString(q->description()));
        o.set("xp", Json::makeNumber(q->xpReward()));
        o.set("difficulty", Json::makeString(difficultyKey(q->difficulty())));
        o.set("daily", Json::makeBool(q->isDaily()));
        o.set("custom", Json::makeBool(q->isCustom()));
        o.set("completedToday", Json::makeBool(q->isCompletedToday()));
        if (!q->room().empty())
            o.set("room", Json::makeString(q->room()));
        qs.push(std::move(o));
    }
    root.set("quests", std::move(qs));

    Json stj = Json::makeObject();
    stj.set("bestStreak", Json::makeNumber(stats.bestStreak()));
    Json rooms = Json::makeObject();
    for (const auto& [room, count] : stats.roomCounts())
        rooms.set(room, Json::makeNumber(count));
    stj.set("roomCounts", std::move(rooms));
    Json hist = Json::makeArray();
    for (const auto& r : stats.history()) {
        Json o = Json::makeObject();
        o.set("date", Json::makeString(r.date));
        o.set("questId", Json::makeString(r.questId));
        o.set("title", Json::makeString(r.title));
        o.set("room", Json::makeString(r.room));
        o.set("xp", Json::makeNumber(r.xp));
        o.set("photo", Json::makeString(r.photo));
        hist.push(std::move(o));
    }
    stj.set("history", std::move(hist));
    Json vers = Json::makeArray();
    for (const auto& v : stats.verifications()) {
        Json o = Json::makeObject();
        o.set("timestamp", Json::makeString(v.timestamp));
        o.set("questId", Json::makeString(v.questId));
        o.set("title", Json::makeString(v.title));
        o.set("provider", Json::makeString(v.provider));
        o.set("status", Json::makeString(v.status));
        o.set("confidencePercent", Json::makeNumber(v.confidencePercent));
        o.set("explanation", Json::makeString(v.explanation));
        o.set("photo", Json::makeString(v.photo));
        vers.push(std::move(o));
    }
    stj.set("verifications", std::move(vers));
    root.set("stats", std::move(stj));

    Json eco = Json::makeObject();
    eco.set("coins", Json::makeNumber(economy.coins()));
    Json owned = Json::makeArray();
    for (const auto& id : economy.owned())
        owned.push(Json::makeString(id));
    eco.set("owned", std::move(owned));
    Json equipped = Json::makeObject();
    for (const auto& [category, id] : economy.equippedMap())
        equipped.set(category, Json::makeString(id));
    eco.set("equipped", std::move(equipped));
    Json daily = Json::makeObject();
    daily.set("lastClaimDate", Json::makeString(economy.daily().lastClaimDate));
    daily.set("day", Json::makeNumber(economy.daily().day));
    eco.set("daily", std::move(daily));
    Json milestones = Json::makeArray();
    for (int level : economy.claimedMilestones())
        milestones.push(Json::makeNumber(level));
    eco.set("milestonesClaimed", std::move(milestones));
    root.set("economy", std::move(eco));

    std::string out;
    dump(root, out, 0);
    out += '\n';
    return out;
}

bool fromJson(const Json& root,
              Player& player,
              QuestManager& quests,
              StreakTracker& streak,
              UserStats& stats,
              Economy& economy) {
    if (root.type != Json::Type::Object) return false;

    std::string nick = "Герой";
    int level = 1, xp = 0, completed = 0;
    if (const Json* p = root.child("player", Json::Type::Object)) {
        nick = p->str("nickname", nick);
        level = p->num("level", 1);
        xp = p->num("xp", 0);
        completed = p->num("completedQuests", 0);
    }

    int currentStreak = 0;
    bool hasLast = false;
    std::string lastDate;
    if (const Json* s = root.child("streak", Json::Type::Object)) {
        currentStreak = s->num("current", 0);
        hasLast = s->boolean_("hasLastDate", false);
        lastDate = s->str("lastDate");
    }

    std::vector<std::shared_ptr<Quest>> loaded;
    if (const Json* arr = root.child("quests", Json::Type::Array)) {
        for (const Json& o : arr->items) {
            if (o.type != Json::Type::Object) continue;
            const std::string id = o.str("id");
            if (id.empty()) continue;
            auto q = std::make_shared<Quest>(
                id, o.str("title"), o.str("description"),
                o.num("xp", 10),
                Quest::difficultyFromString(o.str("difficulty")),
                o.boolean_("daily"), o.boolean_("custom"));
            q->setCompletedToday(o.boolean_("completedToday"));
            q->setRoom(o.str("room"));
            loaded.push_back(std::move(q));
        }
    }

    int bestStreak = 0;
    std::map<std::string, int> roomCounts;
    std::vector<CompletionRecord> history;
    std::vector<VerificationRecord> verifications;
    if (const Json* sj = root.child("stats", Json::Type::Object)) {
        bestStreak = sj->num("bestStreak", 0);
        if (const Json* rooms = sj->child("roomCounts", Json::Type::Object)) {
            for (std::size_t i = 0; i < rooms->items.size(); ++i)
                if (rooms->items[i].type == Json::Type::Number)
                    roomCounts[rooms->keys[i]] = toIntSaturated(rooms->items[i].number);
        }
        if (const Json* hist = sj->child("history", Json::Type::Array)) {
            for (const Json& o : hist->items) {
                if (o.type != Json::Type::Object) continue;
                CompletionRecord r;
                r.date = o.str("date");
                r.questId = o.str("questId");
                r.title = o.str("title");
                r.room = o.str("room");
                r.xp = o.num("xp", 0);
                r.photo = o.str("photo");
                history.push_back(std::move(r));
            }
        }
        if (const Json* vers = sj->child("verifications", Json::Type::Array)) {
            for (const Json& o : vers->items) {
                if (o.type != Json::Type::Object) continue;
                VerificationRecord v;
                v.timestamp = o.str("timestamp");
                v.questId = o.str("questId");
                v.title = o.str("title");
                v.provider = o.str("provider");
                v.status = o.str("status");
                v.confidencePercent = o.num("confidencePercent", 0);
                v.explanation = o.str("explanation");
                v.photo = o.str("photo");
                verifications.push_back(std::move(v));
            }
        }
    }

    player.loadState(nick, level, xp, completed);
    streak.load(currentStreak, lastDate, hasLast);
    const std::string dailyDate = root.str("dailyDate");
    if (!loaded.empty()) {
        quests.replaceAll(std::move(loaded), dailyDate);
        quests.setDefaultsVersion(root.num("defaultsVersion", 1));
        quests.upgradeDefaults(); // дописуємо нові вбудовані квести, існуючі не чіпаємо
    } else {
        quests.setDailyDate(dailyDate);
    }
    stats.load(bestStreak, std::move(roomCounts), std::move(history), std::move(verifications));
    stats.noteStreak(currentStreak);

    if (const Json* eco = root.child("economy", Json::Type::Object)) {
        std::set<std::string> owned;
        if (const Json* arr = eco->child("owned", Json::Type::Array))
            for (const Json& v : arr->items)
                if (v.type == Json::Type::String) owned.insert(v.string);
        std::map<std::string, std::string> equipped;
        if (const Json* eq = eco->child("equipped", Json::Type::Object))
            for (std::size_t i = 0; i < eq->items.size(); ++i)
                if (eq->items[i].type == Json::Type::String) equipped[eq->keys[i]] = eq->items[i].string;
        Economy::DailyState daily;
        if (const Json* d = eco->child("daily", Json::Type::Object)) {
            daily.lastClaimDate = d->str("lastClaimDate");
            daily.day = d->num("day", 0);
        }
        std::set<int> claimed;
        if (const Json* arr = eco->child("milestonesClaimed", Json::Type::Array))
            for (const Json& v : arr->items)
                if (v.type == Json::Type::Number) claimed.insert(toIntSaturated(v.number));
        economy.load(eco->num("coins", 0), std::move(owned), equipped, std::move(daily), std::move(claimed));
    } else {
        // Збереження без економіки: стартовий баланс = те, що раніше показувалось у
        // профілі (20 монет за виконаний квест), щоб нічого не «зникло».
        economy.load(completed * 20, {}, {}, {});
    }
    return true;
}

// ---------------------------------------------------------------------------
// Старий текстовий формат (chorequest_save.txt) — лише для одноразової міграції.
// ---------------------------------------------------------------------------
std::string legacyUnescape(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[++i];
            if (n == 'n') o += '\n';
            else o += n;
        } else o += s[i];
    }
    return o;
}

bool loadLegacyText(std::istream& in,
                    Player& player,
                    QuestManager& quests,
                    StreakTracker& streak,
                    UserStats& stats,
                    Economy& economy) {
    std::string line;
    auto chomp = [](std::string& s) { while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back(); };

    if (!std::getline(in, line) || line.find("CHOREQUEST") == std::string::npos)
        return false;

    std::string nick = "Герой";
    int level = 1, xp = 0, completed = 0, st = 0, hasLast = 0;
    std::string lastDate, dailyDate;
    std::vector<std::shared_ptr<Quest>> loaded;

    auto afterEq = [](const std::string& s) {
        auto p = s.find('=');
        return p == std::string::npos ? std::string{} : s.substr(p + 1);
    };

    try {
        while (std::getline(in, line)) {
            chomp(line);
            if (line.rfind("nickname=", 0) == 0) nick = legacyUnescape(afterEq(line));
            else if (line.rfind("level=", 0) == 0) level = std::stoi(afterEq(line));
            else if (line.rfind("xp=", 0) == 0) xp = std::stoi(afterEq(line));
            else if (line.rfind("completed=", 0) == 0) completed = std::stoi(afterEq(line));
            else if (line.rfind("streak=", 0) == 0) st = std::stoi(afterEq(line));
            else if (line.rfind("hasLast=", 0) == 0) hasLast = std::stoi(afterEq(line));
            else if (line.rfind("lastDate=", 0) == 0) lastDate = afterEq(line);
            else if (line.rfind("dailyDate=", 0) == 0) dailyDate = afterEq(line);
            else if (line.rfind("Q|", 0) == 0) {
                std::vector<std::string> parts;
                std::string cur;
                for (size_t i = 2; i < line.size(); ++i) {
                    if (line[i] == '\\' && i + 1 < line.size()) {
                        cur += line[i];
                        cur += line[++i];
                    } else if (line[i] == '|') {
                        parts.push_back(legacyUnescape(cur));
                        cur.clear();
                    } else cur += line[i];
                }
                parts.push_back(legacyUnescape(cur));
                if (parts.size() < 8) continue;
                auto q = std::make_shared<Quest>(
                    parts[0], parts[1], parts[2],
                    std::stoi(parts[3]),
                    Quest::difficultyFromString(parts[4]),
                    parts[5] == "1",
                    parts[6] == "1");
                q->setCompletedToday(parts[7] == "1");
                loaded.push_back(q);
            }
        }
    } catch (...) {
        return false;
    }

    player.loadState(nick, level, xp, completed);
    streak.load(st, lastDate, hasLast != 0);
    if (!loaded.empty()) {
        quests.replaceAll(std::move(loaded), dailyDate);
        quests.setDefaultsVersion(1);
        quests.upgradeDefaults();
    } else {
        quests.setDailyDate(dailyDate);
    }
    stats.load(0, {}, {});
    stats.noteStreak(st);
    economy.load(completed * 20, {}, {}, {});
    return true;
}

bool readAll(const std::string& path, std::string& out) {
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

std::string legacyPathFor(const std::string& jsonPath) {
    const std::string ext = ".json";
    if (jsonPath.size() > ext.size() &&
        jsonPath.compare(jsonPath.size() - ext.size(), ext.size(), ext) == 0)
        return jsonPath.substr(0, jsonPath.size() - ext.size()) + ".txt";
    return {};
}

// Щоб битий файл не загубився, коли програма запише новий — лишаємо копію.
void backupCorrupt(const std::string& path, const std::string& content) {
    std::ofstream out(std::filesystem::u8path(path + ".corrupt"), std::ios::binary);
    if (out) out << content;
}

} // namespace

SaveManager::SaveManager(std::string path) : path_(std::move(path)) {}

bool SaveManager::save(const Player& player,
                       const QuestManager& quests,
                       const StreakTracker& streak,
                       const UserStats& stats,
                       const Economy& economy) const {
    // Android може вбити застосунок посеред запису: пишемо у тимчасовий файл і підміняємо
    // ним основний, щоб збереження ніколи не лишалось напівзаписаним.
    const std::string text = toJsonText(player, quests, streak, stats, economy);
    const std::string tmpPath = path_ + ".tmp";
    {
        std::ofstream tmp(std::filesystem::u8path(tmpPath), std::ios::binary);
        if (tmp) {
            tmp << text;
            tmp.flush();
            if (tmp.good()) {
                tmp.close();
                std::error_code ec;
                std::filesystem::rename(std::filesystem::u8path(tmpPath),
                                        std::filesystem::u8path(path_), ec);
                if (!ec) return true;
            }
        }
    }
    std::error_code ignored;
    std::filesystem::remove(std::filesystem::u8path(tmpPath), ignored);

    // Запасний варіант: прямий запис (як було раніше).
    std::ofstream out(std::filesystem::u8path(path_), std::ios::binary);
    if (!out) return false;
    out << text;
    out.flush();
    return out.good();
}

bool SaveManager::load(Player& player,
                       QuestManager& quests,
                       StreakTracker& streak,
                       UserStats& stats,
                       Economy& economy) const {
    std::string text;
    if (readAll(path_, text)) {
        Json root;
        JsonParser parser(text);
        if (parser.parse(root) && fromJson(root, player, quests, streak, stats, economy))
            return true;
        backupCorrupt(path_, text);
        return false;
    }

    // JSON ще немає — пробуємо старе збереження поруч.
    const std::string legacy = legacyPathFor(path_);
    if (!legacy.empty()) {
        std::ifstream in(std::filesystem::u8path(legacy), std::ios::binary);
        if (in && loadLegacyText(in, player, quests, streak, stats, economy))
            return true;
    }
    return false;
}
