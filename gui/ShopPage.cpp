#include "ShopPage.h"
#include "Localization.h"
#include "AppSession.h"
#include "AvatarWidget.h"
#include "Celebration.h"
#include "FlameWidget.h"
#include "LayoutGuards.h"
#include "PlatformUi.h"
#include "ShopDialogs.h"
#include "ThemeManager.h"

#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

namespace {

void repolish(QWidget *w)
{
    w->style()->unpolish(w);
    w->style()->polish(w);
}

} // namespace

ShopPage::ShopPage(AppSession *session, QWidget *parent)
    : QWidget(parent), session_(session)
{
    setObjectName(QStringLiteral("page"));

    auto *scroll = new PageScrollArea(this); // лише вертикальна прокрутка, зсув убік = 0

    auto *inner = new QWidget();
    inner->setObjectName(QStringLiteral("pageInner"));
    auto *root = new QVBoxLayout(inner);
    root->setContentsMargins(18, 16, 18, 20);
    root->setSpacing(10);

    auto *header = new QHBoxLayout();
    auto *title = new QLabel(Loc::tr("shop.title"));
    title->setObjectName(QStringLiteral("homeTitle"));
    wallet_ = new QLabel();
    wallet_->setObjectName(QStringLiteral("walletPill"));
    header->addWidget(title, 1);
    header->addWidget(wallet_);
    root->addLayout(header);

    // Перемикач «Shop | Inventory».
    auto *tabs = new QHBoxLayout();
    tabs->setSpacing(8);
    shopTab_ = new QPushButton(Loc::tr("shop.title"));
    inventoryTab_ = new QPushButton(Loc::tr("shop.tab.inventory"));
    auto *group = new QButtonGroup(this);
    group->setExclusive(true);
    for (QPushButton *b : {shopTab_, inventoryTab_}) {
        b->setObjectName(QStringLiteral("segBtn"));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        PlatformUi::touchTarget(b);
        group->addButton(b);
        tabs->addWidget(b, 1);
    }
    shopTab_->setChecked(true);
    root->addLayout(tabs);

    summary_ = new QLabel();
    summary_->setObjectName(QStringLiteral("greeting"));
    summary_->setWordWrap(true);
    root->addWidget(summary_);

    content_ = new QVBoxLayout();
    content_->setSpacing(8);
    root->addLayout(content_);
    root->addStretch();

    scroll->setWidget(inner);
    auto *wrap = new QVBoxLayout(this);
    wrap->setContentsMargins(0, 0, 0, 0);
    wrap->addWidget(scroll);

    connect(shopTab_, &QPushButton::clicked, this, [this] { inventoryMode_ = false; refresh(); });
    connect(inventoryTab_, &QPushButton::clicked, this, [this] { inventoryMode_ = true; refresh(); });
    // Прихована сторінка оновлюється лише при показі (див. LazyRefresh), а не при кожному changed().
    auto *lazy = new LazyRefresh(this, [this] { refresh(); });
    connect(session_, &AppSession::changed, lazy, &LazyRefresh::request);

    refresh();
}

QWidget *ShopPage::makePreview(const ShopItem& item) const
{
    switch (item.category) {
    case ItemCategory::Frame: {
        auto *avatar = new AvatarWidget(56);
        avatar->setFallbackText(QString::fromStdString(session_->player().nickname()));
        avatar->setImage(session_->loadAvatar());
        avatar->setFrame(QString::fromStdString(item.id));
        return avatar;
    }
    case ItemCategory::Flame: {
        auto *flame = new FlameWidget(46);
        flame->setSkin(QString::fromStdString(item.id));
        auto *box = new QWidget();
        box->setFixedSize(56, 56);
        auto *lay = new QHBoxLayout(box);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->addWidget(flame, 0, Qt::AlignCenter);
        return box;
    }
    case ItemCategory::Theme: {
        auto *swatch = new QLabel(QString::fromStdString(item.icon));
        swatch->setFixedSize(56, 56);
        swatch->setAlignment(Qt::AlignCenter);
        const QString gradient = ThemeManager::backgroundGradient(
            QString::fromStdString(item.id), ThemeManager::instance().isDark());
        swatch->setStyleSheet(QStringLiteral("QLabel { background: %1; border-radius: 14px; font-size: 26px; }")
                                  .arg(gradient));
        return swatch;
    }
    case ItemCategory::Title:
        break;
    }
    auto *label = new QLabel(QString::fromStdString(item.icon));
    label->setObjectName(QStringLiteral("itemPreview"));
    label->setFixedSize(56, 56);
    label->setAlignment(Qt::AlignCenter);
    return label;
}

