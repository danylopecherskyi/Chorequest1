#include "Celebration.h"
#include "FlameWidget.h"
#include "Localization.h"
#include "PlatformUi.h"
#include "SoundManager.h"
#include "ThemeManager.h"

#include <QElapsedTimer>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QRandomGenerator>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

#include <cmath>
#include <vector>

namespace {

double rnd(double lo, double hi)
{
    return lo + (hi - lo) * QRandomGenerator::global()->generateDouble();
}

// Конфеті, що сиплеться на всю площу діалогу. Не перехоплює мишу.
class ConfettiWidget : public QWidget {
public:
    ConfettiWidget(QWidget *parent, int intensity)
        : QWidget(parent), intensity_(intensity)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        timer_.setInterval(PlatformUi::isAndroid() ? 33 : 16); // Android: 30 fps вистачає й не гріє телефон
        connect(&timer_, &QTimer::timeout, this, [this] { step(); });
    }

    void start()
    {
        clock_.start();
        last_ = 0;
        spawnBurst(intensity_ >= 2 ? 170 : 90);
        if (intensity_ >= 2) { // «гармати» з нижніх кутів
            spawnCannon(0.05, 1.0, 1);
            spawnCannon(0.95, 1.0, -1);
        }
        timer_.start();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, !PlatformUi::isAndroid());
        p.setPen(Qt::NoPen);
        for (const Particle& c : particles_) {
            p.save();
            p.translate(c.x, c.y);
            p.rotate(c.rot);
            p.setBrush(c.color);
            if (c.round)
                p.drawEllipse(QPointF(0, 0), c.size * 0.5, c.size * 0.5);
            else
                p.drawRect(QRectF(-c.size * 0.5, -c.size * 0.3, c.size, c.size * 0.6));
            p.restore();
        }
    }

private:
    struct Particle {
        double x, y, vx, vy, rot, vrot, size;
        QColor color;
        bool round;
    };

    QColor randomColor() const
    {
        static const char *colors[] = {"#12C2D6", "#0A8FD8", "#FF8A1F", "#FFC107",
                                       "#FF6B8B", "#FFFFFF", "#7CE08A"};
        return QColor(colors[QRandomGenerator::global()->bounded(7)]);
    }

    void spawnBurst(int count)
    {
        for (int i = 0; i < count; ++i)
            particles_.push_back({rnd(0, width()), rnd(-height() * 0.4, 0), rnd(-60, 60), rnd(40, 160),
                                  rnd(0, 360), rnd(-300, 300), rnd(6, 12), randomColor(),
                                  QRandomGenerator::global()->bounded(3) == 0});
    }

    void spawnCannon(double xFraction, double yFraction, int direction)
    {
        for (int i = 0; i < 60; ++i)
            particles_.push_back({width() * xFraction, height() * yFraction,
                                  direction * rnd(80, 320), rnd(-620, -260),
                                  rnd(0, 360), rnd(-400, 400), rnd(6, 11), randomColor(),
                                  QRandomGenerator::global()->bounded(3) == 0});
    }

    void step()
    {
        const qint64 now = clock_.elapsed();
        const double dt = std::min(0.05, (now - last_) / 1000.0);
        last_ = now;

        // Перші ~1.3 с підсипаємо ще, щоб дощ не обривався одразу.
        if (now < 1300)
            spawnBurst(intensity_ >= 2 ? 5 : 3);

        for (Particle& c : particles_) {
            c.vy += 420.0 * dt;                          // гравітація
            c.vx += std::sin(now / 260.0 + c.rot) * 40.0 * dt; // легке погойдування
            c.x += c.vx * dt;
            c.y += c.vy * dt;
            c.rot += c.vrot * dt;
        }
        for (std::size_t i = 0; i < particles_.size();) {
            if (particles_[i].y > height() + 30) {
                particles_[i] = particles_.back();
                particles_.pop_back();
            } else {
                ++i;
            }
        }
        update();
        if (now > 1500 && particles_.empty())
            timer_.stop();
    }

    int intensity_;
    QTimer timer_;
    QElapsedTimer clock_;
    qint64 last_ = 0;
    std::vector<Particle> particles_;
};

QLabel *makeLabel(const QString& text, const char *objectName, QWidget *parent = nullptr)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QLatin1String(objectName));
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    return label;
}

} // namespace

