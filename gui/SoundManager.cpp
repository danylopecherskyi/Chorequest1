#include "SoundManager.h"

#include <QApplication>
#include <QUrl>

#ifdef CHOREQUEST_HAS_MULTIMEDIA
#include <QSoundEffect>
#endif

SoundManager& SoundManager::instance()
{
    static SoundManager manager;
    return manager;
}

void SoundManager::play(const QString& name)
{
    if (!enabled_)
        return;

#ifdef CHOREQUEST_HAS_MULTIMEDIA
    QSoundEffect *effect = effects_.value(name, nullptr);
    if (!effect) {
        effect = new QSoundEffect(qApp);
        effect->setSource(QUrl(QStringLiteral("qrc:/sounds/%1.wav").arg(name)));
        effect->setVolume(0.85f);
        effects_.insert(name, effect);
    }
    effect->play();
#else
    Q_UNUSED(name);
    QApplication::beep();
#endif
}
