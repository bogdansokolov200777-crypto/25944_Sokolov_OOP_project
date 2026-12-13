#pragma once

#include <cstdint>
#include <vector>

#include "Discount.h"
#include "cart.h"

/// \brief Данные одной позиции после расчёта скидки.
struct PricedItem {
    std::int64_t productId;
    int quantity;
    std::int64_t unitPriceKop;
    std::int64_t discountKop;
    std::int64_t totalKop;
    std::string productCode;
    std::string productName;
};

/// \brief Позиции покупки, скидки по позициям и итог к оплате.
struct PriceBreakdown {
    std::vector<PricedItem> lines;
    std::int64_t subtotalKop = 0;
    std::int64_t lineDiscountKop = 0;
    std::int64_t basketDiscountKop = 0;
    std::int64_t totalKop = 0;
};

/// \brief Суммирует стоимость позиций до скидок в копейках.
std::int64_t calculateSubtotal(
    const Cart& cart,
    const std::vector<Product>& catalog);

/// \brief Выбирает лучшую скидку на каждую позицию и затем применяет скидку на корзину.
PriceBreakdown calculatePrice(
    const Cart& cart,
    const std::vector<Product>& catalog,
    const DiscountStrategy& productDiscount,
    const DiscountStrategy& categoryDiscount,
    const BasketThresholdDiscount& basketDiscount);
