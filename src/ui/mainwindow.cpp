#include "MainWindow.h"

#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTableWidget>
#include <QTextEdit>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <exception>
#include <memory>

namespace {

QString money(std::int64_t kop) {
    return QStringLiteral("%1,%2 ₽").arg(kop / 100).arg(kop % 100, 2, 10, QLatin1Char('0'));
}

QString paymentName(PaymentType type) {
    return type == PaymentType::Cash ? QStringLiteral("Наличные") : QStringLiteral("Карта");
}

QString receiptDate(const std::string& value) {
    auto dateText = QString::fromStdString(value);
    dateText.replace(' ', 'T');
    const auto date = QDateTime::fromString(dateText + 'Z', Qt::ISODate);
    return date.isValid() ? date.toLocalTime().toString("dd.MM.yyyy HH:mm")
                          : QString::fromStdString(value);
}

void setRow(QTableWidget* table, int row, const QStringList& values) {
    for (int column = 0; column < values.size(); ++column) {
        table->setItem(row, column, new QTableWidgetItem(values[column]));
    }
}

QTableWidget* makeTable(const char* name, const QStringList& headers, int textColumn) {
    auto* table = new QTableWidget;
    table->setObjectName(name);
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(34);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(textColumn, QHeaderView::Stretch);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->setShowGrid(false);
    return table;
}

QPushButton* addButton(QHBoxLayout& row, const QString& text, const char* name, int stretch = 0) {
    auto* button = new QPushButton(text);
    button->setObjectName(name);
    row.addWidget(button, stretch);
    return button;
}

std::unique_ptr<PaymentMethod> choosePayment(QWidget* parent, std::int64_t total) {
    QDialog dialog(parent);
    dialog.setObjectName("paymentDialog");
    dialog.setWindowTitle("Оплата покупки");
    dialog.setMinimumWidth(360);
    QFormLayout layout(&dialog);

    QComboBox method;
    method.addItems({"Наличные", "Карта (имитация)"});
    QDoubleSpinBox amount;
    amount.setObjectName("paymentAmount");
    amount.setDecimals(2);
    amount.setRange(0, 1000000000);
    amount.setSuffix(" ₽");
    amount.setValue(static_cast<double>(total) / 100);
    QLabel amountLabel("Внесено наличными");
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons.setObjectName("paymentButtons");
    buttons.button(QDialogButtonBox::Ok)->setText("Подтвердить");
    buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");

    layout.addRow("К оплате", new QLabel(money(total)));
    layout.addRow("Способ оплаты", &method);
    layout.addRow(&amountLabel, &amount);
    layout.addRow(&buttons);
    QObject::connect(&method, &QComboBox::currentIndexChanged, &dialog, [&](int index) {
        amountLabel.setText(index == 0 ? "Внесено наличными" : "Баланс карты");
    });
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return nullptr;
    }
    const auto kop = std::llround(amount.value() * 100);
    if (method.currentIndex() == 0) {
        return std::make_unique<CashPayment>(kop);
    }
    return std::make_unique<CardPayment>(kop);
}

