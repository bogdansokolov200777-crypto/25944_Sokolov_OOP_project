#include "Discount.h"

#include <stdexcept>

namespace {

void validatePercent(int percent) {
    if (percent < 0 || percent > 100) {
        throw std::invalid_argument("Процент скидки должен быть от 0 до 100");
    }
}

std::int64_t percentageDiscount(std::int64_t amount, int percent) {
    return (amount / 100) * percent + ((amount % 100) * percent + 50) / 100;
}

}

ProductDiscount::ProductDiscount(std::int64_t productId, int percent)
    : productId(productId), percent(percent) {
    validatePercent(percent);
}

std::int64_t ProductDiscount::calculateDiscount(const Product& product, int quantity) const {
    if (product.id != productId) {
        return 0;
    }
    return percentageDiscount(product.priceKop * quantity, percent);
}

CategoryDiscount::CategoryDiscount(std::int64_t categoryId, int percent)
    : categoryId(categoryId), percent(percent) {
    validatePercent(percent);
}

std::int64_t CategoryDiscount::calculateDiscount(const Product& product, int quantity) const {
    if (product.category_id != categoryId) {
        return 0;
    }
    return percentageDiscount(product.priceKop * quantity, percent);
}

BasketThresholdDiscount::BasketThresholdDiscount(std::int64_t thresholdKop, int percent)
    : thresholdKop(thresholdKop), percent(percent) {
    validatePercent(percent);
    if (thresholdKop < 0) {
        throw std::invalid_argument("Порог скидки должен быть неотрицательным");
    }
}

std::int64_t BasketThresholdDiscount::calculateDiscount(std::int64_t subtotalAfterLineDiscounts) const {
    if (subtotalAfterLineDiscounts < thresholdKop) {
        return 0;
    }
    return percentageDiscount(subtotalAfterLineDiscounts, percent);
}
