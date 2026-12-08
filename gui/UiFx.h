#pragma once

#include "PlatformUi.h"

#include <QColor>
#include <QGraphicsDropShadowEffect>
#include <QWidget>

inline void applySoftShadow(QWidget *w)
{
    // Android: ефект тіні розмиває віджет програмно при кожному перемальовуванні (20+ карток у
    // списку, що прокручується) — це головне гальмо прокрутки. Межі карток лишаються зі стилю.
    if (PlatformUi::isAndroid())
        return;
    auto *fx = new QGraphicsDropShadowEffect(w);
    fx->setBlurRadius(28);
    fx->setOffset(0, 6);
    fx->setColor(QColor(47, 37, 69, 36));
    w->setGraphicsEffect(fx);
}
