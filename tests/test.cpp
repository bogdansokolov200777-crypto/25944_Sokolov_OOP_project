#include "CheckoutService.h"

#include <gtest/gtest.h>

TEST(Cart, CombinesSameProduct) {
    Cart cart;
    ASSERT_TRUE(cart.addItem(17, 2));
    ASSERT_TRUE(cart.addItem(17, 1));

    ASSERT_EQ(cart.items().size(), 1u);
    EXPECT_EQ(cart.items().front().quantity, 3);
}

TEST(Cart, ChangesAndRemovesSecondProduct) {
    Cart cart;
    ASSERT_TRUE(cart.addItem(17, 2));
    ASSERT_TRUE(cart.addItem(18, 1));

    EXPECT_FALSE(cart.setQuantity(18, 0));
    ASSERT_TRUE(cart.setQuantity(18, 3));
    EXPECT_EQ(cart.items()[1].quantity, 3);
    ASSERT_TRUE(cart.removeItem(18));

    ASSERT_EQ(cart.items().size(), 1u);
    EXPECT_EQ(cart.items().front().ProductId, 17);
    EXPECT_EQ(cart.items().front().quantity, 2);
}

TEST(Discounts, AppliesLargestLineDiscountAndThenBasketDiscount) {
    const std::vector<Product> catalog{
        {17, "0017", "Молоко", 1, 20000, 5},
        {18, "0018", "Йогурт", 1, 40000, 5},
        {19, "0019", "Яблоки", 2, 99000, 5}
    };
    Cart cart;
    ASSERT_TRUE(cart.addItem(17, 1));
    ASSERT_TRUE(cart.addItem(18, 1));
    ASSERT_TRUE(cart.addItem(19, 1));

    const auto price = calculatePrice(cart, catalog,
        ProductDiscount(17, 10), CategoryDiscount(1, 15),
        BasketThresholdDiscount(150000, 5));

    ASSERT_EQ(price.lines.size(), 3u);
    EXPECT_EQ(price.lines[0].discountKop, 3000);
    EXPECT_EQ(price.lines[1].discountKop, 6000);
    EXPECT_EQ(price.lineDiscountKop, 9000);
    EXPECT_EQ(price.basketDiscountKop, 7500);
    EXPECT_EQ(price.totalKop, 142500);
}

TEST(Discounts, ChecksBasketThresholdToTheKopeck) {
    const BasketThresholdDiscount discount(150000, 5);
    EXPECT_EQ(discount.calculateDiscount(149999), 0);
    EXPECT_EQ(discount.calculateDiscount(150000), 7500);
}

TEST(Payment, CashReturnsChange) {
    const auto payment = CashPayment(35000).pay(27782);
    EXPECT_TRUE(payment.success);
    EXPECT_EQ(payment.givenCash, 35000);
    EXPECT_EQ(payment.sdachaCash, 7218);
}

TEST(Payment, CardChecksBalanceWithoutCashChange) {
    EXPECT_FALSE(CardPayment(27781).pay(27782).success);
    const auto payment = CardPayment(27782).pay(27782);
    EXPECT_TRUE(payment.success);
    EXPECT_EQ(payment.givenCash, 0);
    EXPECT_EQ(payment.sdachaCash, 0);
}

class CheckoutTest : public testing::Test {
protected:
    std::vector<Product> catalog{
        {17, "0017", "Молоко 1 л", 1, 10990, 5},
        {18, "0018", "Йогурт", 1, 8000, 6}
    };
    CheckoutService checkout{
        ProductDiscount(17, 10), CategoryDiscount(4, 15), BasketThresholdDiscount(150000, 5)
    };
    Cart cart;

    void SetUp() override {
        ASSERT_TRUE(cart.addItem(17, 2));
        ASSERT_TRUE(cart.addItem(18, 1));
    }
};

TEST_F(CheckoutTest, CreatesReceiptForPaidCart) {
    const auto receipt = checkout.checkout(cart, catalog, CashPayment(35000));
    ASSERT_TRUE(receipt.has_value());
    ASSERT_EQ(receipt->price.lines.size(), 2u);
    EXPECT_EQ(receipt->price.lines[0].productCode, "0017");
    EXPECT_EQ(receipt->price.totalKop, 27782);
    EXPECT_EQ(receipt->paymentType, PaymentType::Cash);
    EXPECT_EQ(receipt->payment.sdachaCash, 7218);
}

TEST_F(CheckoutTest, RejectsCartWhenSecondProductIsOutOfStock) {
    catalog[1].stock = 0;
    EXPECT_FALSE(checkout.checkout(cart, catalog, CashPayment(35000)).has_value());
}

TEST_F(CheckoutTest, RejectsDeclinedPayment) {
    EXPECT_FALSE(checkout.checkout(cart, catalog, CashPayment(27000)).has_value());
}
