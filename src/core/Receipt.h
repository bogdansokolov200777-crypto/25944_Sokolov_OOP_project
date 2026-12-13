#pragma once

#include "Payment.h"
#include "Pricing.h"

/// \brief Данные покупки с рассчитанной ценой и результатом оплаты.
struct Receipt {
    PriceBreakdown price;
    PaymentResult payment;
    PaymentType paymentType;
};