void showReceipt(QWidget* parent, const SavedReceipt& saved) {
    QDialog dialog(parent);
    dialog.setObjectName("receiptDialog");
    dialog.setWindowTitle(QStringLiteral("Чек №%1").arg(saved.id));
    dialog.resize(540, 410);
    QVBoxLayout layout(&dialog);
    QTextEdit text;
    text.setObjectName("receiptText");
    text.setReadOnly(true);

    const auto& receipt = saved.receipt;
    QString content = QStringLiteral("Чек №%1 · %2\n\n").arg(saved.id).arg(receiptDate(saved.createdAt));
    for (const auto& item : receipt.price.lines) {
        content += QStringLiteral("%1  %2\n%3 шт. × %4 = %5")
            .arg(QString::fromStdString(item.productCode), QString::fromStdString(item.productName))
            .arg(item.quantity).arg(money(item.unitPriceKop), money(item.totalKop));
        if (item.discountKop > 0) {
            content += QStringLiteral("  (скидка %1)").arg(money(item.discountKop));
        }
        content += "\n\n";
    }
    content += QStringLiteral("До скидок: %1\nСкидки на товары: %2\nСкидка на корзину: %3\n"
                              "Итого: %4\nОплата: %5\n")
        .arg(money(receipt.price.subtotalKop), money(receipt.price.lineDiscountKop),
            money(receipt.price.basketDiscountKop), money(receipt.price.totalKop),
            paymentName(receipt.paymentType));
    if (receipt.paymentType == PaymentType::Cash) {
        content += QStringLiteral("Внесено: %1\nСдача: %2")
            .arg(money(receipt.payment.givenCash), money(receipt.payment.sdachaCash));
    }
    text.setPlainText(content);

    QDialogButtonBox buttons(QDialogButtonBox::Close);
    buttons.button(QDialogButtonBox::Close)->setText("Закрыть");
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout.addWidget(&text);
    layout.addWidget(&buttons);
    dialog.exec();
}

}

MainWindow::MainWindow(SqlStore& store)
    : store(store) {
    setWindowTitle("Касса магазина");
    resize(1040, 610);
    setMinimumSize(780, 480);

    auto* central = new QWidget;
    setCentralWidget(central);
    auto* layout = new QVBoxLayout(central);
    auto* header = new QHBoxLayout;
    header->addWidget(new QLabel("<b>Касса магазина</b>"));
    header->addStretch();
    auto* history = addButton(*header, "История чеков", "receiptHistory");
    layout->addLayout(header);

    auto* rules = new QLabel(QStringLiteral(
        "<b>Действующие скидки</b><br>"
        "Молоко: %1% · Хлеб и выпечка: %2% · Корзина: %3% от %4 после скидок на товары")
        .arg(milkPercent).arg(bakeryPercent).arg(basketPercent).arg(money(basketThresholdKop)));
    rules->setObjectName("discountRules");
    rules->setWordWrap(true);
    layout->addWidget(rules);

    auto* columns = new QHBoxLayout;
    auto* left = new QVBoxLayout;
    auto* right = new QVBoxLayout;
    columns->addLayout(left, 6);
    columns->addLayout(right, 5);
    layout->addLayout(columns, 1);

    left->addWidget(new QLabel("<b>Каталог</b>"));
    search = new QLineEdit;
    search->setObjectName("catalogSearch");
    search->setPlaceholderText("Поиск по названию или коду");
    left->addWidget(search);
    catalogTable = makeTable("catalogTable", {"Код", "Товар", "Цена", "Остаток", "Скидка"}, 1);
    left->addWidget(catalogTable, 1);

    auto* addRow = new QHBoxLayout;
    addQuantity = new QSpinBox;
    addQuantity->setObjectName("addQuantity");
    addQuantity->setRange(1, 9999);
    addRow->addWidget(new QLabel("Количество"));
    addRow->addWidget(addQuantity);
    auto* add = addButton(*addRow, "Добавить", "addProduct", 1);
    left->addLayout(addRow);

    right->addWidget(new QLabel("<b>Корзина</b>"));
    cartTable = makeTable("cartTable", {"Товар", "Кол-во", "Скидка", "Сумма"}, 0);
    right->addWidget(cartTable, 1);

    auto* actions = new QHBoxLayout;
    auto* change = addButton(*actions, "Изменить количество", "changeQuantity");
    auto* remove = addButton(*actions, "Удалить", "removeProduct");
    right->addLayout(actions);

    discountSummary = new QLabel;
    discountSummary->setWordWrap(true);
    right->addWidget(discountSummary);
    auto* totals = new QFormLayout;
    totalLabel = new QLabel;
    totalLabel->setObjectName("cartTotal");
    totals->addRow("К оплате", totalLabel);
    right->addLayout(totals);

    auto* payRow = new QHBoxLayout;
    clearButton = addButton(*payRow, "Очистить корзину", "clearCart");
    payButton = addButton(*payRow, "Оплатить", "payButton", 1);
    right->addLayout(payRow);

    setStyleSheet(R"(
        QPushButton, QLineEdit, QComboBox, QAbstractSpinBox {
            background: palette(base); color: palette(text); border: 1px solid palette(mid);
            border-radius: 0; padding: 5px;
        }
        QPushButton:hover { background: palette(alternate-base); }
        QPushButton:disabled { color: palette(mid); }
        QTableWidget, QTextEdit { border: 1px solid palette(mid); border-radius: 0; }
        QLabel#cartTotal { font-size: 19px; font-weight: bold; }
    )");

    connect(search, &QLineEdit::textChanged, this, &MainWindow::filterCatalog);
    connect(add, &QPushButton::clicked, this, &MainWindow::addProduct);
    connect(catalogTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::addProduct);
    connect(change, &QPushButton::clicked, this, &MainWindow::changeQuantity);
    connect(cartTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::changeQuantity);
    connect(remove, &QPushButton::clicked, this, &MainWindow::removeProduct);
    connect(clearButton, &QPushButton::clicked, this, [this] {
        cart = Cart{};
        refreshCart();
    });
    connect(payButton, &QPushButton::clicked, this, &MainWindow::pay);
    connect(history, &QPushButton::clicked, this, &MainWindow::showHistory);
    statusBar()->setSizeGripEnabled(false);

    reloadCatalog();
    refreshCart();
}

