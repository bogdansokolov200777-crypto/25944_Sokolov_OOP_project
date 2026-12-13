# Покрытие тестами кассы

Все 9 тестов GoogleTest прошли. Тесты проверяют корзину, скидки, оплату и оформление покупки. Отчёт измеряет покрытие библиотеки `checkout_core`.

| Файл | Строки | Функции | Ветви |
|---|---:|---:|---:|
| `src/core/cart.cpp` | 89,19% | 100,00% | 81,25% |
| `src/core/discount.cpp` | 89,47% | 100,00% | 75,00% |
| `src/core/payment.cpp` | 82,35% | 83,33% | 100,00% |
| `src/core/pricing.cpp` | 72,97% | 75,00% | 50,00% |
| `src/checkout/checkout.cpp` | 92,00% | 100,00% | 83,33% |
| **Итого** | **85,06%** | **91,67%** | **77,08%** |

Тесты выполнили 131 из 154 строк, вызвали 22 из 24 функций и прошли 37 из 48 ветвей. SQLite и Qt проверяются отдельными сценариями запуска приложения.

## Повторный запуск


```bash
cmake -S . -B build-coverage -DBUILD_TESTS=ON -DENABLE_COVERAGE=ON
cmake --build build-coverage

LLVM_PROFILE_FILE="$PWD/build-coverage/tests.profraw" \
  ./build-coverage/tests/checkout_tests

xcrun llvm-profdata merge -sparse build-coverage/tests.profraw \
  -o build-coverage/tests.profdata

xcrun llvm-cov report build-coverage/tests/checkout_tests \
  -instr-profile=build-coverage/tests.profdata \
  "$PWD/src/core/cart.cpp" "$PWD/src/core/discount.cpp" \
  "$PWD/src/core/payment.cpp" "$PWD/src/core/pricing.cpp" \
  "$PWD/src/checkout/checkout.cpp" | tee build-coverage/coverage.txt
```

