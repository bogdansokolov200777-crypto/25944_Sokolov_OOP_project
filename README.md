# Автоматизированная касса магазина

Учебная настольная касса на C++17 и Qt Widgets. В приложении можно найти товар, собрать корзину, применить скидки, имитировать оплату наличными или картой и открыть сохранённый чек.

## Сборка и запуск

Понадобятся компилятор C++17, CMake, Qt 6 с модулями Core, Sql и Widgets, а также `sqlite3`. Для тестов CMake использует установленный GoogleTest или загружает его при первой настройке.

Выполни команды из корня проекта.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)"
cmake --build build
sqlite3 -batch -bail store.db < sql/schema.sql
sqlite3 -batch -bail store.db < sql/seed.sql
./build/store_checkout
```

Файл `store.db` хранит остатки и историю покупок. Приложение открывает его из текущей папки.

## Тесты

```bash
ctest --test-dir build --output-on-failure
```

## Документация

- [Архитектура и правила работы](docs/documentation.md)
- [Отчёт о покрытии и команды его генерации](docs/coverage.md)

Для генерации HTML-справочника выполни `doxygen Doxyfile` и открой `build/doxygen/html/index.html`.

## Структура проекта

- `src/` — логика кассы, доступ к SQLite и интерфейс Qt.
- `sql/` — схема базы и начальный каталог товаров.
- `tests/` — тесты GoogleTest.
- `docs/` — документация и отчёт о покрытии.
