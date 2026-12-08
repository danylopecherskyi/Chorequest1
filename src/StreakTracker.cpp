#include "StreakTracker.h"
#include <chrono>
#include <ctime>
#include <sstream>

CalendarDate StreakTracker::today() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    return CalendarDate{tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday};
}

CalendarDate StreakTracker::yesterdayOf(const CalendarDate& d) {
    std::tm tm{};
    tm.tm_year = d.year - 1900;
    tm.tm_mon = d.month - 1;
    tm.tm_mday = d.day - 1; // mktime нормалізує
    tm.tm_hour = 12;
    std::mktime(&tm);
    return CalendarDate{tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday};
}

std::string StreakTracker::toString(const CalendarDate& d) {
    std::ostringstream oss;
    oss << d.year << '-';
    if (d.month < 10) oss << '0';
    oss << d.month << '-';
    if (d.day < 10) oss << '0';
    oss << d.day;
    return oss.str();
}

CalendarDate StreakTracker::fromString(const std::string& s) {
    CalendarDate d;
    char dash1 = 0, dash2 = 0;
    std::istringstream iss(s);
    iss >> d.year >> dash1 >> d.month >> dash2 >> d.day;
    return d;
}

void StreakTracker::refreshForToday() {
    if (!hasLast_) return;
    const CalendarDate t = today();
    if (last_ == t) return;
    if (last_ == yesterdayOf(t)) return; // стрік ще живий до кінця сьогодні
    streak_ = 0; // пропущений день
}

int StreakTracker::recordCompletionToday() {
    const CalendarDate t = today();
    if (hasLast_ && last_ == t) {
        if (streak_ >= 30) return 100;
        if (streak_ >= 7) return 40;
        if (streak_ >= 3) return 15;
        return 0;
    }

    if (hasLast_ && last_ == yesterdayOf(t))
        ++streak_;
    else
        streak_ = 1;

    last_ = t;
    hasLast_ = true;

    if (streak_ >= 30) return 100;
    if (streak_ >= 7) return 40;
    if (streak_ >= 3) return 15;
    return 0;
}

std::string StreakTracker::fireDisplay() const {
    return "🔥×" + std::to_string(streak_);
}

void StreakTracker::load(int streak, const std::string& lastDateIso, bool hasLast) {
    streak_ = streak < 0 ? 0 : streak;
    hasLast_ = hasLast && lastDateIso.size() >= 8;
    if (hasLast_) last_ = fromString(lastDateIso);
}
