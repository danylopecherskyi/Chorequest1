#pragma once

#include "AppSession.h"
#include "Localization.h"
#include "PlatformUi.h"

#include <QApplication>
#include <QComboBox>
#include <QMouseEvent>
#include <QPoint>
#include <QWheelEvent>

// Список мов, який не змінює вибір випадково під час прокручування сторінки.
//  * Колесо/тачпад: подію ігноруємо, тож її отримує QScrollArea й прокручує сторінку
//    (стандартний QComboBox перемикав би мову на кожному оберті колеса над ним).
//  * Android: стандартний QComboBox відкриває список у момент торкання, а відпускання пальця
//    над пунктом вже обирає мову. Тому, якщо палець стартував на списку й поїхав прокручувати,
//    мова могла змінитися. Тепер список відкривається лише на відпусканні, якщо це був тап.
class LanguageComboBox : public QComboBox {
public:
    explicit LanguageComboBox(QWidget *parent = nullptr) : QComboBox(parent) {}

protected:
    void wheelEvent(QWheelEvent *event) override { event->ignore(); }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (!PlatformUi::isAndroid()) {
            QComboBox::mousePressEvent(event);
            return;
        }
        pressPos_ = event->position().toPoint();
        pressed_ = (event->button() == Qt::LeftButton);
        event->accept();
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (!PlatformUi::isAndroid()) {
            QComboBox::mouseReleaseEvent(event);
            return;
        }
        const QPoint pos = event->position().toPoint();
        const bool tap = pressed_ && rect().contains(pos)
                         && (pos - pressPos_).manhattanLength() <= QApplication::startDragDistance();
        pressed_ = false;
        event->accept();
        if (tap)
            showPopup();
    }

private:
    QPoint pressPos_;
    bool pressed_ = false;
};

// Список мов для вибору в профілі та на екрані реєстрації. Вибір одразу застосовується:
// AppSession::setLanguage зберігає мову в profile.json і сповіщає інтерфейс.
inline QComboBox *makeLanguageBox(AppSession *session, QWidget *parent = nullptr)
{
    auto *box = new LanguageComboBox(parent);
    box->setObjectName(QStringLiteral("languageBox"));
    box->setCursor(Qt::PointingHandCursor);
    for (Loc::Language lang : Loc::allLanguages())
        box->addItem(Loc::flag(lang) + QStringLiteral("  ") + Loc::nativeName(lang), Loc::code(lang));
    box->setCurrentIndex(static_cast<int>(Loc::language()));
    QObject::connect(box, QOverload<int>::of(&QComboBox::activated), box, [session, box](int index) {
        session->setLanguage(box->itemData(index).toString());
    });
    return box;
}
