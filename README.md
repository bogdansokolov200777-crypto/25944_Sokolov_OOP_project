# Автоматизированная касса магазина

Учебная настольная касса на C++17 и Qt Widgets. В приложении можно найти товар, собрать корзину, применить скидки, имитировать оплату наличными или картой и открыть сохранённый чек.

## Сборка и запуск

Понадобятся компилятор C++17, CMake 3.16 или новее, Qt 6 с модулями Core, Sql и Widgets и драйвером QSQLITE, а также утилита `sqlite3`.

### macOS

Установите инструменты командной строки Xcode, Homebrew и пакеты `cmake` и `qtbase` через Homebrew.

Выполните команды из корня проекта.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)"
cmake --build build
sqlite3 -batch -bail store.db < sql/schema.sql
sqlite3 -batch -bail store.db < sql/seed.sql
./build/store_checkout
```

### Windows

1. Установите Qt 6, Qt Creator и комплект **Desktop Qt MinGW 64-bit**. Добавьте папку с `sqlite3.exe` в `Path`.
2. Откройте корневой `CMakeLists.txt` в Qt Creator, выберите комплект MinGW и соберите проект.
3. Из корня проекта в PowerShell создайте базу.

   ```powershell
   sqlite3 -batch -bail store.db ".read sql/schema.sql" ".read sql/seed.sql"
   ```

4. В настройках запуска цели `store_checkout` укажите корень проекта как рабочую папку и запустите приложение.

Файл `store.db` хранит остатки и историю покупок. Приложение открывает его из рабочей папки.

## Тесты

CMake использует установленный GoogleTest или загружает его при первой настройке. Укажите каталог сборки. Например, на macOS по инструкции выше это `build`, а в Windows путь можно посмотреть в настройках сборки Qt Creator.

```bash
ctest --test-dir build --output-on-failure
```

## Документация

- [Архитектура и правила работы](docs/documentation.md)
- [Отчёт о покрытии и команды его генерации](docs/coverage.md)

Для генерации HTML-справочника выполните `doxygen Doxyfile` и откройте `build/doxygen/html/index.html`.

## Структура проекта

- `src/` — логика кассы, доступ к SQLite и интерфейс Qt.
- `sql/` — схема базы и начальный каталог товаров.
- `tests/` — тесты GoogleTest.
- `docs/` — документация и отчёт о покрытии.