QWidget *ShopPage::makeItemRow(const ShopItem& item, bool inventoryMode)
{
    const QString id = QString::fromStdString(item.id);
    const bool owned = session_->economy().owns(item.id);
    const bool equipped = session_->economy().isEquipped(item.id);

    auto *row = new QFrame();
    row->setObjectName(QStringLiteral("shopItem"));
    auto *lay = new QHBoxLayout(row);
    lay->setContentsMargins(12, 10, 12, 10);
    lay->setSpacing(12);
    lay->addWidget(makePreview(item));

    auto *text = new QVBoxLayout();
    text->setSpacing(2);
    auto *name = new QLabel(Loc::itemName(item.id));
    name->setObjectName(QStringLiteral("itemName"));
    name->setWordWrap(true);
    allowShrink(name);
    text->addWidget(name);

    auto *button = new QPushButton();
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumWidth(92);
    PlatformUi::touchTarget(button);

    if (!inventoryMode) {
        auto *price = new QLabel(owned ? Loc::tr("shop.ownedMark")
                                       : QStringLiteral("🪙 %1").arg(item.price));
        price->setObjectName(owned ? QStringLiteral("itemState") : QStringLiteral("itemPrice"));
        price->setWordWrap(true);
        allowShrink(price);
        if (owned) price->setProperty("state", "owned");
        text->addWidget(price);
        if (owned) {
            button->setText(Loc::tr("btn.owned"));
            button->setObjectName(QStringLiteral("secondaryBtn"));
            button->setEnabled(false);
        } else {
            button->setText(Loc::tr("btn.buy"));
            button->setObjectName(QStringLiteral("buyBtn"));
            connect(button, &QPushButton::clicked, this, [this, id] { buy(id); });
        }
    } else {
        const char *state = equipped ? "equipped" : (owned ? "owned" : "locked");
        auto *label = new QLabel(equipped ? Loc::tr("inv.equipped")
                                          : owned ? Loc::tr("inv.owned")
                                                  : item.purchasable ? Loc::tr("inv.locked").arg(item.price)
                                                                     : Loc::tr("inv.levelReward"));
        label->setObjectName(QStringLiteral("itemState"));
        label->setWordWrap(true); // «🔒 Wird durch eine Level-Belohnung freigeschaltet» ≈ 257 px в один рядок
        allowShrink(label);
        label->setProperty("state", state);
        text->addWidget(label);
        if (equipped) {
            button->setText(Loc::tr("btn.unequip"));
            button->setObjectName(QStringLiteral("secondaryBtn"));
            const ItemCategory category = item.category;
            connect(button, &QPushButton::clicked, this, [this, category] { session_->unequip(category); });
        } else if (owned) {
            button->setText(Loc::tr("btn.equip"));
            button->setObjectName(QStringLiteral("buyBtn"));
            connect(button, &QPushButton::clicked, this, [this, id] { session_->equip(id); });
        } else {
            button->setText(Loc::tr("btn.locked"));
            button->setObjectName(QStringLiteral("secondaryBtn"));
            button->setEnabled(false);
        }
    }

    lay->addLayout(text, 1);
    lay->addWidget(button);
    return row;
}

void ShopPage::refresh()
{
    discardLayoutItems(content_);

    wallet_->setText(QStringLiteral("🪙 %1").arg(session_->coins()));
    shopTab_->setChecked(!inventoryMode_);
    inventoryTab_->setChecked(inventoryMode_);

    int ownedCount = 0;
    for (const ShopItem& item : ShopCatalog::all())
        if (session_->economy().owns(item.id)) ++ownedCount;
    summary_->setText(inventoryMode_
                          ? Loc::tr("shop.summary.inv")
                                .arg(ownedCount).arg(ShopCatalog::all().size())
                          : Loc::tr("shop.summary.shop"));

    // Порядок: у магазині — рамки, титули, теми, полум'я; в інвентарі — рамки, полум'я, титули, теми.
    const ItemCategory shopOrder[] = {ItemCategory::Frame, ItemCategory::Title, ItemCategory::Theme, ItemCategory::Flame};
    const ItemCategory inventoryOrder[] = {ItemCategory::Frame, ItemCategory::Flame, ItemCategory::Title, ItemCategory::Theme};
    const ItemCategory *order = inventoryMode_ ? inventoryOrder : shopOrder;

    for (int i = 0; i < 4; ++i) {
        auto *heading = new QLabel(Loc::categoryTitle(order[i], inventoryMode_));
        heading->setObjectName(QStringLiteral("categoryTitle"));
        content_->addWidget(heading);
        for (const ShopItem *item : ShopCatalog::inCategory(order[i])) {
            if (!inventoryMode_ && !item->purchasable)
                continue; // нагороди за рівні не продаються — вони лише в інвентарі
            QWidget *row = makeItemRow(*item, inventoryMode_);
            content_->addWidget(row);
            for (QLabel *label : row->findChildren<QLabel *>())
                if (label->objectName() == QLatin1String("itemState"))
                    repolish(label); // щоб підхопився стиль [state="..."]
        }
    }
}

void ShopPage::buy(const QString& itemId)
{
    const ShopItem *item = ShopCatalog::find(itemId.toStdString());
    if (!item)
        return;

    // 1) Підтвердження. Нічого не списується, поки користувач не натисне «Purchase».
    PurchaseConfirmDialog confirm(*item, session_->coins(), window());
    if (confirm.exec() != QDialog::Accepted)
        return;

    // 2) Сама купівля (перевіряє баланс ще раз).
    if (!session_->purchase(itemId)) {
        QMessageBox::warning(window(), Loc::tr("shop.failed.title"),
                             Loc::tr("shop.failed.text"));
        return;
    }

    // 3) «PURCHASE COMPLETE» зі звуком і анімацією.
    CelebrationSpec spec;
    spec.headline = Loc::tr("shop.complete");
    spec.icon = QString::fromStdString(item->icon);
    spec.subtitle = Loc::itemName(item->id);
    spec.lines << Loc::tr("shop.remaining").arg(session_->coins());
    spec.confetti = 1;
    spec.sound = QStringLiteral("purchase");
    spec.buttonText = Loc::tr("shop.nice");
    CelebrationDialog dialog(spec, window());
    dialog.exec();
}
