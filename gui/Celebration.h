#pragma once

#include <QDialog>
#include <QString>
#include <QStringList>

// Опис святкового вікна. Одне вікно обслуговує: «✅ QUEST COMPLETED», «⭐ LEVEL UP»,
// «🛒 PURCHASE COMPLETE» та «🎁 DAILY REWARD».
struct CelebrationSpec {
    QString headline;            // великий заголовок
    QString icon;                // велика емодзі над заголовком
    QString subtitle;            // назва квесту / предмета / «Day 3 of 7»
    int xp = 0;                  // > 0: анімований лічильник «+N XP»
    int coins = 0;               // > 0: рядок «+N 🪙»
    int streak = -1;             // >= 0: рядок зі стріком і полум'ям
    QString flameSkin;           // скін полум'я для рядка стріку
    QStringList lines;           // додаткові рядки (пояснення ШІ, бонуси, баланс)
    int confetti = 1;            // 0 — без конфеті, 1 — звичайне, 2 — сильне (LEVEL UP)
    QString sound;               // "quest" / "levelup" / "purchase" / "daily" / ""
    QString buttonText;          // порожньо — стандартне «AWESOME!» поточною мовою
};

class CelebrationDialog : public QDialog {
    Q_OBJECT
public:
    explicit CelebrationDialog(const CelebrationSpec& spec, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    CelebrationSpec spec_;
    QWidget *confetti_ = nullptr;
    class QLabel *xpLabel_ = nullptr;
    QList<QWidget *> rows_; // рядки, що плавно з'являються по черзі
    bool started_ = false;
};
