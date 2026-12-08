#pragma once

#include "ShopCatalog.h"

#include <QDialog>

// Підтвердження покупки. Купівля ніколи не відбувається миттєво: показуємо назву,
// ціну, поточний баланс і питання; «Purchase» вимагає окремого натискання.
class PurchaseConfirmDialog : public QDialog {
    Q_OBJECT
public:
    PurchaseConfirmDialog(const ShopItem& item, int balance, QWidget *parent = nullptr);
};
