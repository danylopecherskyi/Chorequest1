#pragma once

#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QEvent>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QPushButton>
#include <QScreen>
#include <QWidget>
#include <QtGlobal>

// Різниця між десктопом і Android в одному місці.
namespace PlatformUi {

constexpr bool isAndroid()
{
#ifdef Q_OS_ANDROID
    return true;
#else
    return false;
#endif
}

// Десктоп: фіксований «телефонний» розмір вікна.
// Android: нічого не робимо — вікно розтягує платформа, а макет підлаштовується.
inline void applyFixedSize(QWidget *w, int width, int height)
{
    if (!isAndroid())
        w->setFixedSize(width, height);
}

inline void applyFixedWidth(QWidget *w, int width)
{
    if (!isAndroid())
        w->setFixedWidth(width);
}

// Ширина доступної області екрана (0, якщо екрана ще немає).
inline int screenWidth()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    return screen ? screen->availableGeometry().width() : 0;
}

// Android: діалог ніколи не ширший за екран (довгі рядки з переносом інакше роздувають його
// до ~80 символів і кнопки вилазять за край). Десктоп: нічого не робимо.
inline void limitToScreenWidth(QWidget *w, int margin = 32)
{
    if (!isAndroid())
        return;
    const int available = screenWidth();
    if (available > margin) {
        // Не «максимум», а саме ширина екрана: інакше діалог лишається вузькою коробкою посередині.
        w->setMinimumWidth(available - margin);
        w->setMaximumWidth(available - margin);
    }
}

// Android: тримає діалог на всю площу екрана.
class FullScreenKeeper : public QObject {
public:
    explicit FullScreenKeeper(QDialog *d) : QObject(d), dialog_(d)
    {
        d->installEventFilter(this);
        QObject::connect(qApp, &QGuiApplication::primaryScreenChanged, this, [this] { apply(); });
        if (QScreen *s = QGuiApplication::primaryScreen())
            QObject::connect(s, &QScreen::geometryChanged, this, [this] { apply(); });
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == dialog_ && event->type() == QEvent::Show) {
            apply();
            QTimer::singleShot(0, this, [this] {
                if (dialog_ && dialog_->isVisible())
                    dialog_->showFullScreen(); // примусово, як для головного вікна
                apply();
            });
            QTimer::singleShot(150, this, [this] { apply(); }); // після зникнення системних панелей
        }
        return QObject::eventFilter(watched, event);
    }

private:
    void apply()
    {
        const QScreen *s = QGuiApplication::primaryScreen();
        if (!dialog_ || !dialog_->isVisible() || !s)
            return;
        // Не лише геометрія: якщо платформа ігнорує стан «на весь екран», розмір усе одно
        // жорстко дорівнює екрану (мінімум = максимум), тож «коробка посередині» неможлива.
        const QSize size = s->geometry().size();
        dialog_->setMinimumSize(size);
        dialog_->setMaximumSize(size);
        dialog_->setGeometry(s->geometry());
        if (!(dialog_->windowState() & Qt::WindowFullScreen))
            dialog_->setWindowState(dialog_->windowState() | Qt::WindowFullScreen);
    }
    QPointer<QDialog> dialog_;
};

// Android: діалог-сторінка (реєстрація, туторіал) займає весь екран, як головне вікно.
// Десктоп: нічого не робимо (лишається фіксований розмір 430 px).
inline void makeFullScreenDialog(QDialog *d)
{
    if (!isAndroid())
        return;
    d->setMinimumSize(0, 0);
    d->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    d->setWindowState(d->windowState() | Qt::WindowFullScreen); // QDialog::exec() покаже на весь екран
    // Перший показ на Android: платформа іноді віддає діалогу геометрію ще до того, як
    // сховалися системні панелі, або розмір «за замовчуванням». Після показу (і при зміні
    // геометрії екрана / повороті) примусово розтягуємо діалог на весь екран.
    new FullScreenKeeper(d);
}

// Android: мінімальна висота елемента керування для пальця (рекомендація Material — 48 dp).
// Десктоп: нічого не змінюється.
inline void touchTarget(QWidget *w, int minHeight = 44)
{
    if (isAndroid())
        w->setMinimumHeight(qMax(w->minimumHeight(), minHeight));
}

// Головне вікно: Android — повний екран (без рядка стану й панелі навігації),
// десктоп — звичайний show().
inline void showMainWindow(QWidget *w)
{
#ifdef Q_OS_ANDROID
    w->showFullScreen();
#else
    w->show();
#endif
}

// Android: один глобальний фільтр подій (ставиться в main()).
//  1) Системна «Назад» закриває список, що випадає, або відкритий діалог. Без цього вона
//     обробляється лише головним вікном, а діалог лишається на екрані.
//  2) Кожна кнопка, список і поле вводу отримує мінімальну висоту 44 px, зокрема створені
//     пізніше й у діалогах (QMessageBox). Фіксовані малі елементи не чіпаємо.
class AndroidInputGuard : public QObject {
public:
    explicit AndroidInputGuard(QObject *parent = nullptr) : QObject(parent) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::Polish) {
            if (auto *widget = qobject_cast<QWidget *>(watched))
                enlargeForTouch(widget);
        } else if (event->type() == QEvent::KeyPress
                   && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Back) {
            return handleBack();
        }
        return QObject::eventFilter(watched, event);
    }

private:
    static void enlargeForTouch(QWidget *widget)
    {
        constexpr int kMinHeight = 44;
        const bool tappable = qobject_cast<QPushButton *>(widget) || qobject_cast<QComboBox *>(widget)
                              || qobject_cast<QLineEdit *>(widget);
        if (tappable && widget->minimumHeight() < kMinHeight && widget->maximumHeight() >= kMinHeight)
            widget->setMinimumHeight(kMinHeight);
    }

    static bool handleBack()
    {
        if (QWidget *popup = QApplication::activePopupWidget()) {
            popup->close();
            return true;
        }
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            // Під час синхронної перевірки фото/оцінки XP діалог закривати не можна ("cqBusy").
            if (!dialog->property("cqBusy").toBool())
                dialog->reject();
            return true;
        }
        return false; // без діалогів «Назад» обробляє MainWindow::keyPressEvent
    }
};

inline void installAndroidInputGuard(QApplication& app)
{
    if (isAndroid())
        app.installEventFilter(new AndroidInputGuard(&app));
}

} // namespace PlatformUi
