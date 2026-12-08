#include "Player.h"
#include <algorithm>

Player::Player(std::string nickname) : nickname_(std::move(nickname)) {}

int Player::xpForLevel(int level) {
    // Формула: на рівень L потрібно 80 + 40*L XP (L=1 → 120, L=5 → 280 ...).
    return 80 + 40 * level;
}

int Player::xpToNextLevel() const {
    return xpForLevel(level_);
}

int Player::totalXp() const {
    int total = xp_;
    for (int l = 1; l < level_; ++l)
        total += xpForLevel(l);
    return total;
}

std::vector<int> Player::addXp(int amount) {
    std::vector<int> leveled;
    if (amount < 0) amount = 0;
    xp_ += amount;
    while (xp_ >= xpToNextLevel()) {
        xp_ -= xpToNextLevel();
        ++level_;
        leveled.push_back(level_);
    }
    return leveled;
}

void Player::loadState(std::string nickname, int level, int xp, int completed) {
    nickname_ = std::move(nickname);
    // Стеля захищає від пошкодженого збереження: totalXp() ітерує по рівнях і складає xpForLevel(),
    // а сума по 10 000 рівнях (≈ 2,0·10^9 XP) ще вміщується в int; вище було б переповнення.
    // Досягти такого рівня в грі неможливо.
    constexpr int kMaxLoadedLevel = 10000;
    level_ = std::clamp(level, 1, kMaxLoadedLevel);
    // Інваріант addXp(): XP на поточному рівні завжди менше, ніж потрібно для наступного.
    xp_ = std::clamp(xp, 0, xpForLevel(level_) - 1);
    completedQuests_ = std::max(0, completed);
}
