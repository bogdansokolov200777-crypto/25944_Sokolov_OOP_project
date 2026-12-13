#pragma once
#include <cstdint>
#include "Product.h"

/// \brief Общее правило расчёта скидки на одну позицию.
class DiscountStrategy {
public:
    /// \brief Возвращает скидку на указанное количество товара в копейках.
    virtual std::int64_t calculateDiscount(const Product& product, int quantity) const = 0;
    virtual ~DiscountStrategy() = default;
};

/// \brief Применяет процентную скидку к конкретному товару.
class ProductDiscount : public DiscountStrategy {
public:
    ProductDiscount(std::int64_t productId, int percent);
    std::int64_t calculateDiscount(const Product& product, int quantity) const override;

private:
    std::int64_t productId;
    int percent;
};

/// \brief Применяет процентную скидку к товарам выбранной категории.
class CategoryDiscount : public DiscountStrategy {
public:
    CategoryDiscount(std::int64_t categoryId, int percent);
    std::int64_t calculateDiscount(const Product& product, int quantity) const override;

private:
    std::int64_t categoryId;
    int percent;
};

/// \brief Даёт скидку на корзину при достижении заданной суммы.
class BasketThresholdDiscount {
public:
    BasketThresholdDiscount(std::int64_t thresholdKop, int percent);
    /// \brief Проверяет порог по сумме после скидок на позиции.
    std::int64_t calculateDiscount(std::int64_t subtotalAfterLineDiscounts) const;

private:
    std::int64_t thresholdKop;
    int percent;
};
