#pragma once
#include "cart.h"
#include "Receipt.h"
#include <vector>
#include <optional>
#include "Discount.h"

/// \brief Проверяет остатки, рассчитывает стоимость и оформляет покупку.
class CheckoutService{
    ProductDiscount productDiscount;
    CategoryDiscount categoryDiscount;
    BasketThresholdDiscount basketThresholdDiscount;
    public:
        /// \brief Проверяет корзину и проводит оплату выбранным способом.
        /// \return Чек при успехе или std::nullopt при отказе.
        std::optional<Receipt> checkout(const Cart& cart, const std::vector<Product>& catalog, const PaymentMethod& PaymentMethod) const;
        CheckoutService(ProductDiscount productRule, CategoryDiscount categoryRule, BasketThresholdDiscount basketRule);
};
