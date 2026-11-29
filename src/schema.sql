CREATE TABLE IF NOT EXISTS app_user (
    username TEXT PRIMARY KEY NOT NULL CHECK (length(username) BETWEEN 1 AND 32),
    password_hash BLOB NOT NULL,
    salt BLOB NOT NULL
);

CREATE TABLE IF NOT EXISTS patient (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL CHECK (length(trim(name)) BETWEEN 1 AND 40),
    id_card TEXT NOT NULL UNIQUE CHECK (length(id_card) BETWEEN 1 AND 20),
    sex TEXT NOT NULL CHECK (sex IN ('男', '女', '未说明')),
    dob TEXT NOT NULL,
    height REAL NOT NULL CHECK (height BETWEEN 0 AND 300),
    weight REAL NOT NULL CHECK (weight BETWEEN 0 AND 750),
    mobile_phone TEXT NOT NULL CHECK (length(mobile_phone) BETWEEN 1 AND 20),
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);
