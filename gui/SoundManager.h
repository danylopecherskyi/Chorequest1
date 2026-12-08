#pragma once

#include <QHash>
#include <QString>

class QSoundEffect;

// Короткі звуки подій: "quest", "levelup", "purchase", "daily" (ресурси :/sounds/*.wav).
// Якщо модуль Qt Multimedia не встановлено, програє системний сигнал.
class SoundManager {
public:
    static SoundManager& instance();

    void setEnabled(bool on) { enabled_ = on; }
    bool enabled() const { return enabled_; }

    void play(const QString& name);

private:
    SoundManager() = default;

    bool enabled_ = true;
#ifdef CHOREQUEST_HAS_MULTIMEDIA
    QHash<QString, QSoundEffect *> effects_;
#endif
};
