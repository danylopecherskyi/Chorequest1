#pragma once

#include <QAbstractButton>
#include <QApplication>
#include <QChildEvent>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPointer>
#include <QScreen>
#include <QTimer>
#include <QWindow>
#include <QtMath>
#include <cmath>
#include <deque>
#include <QFrame>
#include <QLabel>
#include <QLayout>
#include <QLayoutItem>
#include <QEvent>
#include <QMetaObject>
#include <QObject>
#include <QPaintEvent>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScrollerProperties>
#include <QSizePolicy>
#include <QShowEvent>
#include <QStyle>
#include <QVariant>
#include <QWidget>

#include <functional>
#include <utility>

// Захист від «з'їзду» інтерфейсу вбік (див. звіт про горизонтальний зсув).
//
// Усі сторінки — вертикальні списки в QScrollArea з вимкненою горизонтальною смугою. Але
// ScrollBarAlwaysOff лише ховає смугу: діапазон прокрутки лишається, і якщо вміст має
// мінімальну ширину більшу за екран, сторінка стає ширшою за вікно (кнопки зліва/справа
// обрізані), а її можна ще й зсунути вбік жестом/колесом — і зсув зберігається, бо
// QStackedWidget тримає сторінки живими.

#ifdef Q_OS_ANDROID
// Власна одно-пальцева прокрутка замість QScroller.
//  * QScroller обмежений 60 к/с (QScrollerProperties::FrameRate максимум Fps60) і крутиться на
//    таймері 16 мс — на екрані 120 Гц це давало ривки. Тут таймер іде з частотою екрана, а
//    фізика рахується за реальним часом (dt), тож рух рівний навіть коли кадр запізнюється.
//  * QScroller тримає власну позицію поруч зі смугами прокрутки; у кінці списку вона
//    розходилась зі смугою (смуги ще й «відкочувалися» захистом від зсуву вбік) — звідси
//    стрибок нагору. Тут єдине джерело істини — verticalScrollBar().
//  * Фільтр стоїть на в'юпорті та на всіх вкладених віджетах (кнопки перехоплюють натискання,
//    тож лише на в'юпорті палець, що стартував на кнопці, не прокручував би нічого).
class TouchScroller : public QObject {
public:
    explicit TouchScroller(QScrollArea *area)
        : QObject(area), area_(area)
    {
        timer_.setTimerType(Qt::PreciseTimer);
        QObject::connect(&timer_, &QTimer::timeout, this, [this] { tick(); });
        watchTree(area_->viewport());
    }

    // Повторно навісити фільтр на всі віджети (після setWidget / перебудови вмісту).
    void rescan() { watchTree(area_->viewport()); }

protected:
    bool eventFilter(QObject *, QEvent *event) override
    {
        if (synthetic_)
            return false;
        switch (event->type()) {
        case QEvent::ChildPolished:
            if (auto *w = qobject_cast<QWidget *>(static_cast<QChildEvent *>(event)->child()))
                watchTree(w);
            return false;
        case QEvent::MouseButtonPress:
            return onPress(static_cast<QMouseEvent *>(event));
        case QEvent::MouseMove:
            return onMove(static_cast<QMouseEvent *>(event));
        case QEvent::MouseButtonRelease:
            return onRelease(static_cast<QMouseEvent *>(event));
        default:
            return false;
        }
    }

private:
    struct Sample { qint64 ms; qreal y; };

    QScrollBar *bar() const { return area_->verticalScrollBar(); }

    void watchTree(QWidget *w)
    {
        w->installEventFilter(this);
        const auto kids = w->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
        for (QWidget *kid : kids)
            watchTree(kid);
    }

    bool onPress(QMouseEvent *e)
    {
        if (e->button() != Qt::LeftButton)
            return false;
        const bool wasMoving = timer_.isActive();
        stopKinetic();
        pressed_ = true;
        dragging_ = false;
        swallow_ = wasMoving; // тап, що зупиняє інерцію, не має «натискати» кнопку під пальцем
        pressY_ = e->globalPosition().y();
        startValue_ = bar()->value();
        target_ = qobject_cast<QWidget *>(QApplication::widgetAt(e->globalPosition().toPoint()));
        samples_.clear();
        clock_.start();
        samples_.push_back({0, pressY_});
        return swallow_;
    }

    bool onMove(QMouseEvent *e)
    {
        if (!pressed_ || !(e->buttons() & Qt::LeftButton))
            return false;
        const qreal y = e->globalPosition().y();
        if (!dragging_) {
            const int slop = qMax(8, QApplication::startDragDistance());
            if (std::abs(y - pressY_) < slop)
                return swallow_;
            dragging_ = true;
            cancelPressOnTarget();
            pressY_ = y;            // слоп «з'їдаємо», щоб вміст не підстрибнув
            startValue_ = bar()->value();
        }
        setPos(startValue_ - (y - pressY_));
        samples_.push_back({clock_.elapsed(), y});
        while (samples_.size() > 2 && clock_.elapsed() - samples_.front().ms > 120)
            samples_.pop_front();
        return true;
    }

