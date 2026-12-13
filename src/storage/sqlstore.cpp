#include "SqlStore.h"

#include <QSqlError>
#include <QSqlQuery>
#include <stdexcept>
#include <QVariant>

namespace {

void checkQuery(bool success, const QSqlQuery& query) {
    if (!success) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }
}

qlonglong insertReceipt(const QSqlDatabase& db, const Receipt& receipt) {
    QSqlQuery receiptQuery(db);
    checkQuery(receiptQuery.prepare(
        "INSERT INTO receipts (subtotal_kop, line_discount_kop, basket_discount_kop, "
        "total_kop, payment_type, given_cash_kop, change_kop) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)"), receiptQuery);
    receiptQuery.addBindValue(static_cast<qlonglong>(receipt.price.subtotalKop));
    receiptQuery.addBindValue(static_cast<qlonglong>(receipt.price.lineDiscountKop));
    receiptQuery.addBindValue(static_cast<qlonglong>(receipt.price.basketDiscountKop));
    receiptQuery.addBindValue(static_cast<qlonglong>(receipt.price.totalKop));
    receiptQuery.addBindValue(receipt.paymentType == PaymentType::Cash
        ? QStringLiteral("cash") : QStringLiteral("card"));
    receiptQuery.addBindValue(static_cast<qlonglong>(receipt.payment.givenCash));
    receiptQuery.addBindValue(static_cast<qlonglong>(receipt.payment.sdachaCash));
    checkQuery(receiptQuery.exec(), receiptQuery);

    const qlonglong receiptId = receiptQuery.lastInsertId().toLongLong();
    if (receiptId <= 0) {
        throw std::runtime_error("Не удалось получить номер чека");
    }
    return receiptId;
}

PaymentType readPaymentType(const QVariant& value) {
    return value.toString() == QStringLiteral("cash") ? PaymentType::Cash : PaymentType::Card;
}

}

SqlStore::SqlStore(const QString& databasePath) {
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(databasePath);

    if (!db.open()) {
        throw std::runtime_error(
            "Не удалось открыть базу: " + db.lastError().text().toStdString());
    }

    QSqlQuery query(db);
    if (!query.exec("PRAGMA foreign_keys = ON")) {
        throw std::runtime_error(
            "Не удалось включить проверку связей: " + query.lastError().text().toStdString());
    }
}
std::vector<Product> SqlStore::loadCatalog() const {
    std::vector<Product> catalog;
    QSqlQuery query(db);
    checkQuery(query.exec("SELECT id, code, name, category_id, price_kop, stock "
                          "FROM products ORDER BY id"), query);
    while (query.next()){
        Product product;
            product.id = query.value(0).toLongLong();
            product.code = query.value(1).toString().toStdString();
            product.name = query.value(2).toString().toStdString();
            product.category_id = query.value(3).toLongLong();
            product.priceKop = query.value(4).toLongLong();
            product.stock = query.value(5).toInt();
            catalog.push_back(product);
        }
        return catalog;
    }
std::int64_t SqlStore::saveReceipt(const Receipt& receipt) {
    if (!receipt.payment.success || receipt.price.lines.empty()) {
        throw std::invalid_argument("Для сохранения нужен оплаченный чек с товарами");
    }
    if (!db.transaction()) {
        throw std::runtime_error(db.lastError().text().toStdString());
    }

    try {
        const auto receiptId = insertReceipt(db, receipt);

        QSqlQuery itemQuery(db);
        checkQuery(itemQuery.prepare(
            "INSERT INTO receipt_items (receipt_id, product_id, product_code, product_name, "
            "quantity, unit_price_kop, discount_kop, total_kop) VALUES (?, ?, ?, ?, ?, ?, ?, ?)"),
            itemQuery);

        QSqlQuery stockQuery(db);
        checkQuery(stockQuery.prepare(
            "UPDATE products SET stock = stock - :quantity "
            "WHERE id = :product_id AND stock >= :quantity"), stockQuery);

        for (const auto& item : receipt.price.lines) {
            const auto productId = static_cast<qlonglong>(item.productId);
            itemQuery.bindValue(0, receiptId);
            itemQuery.bindValue(1, productId);
            itemQuery.bindValue(2, QString::fromStdString(item.productCode));
            itemQuery.bindValue(3, QString::fromStdString(item.productName));
            itemQuery.bindValue(4, item.quantity);
            itemQuery.bindValue(5, static_cast<qlonglong>(item.unitPriceKop));
            itemQuery.bindValue(6, static_cast<qlonglong>(item.discountKop));
            itemQuery.bindValue(7, static_cast<qlonglong>(item.totalKop));
            checkQuery(itemQuery.exec(), itemQuery);

            stockQuery.bindValue(":quantity", item.quantity);
            stockQuery.bindValue(":product_id", productId);
            checkQuery(stockQuery.exec(), stockQuery);
            if (stockQuery.numRowsAffected() != 1) {
                throw std::runtime_error("Недостаточно товара: " + item.productName);
            }
        }

        if (!db.commit()) {
            throw std::runtime_error(db.lastError().text().toStdString());
        }
        return receiptId;
    } catch (...) {
        db.rollback();
        throw;
    }
}

std::vector<ReceiptSummary> SqlStore::loadReceipts() const {
    QSqlQuery query(db);
    checkQuery(query.exec(
        "SELECT id, created_at, total_kop, payment_type FROM receipts ORDER BY id DESC"), query);

    std::vector<ReceiptSummary> receipts;
    while (query.next()) {
        receipts.push_back({
            query.value(0).toLongLong(), query.value(1).toString().toStdString(),
            query.value(2).toLongLong(), readPaymentType(query.value(3))
        });
    }
    checkQuery(!query.lastError().isValid(), query);
    return receipts;
}

std::optional<SavedReceipt> SqlStore::loadReceipt(std::int64_t id) const {
    QSqlQuery query(db);
    checkQuery(query.prepare(
        "SELECT created_at, subtotal_kop, line_discount_kop, basket_discount_kop, total_kop, "
        "payment_type, given_cash_kop, change_kop FROM receipts WHERE id = ?"), query);
    query.addBindValue(static_cast<qlonglong>(id));
    checkQuery(query.exec(), query);
    if (!query.next()) {
        checkQuery(!query.lastError().isValid(), query);
        return std::nullopt;
    }

    SavedReceipt saved{};
    saved.id = id;
    saved.createdAt = query.value(0).toString().toStdString();
    auto& receipt = saved.receipt;
    receipt.price.subtotalKop = query.value(1).toLongLong();
    receipt.price.lineDiscountKop = query.value(2).toLongLong();
    receipt.price.basketDiscountKop = query.value(3).toLongLong();
    receipt.price.totalKop = query.value(4).toLongLong();
    receipt.paymentType = readPaymentType(query.value(5));
    receipt.payment = {true, query.value(6).toLongLong(), query.value(7).toLongLong()};
    query.finish();

    checkQuery(query.prepare(
        "SELECT product_id, quantity, unit_price_kop, discount_kop, total_kop, product_code, "
        "product_name FROM receipt_items WHERE receipt_id = ? ORDER BY product_id"), query);
    query.addBindValue(static_cast<qlonglong>(id));
    checkQuery(query.exec(), query);
    while (query.next()) {
        receipt.price.lines.push_back({
            query.value(0).toLongLong(), query.value(1).toInt(), query.value(2).toLongLong(),
            query.value(3).toLongLong(), query.value(4).toLongLong(),
            query.value(5).toString().toStdString(), query.value(6).toString().toStdString()
        });
    }
    checkQuery(!query.lastError().isValid(), query);
    return saved;
}
