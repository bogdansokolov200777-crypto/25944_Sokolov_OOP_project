#pragma once

#include <iostream>
#include <cstdint>
#include <vector>

/// \brief Идентификатор товара и количество в корзине.
struct CartItem
{
    std::int64_t ProductId;
    int quantity;
};
/// \brief Хранит выбранные товары и их количество.
class Cart{
    std::vector<CartItem> items_;
    public:
        /// \brief Добавляет товар или увеличивает количество в существующей позиции.
        bool addItem(std::int64_t productId, int quantity);
        /// \brief Возвращает список позиций для чтения.
        const std::vector<CartItem>& items() const;
        /// \brief Устанавливает новое количество выбранного товара.
        bool setQuantity(std::int64_t productId, int quantity);
        /// \brief Удаляет позицию из корзины по идентификатору товара.
        bool removeItem(std::int64_t productId);
};
