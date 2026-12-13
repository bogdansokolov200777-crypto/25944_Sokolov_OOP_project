cmake_minimum_required(VERSION 3.16...3.31)
project(store_checkout LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(checkout_core STATIC
    src/core/cart.cpp
    src/core/discount.cpp
    src/core/payment.cpp
    src/core/pricing.cpp
    src/checkout/checkout.cpp
)
target_include_directories(checkout_core PUBLIC src/core src/checkout)

find_package(Qt6 REQUIRED COMPONENTS Core Sql Widgets)
add_executable(${PROJECT_NAME}
    src/main.cpp
    src/storage/sqlstore.cpp
    src/ui/mainwindow.cpp
)
target_include_directories(${PROJECT_NAME} PRIVATE src/storage src/ui)
target_link_libraries(${PROJECT_NAME} PRIVATE checkout_core Qt6::Core Qt6::Sql Qt6::Widgets)

option(ENABLE_COVERAGE "Measure checkout_core test coverage with Clang" OFF)
if(ENABLE_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "ENABLE_COVERAGE requires Clang")
    endif()
    target_compile_options(checkout_core PRIVATE -fprofile-instr-generate -fcoverage-mapping)
    target_link_options(checkout_core INTERFACE -fprofile-instr-generate)
endif()

option(BUILD_TESTS "Build GoogleTest tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
