#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <QString>
#include <QSqlDatabase>
#include "Product.h"
#include "Receipt.h"

struct ReceiptSummary {
    std::int64_t id;
    std::string createdAt;
    std::int64_t totalKop;
    PaymentType paymentType;
};

struct SavedReceipt {
    std::int64_t id;
    std::string createdAt;
    Receipt receipt;
};

/// \brief Читает каталог и хранит историю продаж в SQLite.
class SqlStore{ 
QSqlDatabase db;
public:
    /// \brief Открывает базу SQLite по указанному пути.
    explicit SqlStore(const QString& databasePath);
    /// \brief Загружает товары с актуальными остатками.
    std::vector<Product> loadCatalog() const;
    /// \brief Сохраняет чек и списывает остатки в одной транзакции.
    /// \param receipt Оплаченный чек с позициями покупки.
    /// \return Номер сохранённого чека.
    std::int64_t saveReceipt(const Receipt& receipt);
    /// \brief Возвращает список чеков, начиная с последнего.
    std::vector<ReceiptSummary> loadReceipts() const;
    /// \brief Загружает чек с позициями по его номеру.
    std::optional<SavedReceipt> loadReceipt(std::int64_t id) const;
};

