#pragma once

#include "Localization.h"
#include "Quest.h"
#include <QString>

enum class RoomKind { Kitchen, Bedroom, Bath, Laundry, LivingRoom, Yard };

// Порядок на головній: вітальня, спальня, кухня, ванна, подвір'я, пральня.
inline constexpr RoomKind kAllRooms[] = {
    RoomKind::LivingRoom, RoomKind::Bedroom, RoomKind::Kitchen,
    RoomKind::Bath, RoomKind::Yard, RoomKind::Laundry
};

inline QString questText(const Quest& q)
{
    return QString::fromStdString(q.title() + " " + q.description()).toLower();
}

// Стабільний ключ для збереження статистики (не змінювати!).
inline QString roomKey(RoomKind kind)
{
    switch (kind) {
    case RoomKind::Kitchen: return QStringLiteral("kitchen");
    case RoomKind::Bedroom: return QStringLiteral("bedroom");
    case RoomKind::Bath:    return QStringLiteral("bath");
    case RoomKind::Laundry: return QStringLiteral("laundry");
    case RoomKind::LivingRoom: return QStringLiteral("living");
    case RoomKind::Yard:    return QStringLiteral("yard");
    }
    return QStringLiteral("bedroom");
}

inline RoomKind roomFor(const Quest& q)
{
    // Власні квести мають явно вибрану кімнату.
    if (!q.room().empty()) {
        for (RoomKind kind : kAllRooms)
            if (roomKey(kind).toStdString() == q.room())
                return kind;
    }
    const QString t = questText(q);
    // Нові кімнати перевіряємо першими, щоб їхні слова не «перехопили» старі правила.
    if (t.contains(u"двір") || t.contains(u"двор") || t.contains(u"газон") || t.contains(u"город") || t.contains(u"листя"))
        return RoomKind::Yard;
    if (t.contains(u"вітальн") || t.contains(u"диван") || t.contains(u"пилосос") || t.contains(u"килим"))
        return RoomKind::LivingRoom;
    if (t.contains(u"посуд") || t.contains(u"їж") || t.contains(u"вечер") || t.contains(u"квіт")
        || t.contains(u"кухн") || t.contains(u"плит"))
        return RoomKind::Kitchen;
    if (t.contains(u"ванн") || t.contains(u"смітт"))
        return RoomKind::Bath;
    if (t.contains(u"прат") || t.contains(u"білиз") || t.contains(u"праль"))
        return RoomKind::Laundry;
    return RoomKind::Bedroom;
}

// objectName для стилів у style.qss.
inline QString roomObjectName(RoomKind kind)
{
    switch (kind) {
    case RoomKind::Kitchen: return QStringLiteral("roomKitchen");
    case RoomKind::Bedroom: return QStringLiteral("roomBedroom");
    case RoomKind::Bath:    return QStringLiteral("roomBath");
    case RoomKind::Laundry: return QStringLiteral("roomLaundry");
    case RoomKind::LivingRoom: return QStringLiteral("roomLiving");
    case RoomKind::Yard:    return QStringLiteral("roomYard");
    }
    return QStringLiteral("roomBedroom");
}

inline QString roomTitle(RoomKind kind)
{
    switch (kind) {
    case RoomKind::Kitchen: return Loc::tr("room.kitchen");
    case RoomKind::Bedroom: return Loc::tr("room.bedroom");
    case RoomKind::Bath:    return Loc::tr("room.bath");
    case RoomKind::Laundry: return Loc::tr("room.laundry");
    case RoomKind::LivingRoom: return Loc::tr("room.living");
    case RoomKind::Yard:    return Loc::tr("room.yard");
    }
    return Loc::tr("room.living");
}

inline QString roomIcon(RoomKind kind)
{
    switch (kind) {
    case RoomKind::Kitchen: return QStringLiteral("🍳");
    case RoomKind::Bedroom: return QStringLiteral("🛏️");
    case RoomKind::Bath:    return QStringLiteral("🛁");
    case RoomKind::Laundry: return QStringLiteral("🧺");
    case RoomKind::LivingRoom: return QStringLiteral("🏠");
    case RoomKind::Yard:    return QStringLiteral("🌳");
    }
    return QStringLiteral("✨");
}
