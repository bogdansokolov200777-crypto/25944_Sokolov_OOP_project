#include "CheckoutService.h"
#include "MainWindow.h"
#include "SqlStore.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QMessageBox>
#include <QStringList>
#include <exception>
#include <iostream>
#include <string_view>

namespace {

const char* paymentName(PaymentType type) {
    return type == PaymentType::Cash ? "Наличные" : "Карта";
}

void printReceipts(const SqlStore& store) {
    const auto receipts = store.loadReceipts();
    if (receipts.empty()) {
        std::cout << "Чеков пока нет\n";
    }
    for (const auto& receipt : receipts) {
        std::cout << "Чек №" << receipt.id << " — " << receipt.createdAt
                  << " — " << receipt.totalKop << " коп. — " << paymentName(receipt.paymentType) << '\n';
    }
}

int printReceipt(const SqlStore& store, const QString& number) {
    bool valid = false;
    const auto id = number.toLongLong(&valid);
    if (!valid || id <= 0) {
        std::cerr << "Укажи номер чека: --receipt 1\n";
        return 1;
    }
    const auto saved = store.loadReceipt(id);
    if (!saved) {
        std::cerr << "Чек №" << id << " не найден\n";
        return 1;
    }

    const auto& receipt = saved->receipt;
    std::cout << "Чек №" << saved->id << " — " << saved->createdAt << '\n';
    for (const auto& item : receipt.price.lines) {
        std::cout << item.productCode << " — " << item.productName << ": "
                  << item.quantity << " шт. × " << item.unitPriceKop << " коп., "
                  << "скидка " << item.discountKop << " коп., итог " << item.totalKop << " коп.\n";
    }
    std::cout << "До скидок: " << receipt.price.subtotalKop << " коп.\n"
              << "Скидка на корзину: " << receipt.price.basketDiscountKop << " коп.\n"
              << "Итог: " << receipt.price.totalKop << " коп. — " << paymentName(receipt.paymentType) << '\n';
    if (receipt.paymentType == PaymentType::Cash) {
        std::cout << "Внесено: " << receipt.payment.givenCash << " коп.\n"
                  << "Сдача: " << receipt.payment.sdachaCash << " коп.\n";
    }
    return 0;
}

int demoSale(SqlStore& store, const std::vector<Product>& catalog) {
    const int milkId = 17;
    const int yogurtId = 18;

    Cart cart;
    cart.addItem(milkId, 2);
    cart.addItem(yogurtId, 1);

    const CheckoutService checkout(
        ProductDiscount(milkId, 10),
        CategoryDiscount(4, 15),
        BasketThresholdDiscount(150000, 5));
    const auto receipt = checkout.checkout(cart, catalog, CashPayment(35000));
    if (!receipt) {
        std::cerr << "Покупка не оформлена: не хватает товара или денег.\n";
        return 1;
    }

    const auto receiptId = store.saveReceipt(*receipt);
    std::cout << "Чек №" << receiptId << " сохранён\n"
              << "Итог: " << receipt->price.totalKop << " коп.\n"
              << "Сдача: " << receipt->payment.sdachaCash << " коп.\n";

    for (const auto& product : store.loadCatalog()) {
        if (product.id == milkId || product.id == yogurtId) {
            std::cout << product.name << " — осталось " << product.stock << " шт.\n";
        }
    }
    return 0;
}

int runConsole(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);

    try {
        SqlStore store(QStringLiteral("store.db"));
        const auto args = app.arguments();
        if (args.contains(QStringLiteral("--receipts"))) {
            printReceipts(store);
            return 0;
        }
        const auto receiptArg = args.indexOf(QStringLiteral("--receipt"));
        if (receiptArg >= 0) {
            return printReceipt(store, args.value(receiptArg + 1));
        }

        const auto catalog = store.loadCatalog();

        std::cout << "Товаров в каталоге: " << catalog.size() << '\n';

        if (!catalog.empty()) {
            const auto& first = catalog.front();
            std::cout << first.code << " — " << first.name << '\n';
        }

        if (args.contains(QStringLiteral("--demo-sale"))) {
            return demoSale(store, catalog);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}

}

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--catalog" || arg == "--demo-sale" || arg == "--receipts" || arg == "--receipt") {
            return runConsole(argc, argv);
        }
    }

    QApplication app(argc, argv);
    const auto databasePath = QStringLiteral("store.db");
    try {
        if (!QFileInfo::exists(databasePath)) {
            QMessageBox::critical(nullptr, "Касса", "Откройте программу из папки с базой store.db.");
            return 1;
        }
        SqlStore store(databasePath);
        MainWindow window(store);
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Ошибка кассы", QString::fromUtf8(error.what()));
        return 1;
    }
}
