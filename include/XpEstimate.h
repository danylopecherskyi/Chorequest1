#pragma once
#include <algorithm>
#include <string>

// Запасна оцінка XP за довжиною тексту, коли Gemini недоступний.
// Результат — кратне 5, в межах 10..80 (Gemini може оцінити до 200).
inline int localXpEstimate(const std::string& title, const std::string& description) {
    // Рахуємо символи UTF-8 (а не байти), щоб кирилиця не завищувала оцінку.
    auto chars = [](const std::string& s) {
        int n = 0;
        for (unsigned char c : s)
            if ((c & 0xC0) != 0x80) ++n;
        return n;
    };
    const int raw = 12 + chars(title) / 2 + chars(description) / 4;
    const int clamped = std::clamp(raw, 10, 80);
    return (clamped + 2) / 5 * 5;
}
