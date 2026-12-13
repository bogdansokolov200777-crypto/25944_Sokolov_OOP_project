#pragma once
#include <cstdint>
#include "Pricing.h"



/// \brief Результат оплаты и суммы для расчёта наличными.
struct PaymentResult
{
    bool success = false;
    std::int64_t givenCash = 0;
    std::int64_t sdachaCash = 0;
};

enum class PaymentType{Cash, Card};

/// \brief Общий интерфейс для наличной и карточной оплаты.
class PaymentMethod{
    public:
        /// \brief Проверяет, можно ли оплатить указанную сумму в копейках.
        virtual PaymentResult pay(std::int64_t totalCash) const = 0;
        virtual ~PaymentMethod() = default;
        /// \brief Возвращает способ оплаты для чека.
        virtual PaymentType type() const = 0;
};

/// \brief Проверяет внесённую сумму и рассчитывает сдачу.
class CashPayment:public PaymentMethod{
    std::int64_t givenCash;
    public:
        CashPayment(std::int64_t vnesCash);
        PaymentResult pay(std::int64_t totalCash) const override;
        PaymentType type() const override;
};

/// \brief Имитирует оплату картой по доступному балансу.
class CardPayment:public PaymentMethod{
    std::int64_t balanceCard;
    public:
        CardPayment(std::int64_t balanceCard);
        PaymentResult pay(std::int64_t totalCash) const override;
        PaymentType type() const override;

};

