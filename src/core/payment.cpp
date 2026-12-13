#include "Payment.h"
#include <cstdint>

CashPayment::CashPayment(std::int64_t vnesCash) : givenCash(vnesCash) {}
PaymentResult CashPayment::pay(std::int64_t totalCash) const {
    if(givenCash < totalCash){
        return {false, givenCash, 0};
    }
    return {true, givenCash, givenCash - totalCash};
}

CardPayment::CardPayment(std::int64_t balanceCard) : balanceCard(balanceCard){};
PaymentResult CardPayment::pay(std::int64_t totalCash)const{
    return {balanceCard >= totalCash, 0, 0};
}

PaymentType CashPayment::type() const {
    return PaymentType::Cash;
}

PaymentType CardPayment::type() const {
    return PaymentType::Card;
}