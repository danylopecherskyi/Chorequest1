#include "ShopDialogs.h"
#include "Localization.h"
#include "PlatformUi.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

PurchaseConfirmDialog::PurchaseConfirmDialog(const ShopItem& item, int balance, QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("confirmDialog"));
    setWindowTitle(Loc::tr("confirm.title"));
    setModal(true);
    PlatformUi::applyFixedWidth(this, 380); // Android: ширину задає екран, а не 380 px
    PlatformUi::limitToScreenWidth(this);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 20);
    root->setSpacing(8);

    auto center = [](QLabel *l) { l->setAlignment(Qt::AlignCenter); l->setWordWrap(true); return l; };

    auto *icon = center(new QLabel(QString::fromStdString(item.icon)));
    icon->setObjectName(QStringLiteral("celebIcon"));
    auto *name = center(new QLabel(Loc::itemName(item.id)));
    name->setObjectName(QStringLiteral("confirmName"));
    auto *price = center(new QLabel(Loc::tr("confirm.price").arg(item.price)));
    price->setObjectName(QStringLiteral("confirmPrice"));
    auto *balanceLabel = center(new QLabel(Loc::tr("confirm.balance").arg(balance)));
    balanceLabel->setObjectName(QStringLiteral("confirmBalance"));
    auto *question = center(new QLabel(Loc::tr("confirm.question")));
    question->setObjectName(QStringLiteral("confirmQuestion"));

    root->addWidget(icon);
    root->addWidget(name);
    root->addWidget(price);
    root->addWidget(balanceLabel);
    root->addSpacing(6);
    root->addWidget(question);

    const bool canAfford = balance >= item.price;
    if (!canAfford) {
        auto *warning = center(new QLabel(
            Loc::tr("confirm.need").arg(item.price - balance)));
        warning->setObjectName(QStringLiteral("confirmWarning"));
        root->addWidget(warning);
    }

    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    auto *cancel = new QPushButton(Loc::tr("btn.cancelPlain"));
    cancel->setObjectName(QStringLiteral("secondaryBtn"));
    cancel->setCursor(Qt::PointingHandCursor);
    cancel->setMinimumHeight(42);
    auto *purchase = new QPushButton(Loc::tr("btn.purchase"));
    purchase->setObjectName(QStringLiteral("buyBtn"));
    purchase->setCursor(Qt::PointingHandCursor);
    purchase->setMinimumHeight(42);
    purchase->setEnabled(canAfford);
    buttons->addWidget(cancel, 1);
    buttons->addWidget(purchase, 1);
    root->addSpacing(8);
    root->addLayout(buttons);

    // Enter за замовчуванням = Cancel, щоб випадково не купити.
    purchase->setAutoDefault(false);
    cancel->setAutoDefault(true);
    cancel->setDefault(true);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(purchase, &QPushButton::clicked, this, &QDialog::accept);
}