    bool onRelease(QMouseEvent *e)
    {
        if (e->button() != Qt::LeftButton || !pressed_)
            return false;
        pressed_ = false;
        if (dragging_) {
            dragging_ = false;
            const qint64 now = clock_.elapsed();
            qreal v = 0;
            if (samples_.size() >= 2 && now - samples_.back().ms < 60) {
                const Sample& a = samples_.front();
                const Sample& b = samples_.back();
                const qreal dt = qMax<qint64>(1, b.ms - a.ms) / 1000.0;
                v = -(b.y - a.y) / dt; // px/с у координатах смуги прокрутки
            }
            startKinetic(v);
            return true;
        }
        if (swallow_) {
            swallow_ = false;
            return true;
        }
        return false;
    }

    // Віджет, на якому стартував палець (кнопка), отримує «відпускання» поза собою: він
    // знімає натиснутий стан і не викликає clicked().
    void cancelPressOnTarget()
    {
        if (!target_)
            return;
        synthetic_ = true;
        QMouseEvent release(QEvent::MouseButtonRelease, QPointF(-5000, -5000), QPointF(-5000, -5000),
                            Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(target_, &release);
        synthetic_ = false;
        target_.clear();
    }

    void setPos(qreal v)
    {
        QScrollBar *b = bar();
        pos_ = qBound<qreal>(b->minimum(), v, b->maximum());
        b->setValue(qRound(pos_));
    }

    void startKinetic(qreal v)
    {
        constexpr qreal kMinFling = 120.0, kMaxFling = 9000.0;
        if (std::abs(v) < kMinFling)
            return;
        v_ = qBound(-kMaxFling, v, kMaxFling);
        pos_ = bar()->value();
        const QScreen *screen = area_->screen();
        const qreal hz = (screen && screen->refreshRate() > 20) ? screen->refreshRate() : 60.0;
        timer_.setInterval(qMax(2, qRound(1000.0 / hz)));
        frame_.start();
        timer_.start();
    }

    void stopKinetic() { timer_.stop(); v_ = 0; }

    void tick()
    {
        const qreal dt = qMin<qreal>(0.05, frame_.nsecsElapsed() / 1e9);
        frame_.restart();
        QScrollBar *b = bar();
        pos_ += v_ * dt;
        v_ *= std::exp(-dt / 0.33); // тертя як у системних списках Android
        if (pos_ <= b->minimum() || pos_ >= b->maximum()) {
            setPos(pos_);           // клампимо, без відскоку й без стрибків
            stopKinetic();
            return;
        }
        b->setValue(qRound(pos_));
        if (std::abs(v_) < 25.0)
            stopKinetic();
    }

    QScrollArea *area_;
    QTimer timer_;
    QElapsedTimer clock_, frame_;
    std::deque<Sample> samples_;
    QPointer<QWidget> target_;
    qreal pressY_ = 0, pos_ = 0, v_ = 0;
    int startValue_ = 0;
    bool pressed_ = false, dragging_ = false, swallow_ = false, synthetic_ = false;
};
#endif

// QScrollArea, яка прокручується лише вертикально: горизонтальний зсув завжди 0.
class PageScrollArea : public QScrollArea {
public:
    explicit PageScrollArea(QWidget *parent = nullptr)
        : QScrollArea(parent)
    {
        setWidgetResizable(true);
        setFrameShape(QFrame::NoFrame);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        // Keep the page rooted to the top-left if the child is ever narrower than
        // the viewport. QScrollArea otherwise positions it with alignedRect().
        setAlignment(Qt::AlignLeft | Qt::AlignTop);

#ifdef Q_OS_ANDROID
        // Qt Widgets на Android не прокручують QScrollArea одним пальцем — додаємо власну
        // прокрутку (TouchScroller, див. вище). Смуги прокрутки на дотиковому екрані не
        // потрібні, а їхня поява/зникнення змінювала ширину в'юпорта, переносила тексти й
        // міняла висоту вмісту просто під час прокрутки.
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroller_ = new TouchScroller(this);
#endif

        viewport()->installEventFilter(this); // стежимо за шириною видимої області

        QScrollBar *bar = horizontalScrollBar();
        // Будь-яка спроба зсунути вміст убік (колесо, pan-жест, фокус) відкочується одразу.
        connect(bar, &QScrollBar::valueChanged, this, [bar](int value) {
            if (value != 0)
                bar->setValue(0);
        });
        connect(bar, &QScrollBar::rangeChanged, this, [bar](int, int) {
            if (bar->value() != 0)
                bar->setValue(0);
        });
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == viewport() && event->type() == QEvent::Resize)
            clampContentWidth();
        return QScrollArea::eventFilter(watched, event);
    }

