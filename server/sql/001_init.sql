-- Skema Database Awal — Kota Impian Roleplay (open.mp + omp-cef)
-- Jalankan file ini pada MySQL 8.x atau MariaDB 10.x/11.x Anda:
--   CREATE DATABASE IF NOT EXISTS samp_cef_rp CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
--   USE samp_cef_rp;
--   SOURCE server/sql/001_init.sql;

CREATE TABLE IF NOT EXISTS users (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    username VARCHAR(24) NOT NULL,
    password_hash VARCHAR(72) NOT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    last_login_at TIMESTAMP NULL DEFAULT NULL,
    PRIMARY KEY (id),
    UNIQUE KEY uq_users_username (username)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS characters (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    user_id INT UNSIGNED NOT NULL,
    name VARCHAR(24) NOT NULL,
    skin SMALLINT UNSIGNED NOT NULL DEFAULT 299,
    cash INT NOT NULL DEFAULT 5000,
    bank INT NOT NULL DEFAULT 25000,
    health FLOAT NOT NULL DEFAULT 100.0,
    armour FLOAT NOT NULL DEFAULT 0.0,
    pos_x FLOAT NOT NULL DEFAULT 1715.2720,
    pos_y FLOAT NOT NULL DEFAULT -1912.2260,
    pos_z FLOAT NOT NULL DEFAULT 13.5665,
    pos_a FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_characters_user (user_id),
    CONSTRAINT fk_characters_user FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS items (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    code VARCHAR(32) NOT NULL,
    display_name VARCHAR(48) NOT NULL,
    max_stack SMALLINT UNSIGNED NOT NULL DEFAULT 20,
    heal_amount FLOAT NOT NULL DEFAULT 0.0,
    armour_amount FLOAT NOT NULL DEFAULT 0.0,
    PRIMARY KEY (id),
    UNIQUE KEY uq_items_code (code)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS character_inventory (
    character_id INT UNSIGNED NOT NULL,
    slot TINYINT UNSIGNED NOT NULL,
    item_id INT UNSIGNED NOT NULL,
    quantity SMALLINT UNSIGNED NOT NULL DEFAULT 1,
    PRIMARY KEY (character_id, slot),
    CONSTRAINT fk_inv_char FOREIGN KEY (character_id) REFERENCES characters (id) ON DELETE CASCADE,
    CONSTRAINT fk_inv_item FOREIGN KEY (item_id) REFERENCES items (id) ON DELETE RESTRICT
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO items (id, code, display_name, max_stack, heal_amount, armour_amount) VALUES
    (1, 'water_bottle', 'Air Mineral', 10, 10.0, 0.0),
    (2, 'fried_rice', 'Nasi Goreng', 10, 25.0, 0.0),
    (3, 'medkit', 'Kotak P3K', 5, 50.0, 0.0),
    (4, 'kevlar_vest', 'Rompi Anti Peluru', 2, 0.0, 50.0)
ON DUPLICATE KEY UPDATE
    display_name = VALUES(display_name),
    max_stack = VALUES(max_stack),
    heal_amount = VALUES(heal_amount),
    armour_amount = VALUES(armour_amount);
