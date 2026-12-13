#pragma once

#include "CheckoutService.h"
#include "SqlStore.h"

#include <QMainWindow>

class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

/// \brief Главное окно с каталогом, корзиной, оплатой и историей.
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(SqlStore& store);

private:
    void reloadCatalog();
    void filterCatalog();
    void refreshCart();
    void addProduct();
    void changeQuantity();
    void removeProduct();
    void pay();
    void showHistory();

    SqlStore& store;
    std::vector<Product> catalog;
    Cart cart;
    static constexpr int milkId = 17;
    static constexpr int bakeryId = 4;
    static constexpr int milkPercent = 10;
    static constexpr int bakeryPercent = 15;
    static constexpr int basketPercent = 5;
    static constexpr int basketThresholdKop = 150000;
    ProductDiscount productDiscount{milkId, milkPercent};
    CategoryDiscount categoryDiscount{bakeryId, bakeryPercent};
    BasketThresholdDiscount basketDiscount{basketThresholdKop, basketPercent};
    CheckoutService checkout{productDiscount, categoryDiscount, basketDiscount};

    QLineEdit* search;
    QTableWidget* catalogTable;
    QTableWidget* cartTable;
    QSpinBox* addQuantity;
    QLabel* discountSummary;
    QLabel* totalLabel;
    QPushButton* payButton;
    QPushButton* clearButton;
};