void MainWindow::reloadCatalog() {
    catalog = store.loadCatalog();
    catalogTable->setRowCount(static_cast<int>(catalog.size()));
    for (int row = 0; row < catalogTable->rowCount(); ++row) {
        const auto& product = catalog[row];
        const int percent = std::max(product.id == milkId ? milkPercent : 0,
            product.category_id == bakeryId ? bakeryPercent : 0);
        const auto discount = percent > 0 ? QStringLiteral("%1%").arg(percent) : QStringLiteral("—");
        setRow(catalogTable, row, {QString::fromStdString(product.code),
            QString::fromStdString(product.name), money(product.priceKop), QString::number(product.stock), discount});
    }
    filterCatalog();
}

void MainWindow::filterCatalog() {
    const auto filter = search->text().trimmed();
    for (int row = 0; row < catalogTable->rowCount(); ++row) {
        const auto& product = catalog[row];
        const bool matches = QString::fromStdString(product.code).contains(filter, Qt::CaseInsensitive)
            || QString::fromStdString(product.name).contains(filter, Qt::CaseInsensitive);
        catalogTable->setRowHidden(row, !matches);
    }
}

void MainWindow::refreshCart() {
    const auto price = calculatePrice(cart, catalog, productDiscount, categoryDiscount, basketDiscount);
    cartTable->setRowCount(static_cast<int>(price.lines.size()));
    for (int row = 0; row < cartTable->rowCount(); ++row) {
        const auto& item = price.lines[row];
        setRow(cartTable, row, {QString::fromStdString(item.productName), QString::number(item.quantity),
            money(item.discountKop), money(item.totalKop)});
    }
    discountSummary->setText(QStringLiteral("До скидок: %1\nСкидки на товары: %2 · На корзину: %3")
        .arg(money(price.subtotalKop), money(price.lineDiscountKop), money(price.basketDiscountKop)));
    totalLabel->setText(money(price.totalKop));
    payButton->setEnabled(!price.lines.empty());
    clearButton->setEnabled(!price.lines.empty());
}

