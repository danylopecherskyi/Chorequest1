#pragma once
#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

// Один підтверджений квест в історії.
struct CompletionRecord {
    std::string date;     // YYYY-MM-DD
    std::string questId;
    std::string title;
    std::string room;     // "kitchen" / "bedroom" / "bath" / "laundry" або порожньо
    int xp = 0;           // скільки XP нараховано (разом зі стріком)
    std::string photo;    // шлях до фото відносно файлу збереження (може бути порожнім)
};

// Результат однієї перевірки фото (приймається чи ні) — пишеться у JSON.
struct VerificationRecord {
    std::string timestamp;    // YYYY-MM-DD HH:MM:SS
    std::string questId;
    std::string title;
    std::string provider;     // "local" або "gemini:<модель>"
    std::string status;       // "accepted" / "rejected" / "error"
    int confidencePercent = 0;
    std::string explanation;  // пояснення ШІ або причина відмови
    std::string photo;        // шлях до фото (лише для прийнятих)
};

// Статистика користувача. Лічильники по кімнатах і найкращий стрік живуть вічно,
// а історія обрізається до kMaxHistory останніх записів.
class UserStats {
public:
    static constexpr std::size_t kMaxHistory = 500;
    static constexpr std::size_t kMaxVerifications = 200;

    void recordCompletion(CompletionRecord record, int currentStreak);
    void noteStreak(int currentStreak); // оновлює рекорд (для старих збережень)

    int bestStreak() const { return bestStreak_; }
    const std::vector<CompletionRecord>& history() const { return history_; }
    const std::map<std::string, int>& roomCounts() const { return roomCounts_; }

    int completedOn(const std::string& dateIso) const;
    int completedInLastDays(int days) const; // включно із сьогодні

    // Кількість виконаних квестів по днях, від найстарішого до сьогодні.
    std::vector<std::pair<std::string, int>> dailyCounts(int days) const;

    // Ключ кімнати з найбільшою кількістю виконаних квестів або "".
    std::string favoriteRoom() const;

    void addVerification(VerificationRecord record);
    const std::vector<VerificationRecord>& verifications() const { return verifications_; }

    void load(int bestStreak,
              std::map<std::string, int> roomCounts,
              std::vector<CompletionRecord> history,
              std::vector<VerificationRecord> verifications = {});

private:
    int bestStreak_ = 0;
    std::map<std::string, int> roomCounts_;
    std::vector<CompletionRecord> history_;
    std::vector<VerificationRecord> verifications_;
};
