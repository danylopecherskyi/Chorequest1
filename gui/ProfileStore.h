#pragma once

#include <QString>

// Профіль користувача (profile.json). Нікнейм обов'язковий, решта — за бажанням.
struct UserProfile {
    QString nickname;
    int age = 0;          // 0 — не вказано
    QString hobbies;
    QString goal;
    QString avatar;       // шлях до аватара ВІДНОСНО папки з profile.json (напр. "avatars/avatar.png")

    // Налаштування інтерфейсу (теж живуть у profile.json).
    bool tutorialCompleted = false; // туторіал показується лише один раз
    bool darkMode = false;
    bool soundEnabled = true;
    QString language = QStringLiteral("en"); // en, uk, fr, de, es (за замовчуванням англійська)

    bool isValid() const { return !nickname.trimmed().isEmpty(); }
};

class ProfileStore {
public:
    // false, якщо файлу немає, він пошкоджений або в ньому немає нікнейма.
    static bool load(const QString& path, UserProfile& out);
    // Атомарний запис (QSaveFile): профіль не буде напівзаписаним навіть при збої.
    static bool save(const QString& path, const UserProfile& profile);
};
