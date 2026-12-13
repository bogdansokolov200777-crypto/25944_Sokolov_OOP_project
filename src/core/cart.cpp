#include "cart.h"
const std::vector<CartItem>& Cart::items() const {
    return items_;
}
bool Cart::addItem(std::int64_t productId, int quantity){
        if (quantity < 1){
            return false;
        }
        for(auto& item : items_){
            if(item.ProductId == productId){
                item.quantity += quantity;
                return true;
            }
        }
        items_.push_back({productId, quantity});
        return true;
    }
bool Cart::setQuantity(std::int64_t productId, int quantity) {
    if (quantity < 1) {
        return false;
    }
    for (auto& item : items_) {
        if (item.ProductId == productId) {
            item.quantity = quantity;
            return true;
        }
    }
    return false;
}

bool Cart::removeItem(std::int64_t productId) {
    for (auto it = items_.begin(); it != items_.end(); ++it) {
        if (it->ProductId == productId) {
            items_.erase(it);
            return true;
        }
    }
    return false;
}
