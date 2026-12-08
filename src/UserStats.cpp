#include "UserStats.h"
#include "StreakTracker.h"
#include <algorithm>

void UserStats::recordCompletion(CompletionRecord record, int currentStreak) {
    if (!record.room.empty())
        ++roomCounts_[record.room];
    history_.push_back(std::move(record));
    if (history_.size() > kMaxHistory)
        history_.erase(history_.begin(),
                       history_.begin() + static_cast<std::ptrdiff_t>(history_.size() - kMaxHistory));
    noteStreak(currentStreak);
}

void UserStats::noteStreak(int currentStreak) {
    bestStreak_ = std::max(bestStreak_, currentStreak);
}

int UserStats::completedOn(const std::string& dateIso) const {
    int n = 0;
    for (const auto& r : history_)
        if (r.date == dateIso) ++n;
    return n;
}

std::vector<std::pair<std::string, int>> UserStats::dailyCounts(int days) const {
    std::vector<std::pair<std::string, int>> out;
    if (days <= 0) return out;

    CalendarDate d = StreakTracker::today();
    for (int i = 0; i < days; ++i) {
        out.emplace_back(StreakTracker::toString(d), 0);
        d = StreakTracker::yesterdayOf(d);
    }
    std::reverse(out.begin(), out.end());

    for (const auto& r : history_) {
        for (auto& day : out) {
            if (day.first == r.date) { ++day.second; break; }
        }
    }
    return out;
}

int UserStats::completedInLastDays(int days) const {
    int total = 0;
    for (const auto& day : dailyCounts(days))
        total += day.second;
    return total;
}

std::string UserStats::favoriteRoom() const {
    std::string best;
    int bestCount = 0;
    for (const auto& [room, count] : roomCounts_) {
        if (count > bestCount) { best = room; bestCount = count; }
    }
    return best;
}

void UserStats::addVerification(VerificationRecord record) {
    verifications_.push_back(std::move(record));
    if (verifications_.size() > kMaxVerifications)
        verifications_.erase(verifications_.begin(),
                             verifications_.begin() +
                                 static_cast<std::ptrdiff_t>(verifications_.size() - kMaxVerifications));
}

void UserStats::load(int bestStreak,
                     std::map<std::string, int> roomCounts,
                     std::vector<CompletionRecord> history,
                     std::vector<VerificationRecord> verifications) {
    bestStreak_ = std::max(0, bestStreak);
    roomCounts_ = std::move(roomCounts);
    history_ = std::move(history);
    if (history_.size() > kMaxHistory)
        history_.erase(history_.begin(),
                       history_.begin() + static_cast<std::ptrdiff_t>(history_.size() - kMaxHistory));
    verifications_ = std::move(verifications);
    if (verifications_.size() > kMaxVerifications)
        verifications_.erase(verifications_.begin(),
                             verifications_.begin() +
                                 static_cast<std::ptrdiff_t>(verifications_.size() - kMaxVerifications));
}
