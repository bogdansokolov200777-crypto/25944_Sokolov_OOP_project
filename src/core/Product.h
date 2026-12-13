#pragma once
#include <iostream>
#include <string>
#include <cstdint>
/// \brief Товар из каталога с ценой в копейках и доступным остатком.
struct Product{
        std::int64_t id;
        std::string code;
        std::string name;
        std::int64_t category_id;
        std::int64_t priceKop;
        int stock;
    };