void MainWindow::addProduct() {
    const int row = catalogTable->currentRow();
    if (row < 0 || catalogTable->isRowHidden(row)) {
        statusBar()->showMessage("Выберите товар в каталоге", 5000);
        return;
    }
    const auto& product = catalog[row];
    int available = product.stock;
    for (const auto& item : cart.items()) {
        if (item.ProductId == product.id) {
            available -= item.quantity;
            break;
        }
    }
    if (addQuantity->value() > available) {
        statusBar()->showMessage("На складе нет нужного количества", 5000);
        return;
    }
    cart.addItem(product.id, addQuantity->value());
    refreshCart();
    addQuantity->setValue(1);
}

void MainWindow::changeQuantity() {
    const int row = cartTable->currentRow();
    if (row < 0) {
        statusBar()->showMessage("Выберите товар в корзине", 5000);
        return;
    }
    const auto item = cart.items()[row];
    const auto product = std::find_if(catalog.begin(), catalog.end(), [&](const Product& candidate) {
        return candidate.id == item.ProductId;
    });
    if (product == catalog.end() || product->stock == 0) {
        statusBar()->showMessage("Товара больше нет в наличии", 5000);
        return;
    }
    bool accepted = false;
    const int quantity = QInputDialog::getInt(this, "Количество", "Сколько единиц товара?",
        std::min(item.quantity, product->stock), 1, product->stock, 1, &accepted);
    if (accepted) {
        cart.setQuantity(item.ProductId, quantity);
        refreshCart();
    }
}

void MainWindow::removeProduct() {
    const int row = cartTable->currentRow();
    if (row < 0) {
        statusBar()->showMessage("Выберите товар в корзине", 5000);
        return;
    }
    cart.removeItem(cart.items()[row].ProductId);
    refreshCart();
}

void MainWindow::pay() {
    std::int64_t receiptId = 0;
    try {
        reloadCatalog();
        refreshCart();
        const auto price = calculatePrice(cart, catalog, productDiscount, categoryDiscount, basketDiscount);
        const auto payment = choosePayment(this, price.totalKop);
        if (!payment) {
            return;
        }

        const auto receipt = checkout.checkout(cart, catalog, *payment);
        if (!receipt) {
            statusBar()->showMessage("Покупка не оформлена: проверьте остатки и сумму оплаты", 7000);
            return;
        }
        receiptId = store.saveReceipt(*receipt);
        cart = Cart{};
        refreshCart();
        reloadCatalog();

        statusBar()->showMessage(QStringLiteral("Чек №%1 сохранён").arg(receiptId), 5000);
        if (const auto saved = store.loadReceipt(receiptId)) {
            showReceipt(this, *saved);
        }
    } catch (const std::exception& error) {
        const auto message = QString::fromUtf8(error.what());
        statusBar()->showMessage(receiptId > 0
            ? QStringLiteral("Чек №%1 сохранён. %2").arg(receiptId).arg(message)
            : message, 8000);
    }
}

void MainWindow::showHistory() {
    try {
        const auto receipts = store.loadReceipts();
        if (receipts.empty()) {
            statusBar()->showMessage("Чеков пока нет", 5000);
            return;
        }

        QStringList rows;
        for (const auto& receipt : receipts) {
            rows << QStringLiteral("№%1 — %2 — %3 — %4").arg(receipt.id)
                .arg(receiptDate(receipt.createdAt), money(receipt.totalKop), paymentName(receipt.paymentType));
        }
        QInputDialog history(this);
        history.setObjectName("historyDialog");
        history.setWindowTitle("История чеков");
        history.setLabelText("Выберите чек");
        history.setOption(QInputDialog::UseListViewForComboBoxItems);
        history.setComboBoxItems(rows);
        history.setOkButtonText("Открыть чек");
        history.setCancelButtonText("Закрыть");
        if (history.exec() == QDialog::Accepted) {
            const auto row = rows.indexOf(history.textValue());
            if (row >= 0) {
                if (const auto saved = store.loadReceipt(receipts[row].id)) {
                    showReceipt(this, *saved);
                }
            }
        }
    } catch (const std::exception& error) {
        statusBar()->showMessage(QString::fromUtf8(error.what()), 8000);
    }
}
