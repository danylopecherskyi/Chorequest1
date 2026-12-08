#include "ProfileStore.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSaveFile>

bool ProfileStore::load(const QString& path, UserProfile& out)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return false;

    const QJsonObject o = doc.object();
    UserProfile p;
    p.nickname = o.value(QStringLiteral("nickname")).toString().trimmed();
    p.age = o.value(QStringLiteral("age")).toInt(0); // null / відсутнє → 0
    if (p.age < 0 || p.age > 120)
        p.age = 0;
    p.hobbies = o.value(QStringLiteral("hobbies")).toString().trimmed();
    p.goal = o.value(QStringLiteral("goal")).toString().trimmed();
    p.avatar = o.value(QStringLiteral("avatar")).toString().trimmed();
    p.tutorialCompleted = o.value(QStringLiteral("tutorialCompleted")).toBool(false);
    p.darkMode = o.value(QStringLiteral("darkMode")).toBool(false);
    p.soundEnabled = o.value(QStringLiteral("soundEnabled")).toBool(true);
    p.language = o.value(QStringLiteral("language")).toString(QStringLiteral("en")).trimmed();
    if (!p.isValid())
        return false;

    out = p;
    return true;
}

bool ProfileStore::save(const QString& path, const UserProfile& profile)
{
    QJsonObject o;
    o.insert(QStringLiteral("version"), 1);
    o.insert(QStringLiteral("nickname"), profile.nickname.trimmed());
    if (profile.age > 0)
        o.insert(QStringLiteral("age"), profile.age);
    else
        o.insert(QStringLiteral("age"), QJsonValue(QJsonValue::Null));
    o.insert(QStringLiteral("hobbies"), profile.hobbies.trimmed());
    o.insert(QStringLiteral("goal"), profile.goal.trimmed());
    o.insert(QStringLiteral("avatar"), profile.avatar);
    o.insert(QStringLiteral("tutorialCompleted"), profile.tutorialCompleted);
    o.insert(QStringLiteral("darkMode"), profile.darkMode);
    o.insert(QStringLiteral("soundEnabled"), profile.soundEnabled);
    o.insert(QStringLiteral("language"), profile.language);

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    return file.commit();
}
