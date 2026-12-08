#pragma once
#include <string>

struct CalendarDate {
    int year = 1970;
    int month = 1;
    int day = 1;

    bool operator==(const CalendarDate& o) const {
        return year == o.year && month == o.month && day == o.day;
    }
    bool operator!=(const CalendarDate& o) const { return !(*this == o); }
};

class StreakTracker {
public:
    static CalendarDate today();
    static CalendarDate yesterdayOf(const CalendarDate& d);
    static std::string toString(const CalendarDate& d);
    static CalendarDate fromString(const std::string& s); // YYYY-MM-DD

    int currentStreak() const { return streak_; }
    CalendarDate lastCompletion() const { return last_; }
    bool hasLastDate() const { return hasLast_; }

    // Викликати на старті: якщо пропущено день — стрік = 0.
    void refreshForToday();

    // Позначити виконання квесту сьогодні. Повертає бонусний XP за стрік.
    int recordCompletionToday();

    std::string fireDisplay() const; // 🔥×N

    void load(int streak, const std::string& lastDateIso, bool hasLast);

private:
    int streak_ = 0;
    CalendarDate last_{};
    bool hasLast_ = false;
};