CelebrationDialog::CelebrationDialog(const CelebrationSpec& spec, QWidget *parent)
    : QDialog(parent), spec_(spec)
{
    setWindowFlag(Qt::FramelessWindowHint, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setModal(true);
    PlatformUi::applyFixedWidth(this, 400);
    PlatformUi::limitToScreenWidth(this);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *card = new QFrame();
    card->setObjectName(QStringLiteral("celebrationCard"));
    outer->addWidget(card);

    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(26, 24, 26, 22);
    lay->setSpacing(8);

    auto addRow = [&](QWidget *w) {
        lay->addWidget(w);
        rows_.push_back(w);
    };

    if (!spec_.icon.isEmpty())
        addRow(makeLabel(spec_.icon, "celebIcon"));
    addRow(makeLabel(spec_.headline, "celebHeadline"));
    if (!spec_.subtitle.isEmpty())
        addRow(makeLabel(spec_.subtitle, "celebSub"));

    if (spec_.xp > 0) {
        xpLabel_ = makeLabel(Loc::tr("celeb.xp").arg(0), "celebXp");
        addRow(xpLabel_);
    }
    if (spec_.coins > 0)
        addRow(makeLabel(Loc::tr("celeb.coins").arg(spec_.coins), "celebCoins"));

    if (spec_.streak >= 0) {
        auto *streakRow = new QWidget();
        auto *h = new QHBoxLayout(streakRow);
        h->setContentsMargins(0, 4, 0, 0);
        h->setSpacing(8);
        auto *flame = new FlameWidget(34);
        flame->setSkin(spec_.flameSkin);
        auto *text = new QLabel(Loc::tr("celeb.streak").arg(Loc::plural("streak.days", spec_.streak)));
        text->setObjectName(QStringLiteral("celebStreak"));
        h->addStretch();
        h->addWidget(flame);
        h->addWidget(text);
        h->addStretch();
        addRow(streakRow);
    }

    for (const QString& line : spec_.lines)
        if (!line.isEmpty())
            addRow(makeLabel(line, "celebLine"));

    lay->addSpacing(6);
    auto *button = new QPushButton(spec_.buttonText.isEmpty() ? Loc::tr("celeb.awesome") : spec_.buttonText);
    button->setObjectName(QStringLiteral("doneBtn"));
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(44);
    button->setDefault(true);
    addRow(button);
    connect(button, &QPushButton::clicked, this, &QDialog::accept);

    // Усі рядки спершу прозорі — з'являються по черзі в showEvent.
    for (QWidget *w : rows_) {
        auto *fx = new QGraphicsOpacityEffect(w);
        fx->setOpacity(0.0);
        w->setGraphicsEffect(fx);
    }

    adjustSize();

    if (spec_.confetti > 0) {
        confetti_ = new ConfettiWidget(this, spec_.confetti);
        confetti_->setGeometry(rect());
    }
}

void CelebrationDialog::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    if (confetti_)
        confetti_->setGeometry(rect());
}

void CelebrationDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    if (started_)
        return;
    started_ = true;

    // Центруємо над вікном-власником.
    if (QWidget *p = parentWidget()) {
        const QPoint center = p->mapToGlobal(p->rect().center());
        move(center - QPoint(width() / 2, height() / 2));
    }

    if (!spec_.sound.isEmpty())
        SoundManager::instance().play(spec_.sound);

    // Плавна поява всього вікна.
    setWindowOpacity(0.0);
    auto *fade = new QPropertyAnimation(this, "windowOpacity", this);
    fade->setDuration(220);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->start(QAbstractAnimation::DeleteWhenStopped);

    // Рядки з'являються по черзі.
    int delay = 120;
    for (QWidget *w : rows_) {
        auto *fx = qobject_cast<QGraphicsOpacityEffect *>(w->graphicsEffect());
        if (!fx)
            continue;
        auto *a = new QPropertyAnimation(fx, "opacity", this);
        a->setDuration(320);
        a->setStartValue(0.0);
        a->setEndValue(1.0);
        QTimer::singleShot(delay, a, [a] { a->start(QAbstractAnimation::DeleteWhenStopped); });
        delay += 140;
    }

    // Анімація XP: лічильник від 0 до N.
    if (xpLabel_) {
        auto *count = new QVariantAnimation(this);
        count->setDuration(1000);
        count->setStartValue(0);
        count->setEndValue(spec_.xp);
        count->setEasingCurve(QEasingCurve::OutCubic);
        connect(count, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            xpLabel_->setText(Loc::tr("celeb.xp").arg(v.toInt()));
        });
        QTimer::singleShot(450, count, [count] { count->start(QAbstractAnimation::DeleteWhenStopped); });
    }

    if (confetti_) {
        confetti_->raise();
        static_cast<ConfettiWidget *>(confetti_)->start();
    }
}
