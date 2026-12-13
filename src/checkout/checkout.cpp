#include "CheckoutService.h"
#include <optional>

CheckoutService::CheckoutService(ProductDiscount productRule, CategoryDiscount categoryRule, BasketThresholdDiscount basketRule): productDiscount(productRule),categoryDiscount(categoryRule), basketThresholdDiscount(basketRule){};

std::optional<Receipt> CheckoutService::checkout(
    const Cart& cart,
    const std::vector<Product>& catalog,
    const PaymentMethod& paymentMethod
) const {
    if (cart.items().empty()) {
        return std::nullopt;
    }

    for (const auto& item : cart.items()) {
        bool enoughStock = false;
        for (const auto& product : catalog) {
            if (product.id == item.ProductId) {
                enoughStock = item.quantity <= product.stock;
                break;
            }
        }

        if (!enoughStock) {
            return std::nullopt;
        }
    }

    const auto price = calculatePrice(
        cart, catalog, productDiscount, categoryDiscount, basketThresholdDiscount);

    const auto payment = paymentMethod.pay(price.totalKop);
    if (!payment.success) {
        return std::nullopt;
    }

    return Receipt{price, payment, paymentMethod.type()};
}
