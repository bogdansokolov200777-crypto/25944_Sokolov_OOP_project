PRAGMA foreign_keys = ON;

create table if not exists categories(
    id integer primary key,
    name text not null unique
);
create table if not exists products(
    id integer primary key,
    code text not null unique,
    name text not null,
    category_id integer not null references categories(id),
    price_kop integer not null check (price_kop >= 0),
    stock integer not null check (stock >= 0)
);
create table if not exists receipts(
    id INTEGER PRIMARY KEY,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    subtotal_kop INTEGER NOT NULL,
    line_discount_kop INTEGER NOT NULL,
    basket_discount_kop INTEGER NOT NULL,
    total_kop INTEGER NOT NULL,
    payment_type TEXT NOT NULL CHECK (payment_type IN ('cash', 'card')),
    given_cash_kop INTEGER NOT NULL DEFAULT 0,
    change_kop INTEGER NOT NULL DEFAULT 0
);
CREATE TABLE IF NOT EXISTS receipt_items (
    receipt_id INTEGER NOT NULL REFERENCES receipts(id),
    product_id INTEGER NOT NULL,
    product_code TEXT NOT NULL,
    product_name TEXT NOT NULL,
    quantity INTEGER NOT NULL CHECK (quantity > 0),
    unit_price_kop INTEGER NOT NULL CHECK (unit_price_kop >= 0),
    discount_kop INTEGER NOT NULL CHECK (discount_kop >= 0),
    total_kop INTEGER NOT NULL CHECK (total_kop >= 0),
    PRIMARY KEY (receipt_id, product_id)
);

