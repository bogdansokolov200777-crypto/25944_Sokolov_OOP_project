#include "Pricing.h"

#include <algorithm>
#include <stdexcept>

namespace {

const Product& findProduct(const std::vector<Product>& catalog, std::int64_t productId) {
    const auto product = std::find_if(catalog.begin(), catalog.end(), [productId](const Product& candidate) {
        return candidate.id == productId;
    });
    if (product == catalog.end()) {
        throw std::invalid_argument("Корзина содержит продукт не содержащийся в каталоге, обратитесь к администратору");
    }
    return *product;
}

}

std::int64_t calculateSubtotal(const Cart& cart, const std::vector<Product>& catalog) {
    std::int64_t total = 0;
    for (const auto& item : cart.items()) {
        const auto& product = findProduct(catalog, item.ProductId);
        total += product.priceKop * item.quantity;
    }

    return total;
}

PriceBreakdown calculatePrice(
    const Cart& cart,
    const std::vector<Product>& catalog,
    const DiscountStrategy& productDiscount,
    const DiscountStrategy& categoryDiscount,
    const BasketThresholdDiscount& basketDiscount
) {
    PriceBreakdown price;
    for (const auto& item : cart.items()) {
        const auto& product = findProduct(catalog, item.ProductId);
        const std::int64_t lineSubtotal = product.priceKop * item.quantity;
        const auto lineDiscount = std::max(
            productDiscount.calculateDiscount(product, item.quantity),
            categoryDiscount.calculateDiscount(product, item.quantity));

        price.lines.push_back({product.id, item.quantity, product.priceKop, lineDiscount, lineSubtotal - lineDiscount, product.code, product.name});
        price.subtotalKop += lineSubtotal;
        price.lineDiscountKop += lineDiscount;
    }

    const auto subtotalAfterLineDiscounts = price.subtotalKop - price.lineDiscountKop;
    price.basketDiscountKop = basketDiscount.calculateDiscount(subtotalAfterLineDiscounts);
    price.totalKop = subtotalAfterLineDiscounts - price.basketDiscountKop;
    return price;
}