    void showEvent(QShowEvent *event) override
    {
        QScrollArea::showEvent(event);
        clampContentWidth();
#ifdef Q_OS_ANDROID
        if (scroller_)
            scroller_->rescan();
#endif
        // Сторінка могла бути зсунута, поки була прихована у QStackedWidget.
        QScrollBar *bar = horizontalScrollBar();
        if (bar->value() != 0)
            bar->setValue(0);
    }

private:
#ifdef Q_OS_ANDROID
    TouchScroller *scroller_ = nullptr;
#endif
    // Keep the page as wide as the viewport. Horizontal overflow is still blocked
    // by ScrollBarAlwaysOff + the scrollbar value/range guards above.
    //
    // Do not call setMaximumWidth(viewport()->width()). QScrollArea::updateScrollBars()
    // sizes a widgetResizable child with qSmartMaxSize(); a max-width cap equal to
    // the viewport (or a stale smaller width from an earlier resize) stops the page
    // expanding. Height-for-width layouts then leave unused side margins.
    void clampContentWidth()
    {
        QWidget *content = widget();
        if (!content)
            return;
        if (content->maximumWidth() < QWIDGETSIZE_MAX)
            content->setMaximumWidth(QWIDGETSIZE_MAX);
        QSizePolicy policy = content->sizePolicy();
        if (policy.horizontalPolicy() != QSizePolicy::Expanding) {
            policy.setHorizontalPolicy(QSizePolicy::Expanding);
            content->setSizePolicy(policy);
        }
#ifndef QT_NO_DEBUG
        const int available = viewport()->width();
        if (available > 0)
            reportOverflow(content->minimumSizeHint().width() - available);
#endif
    }

#ifndef QT_NO_DEBUG
    // Діагностика (лише debug-збірки): якщо мінімальна ширина вмісту більша за екран, у логу
    // з'явиться назва сторінки і на скільки пікселів вона не вміщається.
    void reportOverflow(int overflow) const
    {
        if (overflow > 0) {
            const QWidget *page = parentWidget();
            qWarning("[layout] %s: content needs %d px more than the %d px viewport (it will be clipped)",
                     page ? page->metaObject()->className() : "?", overflow, viewport()->width());
        }
    }
#endif
};

// Мітка з переносом, яка може бути вужчою за своє найдовше слово (політика Ignored по горизонталі:
// завелике слово обріжеться, але не розтягне картку). Викликати після setWordWrap(true).
inline void allowShrink(QLabel *label)
{
    QSizePolicy policy = label->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Ignored);
    label->setSizePolicy(policy);
}

// Мітка, яка скорочує текст трикрапкою замість того, щоб розтягувати макет.
// Для користувацького тексту без пробілів (нікнейм до 24 символів, титул): звичайна QLabel
// навіть із wordWrap не вміє переносити всередині слова, тож її мінімальна ширина = слову.
class ElidedLabel : public QLabel {
public:
    explicit ElidedLabel(QWidget *parent = nullptr) : QLabel(parent) {}

    QSize minimumSizeHint() const override
    {
        return QSize(0, QLabel::minimumSizeHint().height());
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const QRect area = contentsRect();
        const QString shown = fontMetrics().elidedText(text(), Qt::ElideRight, area.width());
        style()->drawItemText(&painter, area, alignment(), palette(), isEnabled(), shown,
                              foregroundRole());
    }
};

// Перемальовує сторінку на сигнал `changed` лише коли вона видима. Сторінки в QStackedWidget
// живі всі одразу, і раніше кожне виконання квесту перебудовувало вміст усіх шести (десятки
// карток із тінями) у потоці UI — відчутне гальмо на Android. Прихована сторінка лише
// позначається «застарілою» й оновлюється в момент показу.
class LazyRefresh : public QObject {
public:
    LazyRefresh(QWidget *page, std::function<void()> refresh)
        : QObject(page), page_(page), refresh_(std::move(refresh))
    {
        page_->installEventFilter(this);
    }

    // Слот для connect(session, &AppSession::changed, lazy, &LazyRefresh::request).
    void request()
    {
        if (page_->isVisible()) {
            dirty_ = false;
            refresh_();
        } else {
            dirty_ = true;
        }
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == page_ && event->type() == QEvent::Show && dirty_) {
            dirty_ = false;
            refresh_();
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QWidget *page_;
    std::function<void()> refresh_;
    bool dirty_ = false;
};

// Прибирає елементи зі списку карток. Старі віджети спершу ховаємо: deleteLater() видаляє їх
// лише після повернення в цикл подій (а quest-flow працює всередині вкладеного exec() діалогу),
// і до того вони лишаються видимими поверх нових карток.
inline void discardLayoutItems(QLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }
}
