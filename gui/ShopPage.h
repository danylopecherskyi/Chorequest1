#pragma once

#include "ShopCatalog.h"

#include <QString>
#include <QWidget>

class AppSession;
class QLabel;
class QPushButton;
class QVBoxLayout;

// Вкладка «Shop»: магазин косметики та інвентар (перемикач угорі).
class ShopPage : public QWidget {
    Q_OBJECT
public:
    explicit ShopPage(AppSession *session, QWidget *parent = nullptr);

private:
    void refresh();
    QWidget *makePreview(const ShopItem& item) const;
    QWidget *makeItemRow(const ShopItem& item, bool inventoryMode);

    void buy(const QString& itemId);

    AppSession *session_ = nullptr;
    bool inventoryMode_ = false;
    QLabel *wallet_ = nullptr;
    QLabel *summary_ = nullptr;
    QPushButton *shopTab_ = nullptr;
    QPushButton *inventoryTab_ = nullptr;
    QVBoxLayout *content_ = nullptr;
};
