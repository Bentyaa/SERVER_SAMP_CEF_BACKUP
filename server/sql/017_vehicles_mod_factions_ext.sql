-- Migrasi 017 — Perluasan Kendaraan (Modshop/Impound/Speedcam), Multi-Gang Families, Blacklist, MDC & Damage Log (Fase 1)
-- Sumber koordinat seed non-pemain: `hope3.0.sql` (`speedcameras` 22 titik).
-- Idempotent untuk MariaDB 10.4.32 (samp_cef_rp, InnoDB, utf8mb4_unicode_ci).
-- Namespace Virtual World Terisolasi:
--   - Families (Markas Gang): int_vw = 4000 + families.id (4001..4999)

-- 1. Perluas tabel `vehicles` (Modshop, Upgrade, Impound SAPD, Masa Berlaku Plat)
ALTER TABLE vehicles
    ADD COLUMN IF NOT EXISTS mod_json VARCHAR(512) NULL DEFAULT NULL AFTER color2,
    ADD COLUMN IF NOT EXISTS paintjob TINYINT NOT NULL DEFAULT 3 AFTER mod_json,
    ADD COLUMN IF NOT EXISTS neon_color TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER paintjob,
    ADD COLUMN IF NOT EXISTS engine_upgrade TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER neon_color,
    ADD COLUMN IF NOT EXISTS body_upgrade TINYINT UNSIGNED NOT NULL DEFAULT 0 AFTER engine_upgrade,
    ADD COLUMN IF NOT EXISTS is_impounded TINYINT(1) NOT NULL DEFAULT 0 AFTER in_insurance,
    ADD COLUMN IF NOT EXISTS impound_reason VARCHAR(160) NOT NULL DEFAULT '' AFTER is_impounded,
    ADD COLUMN IF NOT EXISTS impound_fee INT UNSIGNED NOT NULL DEFAULT 0 AFTER impound_reason,
    ADD COLUMN IF NOT EXISTS impounded_at DATETIME NULL DEFAULT NULL AFTER impound_fee,
    ADD COLUMN IF NOT EXISTS plate_expires_at DATETIME NULL DEFAULT NULL AFTER plate;

ALTER TABLE vehicles
    ADD KEY IF NOT EXISTS idx_vehicles_impounded (is_impounded);

-- 2. Stiker & Objek Tempel Modshop Kendaraan (`vehicle_objects`)
CREATE TABLE IF NOT EXISTS vehicle_objects (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    vehicle_id INT UNSIGNED NOT NULL,
    model_id INT UNSIGNED NOT NULL,
    object_type TINYINT UNSIGNED NOT NULL DEFAULT 1,
    visible TINYINT(1) NOT NULL DEFAULT 1,
    color_argb INT NOT NULL DEFAULT 0,
    offset_x FLOAT NOT NULL DEFAULT 0.0,
    offset_y FLOAT NOT NULL DEFAULT 0.0,
    offset_z FLOAT NOT NULL DEFAULT 0.0,
    rot_x FLOAT NOT NULL DEFAULT 0.0,
    rot_y FLOAT NOT NULL DEFAULT 0.0,
    rot_z FLOAT NOT NULL DEFAULT 0.0,
    text_label VARCHAR(64) NOT NULL DEFAULT '',
    font_name VARCHAR(32) NOT NULL DEFAULT 'Arial',
    font_size TINYINT UNSIGNED NOT NULL DEFAULT 24,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_vehobj_vehicle (vehicle_id),
    CONSTRAINT fk_vehobj_vehicle FOREIGN KEY (vehicle_id) REFERENCES vehicles (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 3. Speed Cameras (`speedcameras` — 22 kamera tilang kecepatan dari `hope3.0.sql`)
CREATE TABLE IF NOT EXISTS speedcameras (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    label VARCHAR(48) NOT NULL DEFAULT 'Speed Camera',
    detect_range FLOAT NOT NULL DEFAULT 18.0,
    speed_limit SMALLINT UNSIGNED NOT NULL DEFAULT 80,
    fine_amount INT UNSIGNED NOT NULL DEFAULT 250,
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    rot_z FLOAT NOT NULL DEFAULT 0.0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_speedcam_active (active)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

INSERT INTO speedcameras (id, label, detect_range, speed_limit, fine_amount, pos_x, pos_y, pos_z, rot_z, active) VALUES
    ( 1, 'SpeedCam LS Selatan #1',    18.0,  80, 250,   919.1330, -1780.6900, 13.5460,  86.1280, 1),
    ( 2, 'SpeedCam Verona Beach #2',  18.0, 100, 300,   602.6010, -1731.6000, 13.6650, 260.2300, 1),
    ( 3, 'SpeedCam Temple #3',        18.0,  80, 250,  1202.9300,  -952.8780, 42.9240,  92.6620, 1),
    ( 4, 'SpeedCam Market #4',        18.0,  80, 250,  1348.1300, -1291.3800, 13.4710, 357.5280, 1),
    ( 5, 'SpeedCam Commerce #5',      18.0,  80, 250,  1283.1800, -1857.7000, 13.5390,  90.5350, 1),
    ( 6, 'SpeedCam El Corona #6',     18.0,  80, 250,  1036.9200, -2253.3400, 13.1630, 200.2580, 1),
    ( 7, 'SpeedCam Tol Pershing #7',  18.0, 120, 350,  1602.6700, -1660.7800, 28.6600, 190.4260, 1),
    ( 8, 'SpeedCam East Beach #8',    18.0,  80, 250,  2729.9000, -1618.7800, 13.0190, 359.6590, 1),
    ( 9, 'SpeedCam Red County #9',    18.0,  80, 250,  1702.6000,  -476.3720, 33.3730, 189.5580, 1),
    (10, 'SpeedCam Tol Timur #10',    18.0, 120, 350,  2891.5700, -1229.0800, 10.8750,  13.8460, 1),
    (11, 'SpeedCam Tol LV Sel. #11',  18.0, 120, 350,  1799.7100,   843.3850, 10.6320,  90.5650, 1),
    (12, 'SpeedCam Tol LV Utr. #12',  18.0, 120, 350,  1797.8500,  2258.7700,  5.2110, 183.4880, 1),
    (13, 'SpeedCam Tol LV Brt. #13',  18.0, 120, 350,  1217.2400,  1846.3400,  6.7030,   2.3030, 1),
    (14, 'SpeedCam Tol Bone #14',     18.0, 120, 350,   797.3800,   684.1860, 11.5520, 114.6840, 1),
    (15, 'SpeedCam Jembatan SF #15',  18.0, 120, 350, -1421.1100,   802.9200, 47.6120, 312.1980, 1),
    (16, 'SpeedCam Whetstone #16',    18.0,  80, 250, -1904.5800, -1365.1500, 40.4050, 159.3660, 1),
    (17, 'SpeedCam Tol Chiliad #17',  18.0, 120, 350, -1168.3300, -2859.4700, 67.7180, 270.9020, 1),
    (18, 'SpeedCam Flint County #18', 18.0,  80, 250,  -127.5490,  -975.1980, 26.1540, 224.8060, 1),
    (19, 'SpeedCam Blueberry #19',    18.0,  80, 250,  -214.0380,   224.9420, 11.9950, 155.5490, 1),
    (20, 'SpeedCam Dillimore #20',    18.0,  80, 250,   406.2360,  -604.9810, 34.7970, 157.7050, 1),
    (21, 'SpeedCam Tol LV Tmr. #21',  18.0, 120, 350,  2715.8600,  1635.3000,  6.7200, 174.8560, 1),
    (22, 'SpeedCam LV Tengah #22',    18.0,  80, 250,  2139.3200,  2010.5500, 10.8030, 358.6850, 1)
ON DUPLICATE KEY UPDATE
    label = VALUES(label),
    detect_range = VALUES(detect_range),
    speed_limit = VALUES(speed_limit),
    fine_amount = VALUES(fine_amount),
    pos_x = VALUES(pos_x),
    pos_y = VALUES(pos_y),
    pos_z = VALUES(pos_z),
    rot_z = VALUES(rot_z),
    active = VALUES(active);

-- 4. Multi-Gang / Families Dinamis (`families`, `family_members`, `family_garages`)
--    Namespace VW terisolasi: `int_vw = 4000 + id` (bebas bentrok dengan `world_doors` & properti)
CREATE TABLE IF NOT EXISTS families (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    name VARCHAR(50) NOT NULL,
    short_tag VARCHAR(16) NOT NULL DEFAULT 'GANG',
    family_type TINYINT UNSIGNED NOT NULL DEFAULT 1,
    leader_char_id INT UNSIGNED NULL DEFAULT NULL,
    color_hex VARCHAR(16) NOT NULL DEFAULT '#EF4444',
    vault_money INT UNSIGNED NOT NULL DEFAULT 0,
    red_money INT UNSIGNED NOT NULL DEFAULT 0,
    map_icon SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    ext_x FLOAT NOT NULL DEFAULT 0.0,
    ext_y FLOAT NOT NULL DEFAULT 0.0,
    ext_z FLOAT NOT NULL DEFAULT 0.0,
    ext_a FLOAT NOT NULL DEFAULT 0.0,
    ext_interior INT NOT NULL DEFAULT 0,
    ext_vw INT NOT NULL DEFAULT 0,
    int_x FLOAT NOT NULL DEFAULT 0.0,
    int_y FLOAT NOT NULL DEFAULT 0.0,
    int_z FLOAT NOT NULL DEFAULT 0.0,
    int_a FLOAT NOT NULL DEFAULT 0.0,
    int_interior INT NOT NULL DEFAULT 0,
    int_vw INT NOT NULL DEFAULT 4001,
    brankas_x FLOAT NOT NULL DEFAULT 0.0,
    brankas_y FLOAT NOT NULL DEFAULT 0.0,
    brankas_z FLOAT NOT NULL DEFAULT 0.0,
    bosdesk_x FLOAT NOT NULL DEFAULT 0.0,
    bosdesk_y FLOAT NOT NULL DEFAULT 0.0,
    bosdesk_z FLOAT NOT NULL DEFAULT 0.0,
    storage_id INT UNSIGNED NULL DEFAULT NULL,
    active TINYINT(1) NOT NULL DEFAULT 1,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_families_name (name),
    KEY idx_families_leader (leader_char_id),
    CONSTRAINT fk_families_leader FOREIGN KEY (leader_char_id) REFERENCES characters (id) ON DELETE SET NULL,
    CONSTRAINT fk_families_storage FOREIGN KEY (storage_id) REFERENCES storages (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS family_members (
    family_id INT UNSIGNED NOT NULL,
    char_id INT UNSIGNED NOT NULL,
    rank_level TINYINT UNSIGNED NOT NULL DEFAULT 1,
    joined_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (family_id, char_id),
    UNIQUE KEY uq_fmember_char (char_id),
    CONSTRAINT fk_fmember_family FOREIGN KEY (family_id) REFERENCES families (id) ON DELETE CASCADE,
    CONSTRAINT fk_fmember_char FOREIGN KEY (char_id) REFERENCES characters (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS family_garages (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    family_id INT UNSIGNED NOT NULL,
    label VARCHAR(48) NOT NULL DEFAULT 'Garasi Markas',
    pos_x FLOAT NOT NULL,
    pos_y FLOAT NOT NULL,
    pos_z FLOAT NOT NULL,
    spawn_x FLOAT NOT NULL,
    spawn_y FLOAT NOT NULL,
    spawn_z FLOAT NOT NULL,
    spawn_a FLOAT NOT NULL DEFAULT 0.0,
    interior INT NOT NULL DEFAULT 0,
    virtual_world INT NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_fgarage_family (family_id),
    CONSTRAINT fk_fgarage_family FOREIGN KEY (family_id) REFERENCES families (id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 5. Blacklist Faksi Ter-Normalisasi (`faction_blacklists`)
CREATE TABLE IF NOT EXISTS faction_blacklists (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    char_id INT UNSIGNED NOT NULL,
    faction_id TINYINT UNSIGNED NOT NULL,
    issuer_char_id INT UNSIGNED NULL DEFAULT NULL,
    issuer_name VARCHAR(32) NOT NULL,
    issuer_rank TINYINT UNSIGNED NOT NULL DEFAULT 1,
    reason VARCHAR(160) NOT NULL,
    expires_at DATETIME NULL DEFAULT NULL,
    active TINYINT(1) NOT NULL DEFAULT 1,
    revoked_at DATETIME NULL DEFAULT NULL,
    revoked_by_char_id INT UNSIGNED NULL DEFAULT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_fbl_char_faction (char_id, faction_id, active),
    CONSTRAINT fk_fbl_char FOREIGN KEY (char_id) REFERENCES characters (id) ON DELETE CASCADE,
    CONSTRAINT fk_fbl_faction FOREIGN KEY (faction_id) REFERENCES factions (id) ON DELETE CASCADE,
    CONSTRAINT fk_fbl_issuer FOREIGN KEY (issuer_char_id) REFERENCES characters (id) ON DELETE SET NULL,
    CONSTRAINT fk_fbl_revoker FOREIGN KEY (revoked_by_char_id) REFERENCES characters (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 6. MDC SAPD Lanjutan (`mdc_warrants`, `mdc_charges`, `mdc_bulletins`)
CREATE TABLE IF NOT EXISTS mdc_warrants (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    target_char_id INT UNSIGNED NOT NULL,
    target_name VARCHAR(32) NOT NULL,
    issuer_char_id INT UNSIGNED NULL DEFAULT NULL,
    issuer_name VARCHAR(32) NOT NULL,
    reason VARCHAR(200) NOT NULL,
    status ENUM('active','executed','cancelled') NOT NULL DEFAULT 'active',
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    resolved_at DATETIME NULL DEFAULT NULL,
    PRIMARY KEY (id),
    KEY idx_warrants_target_status (target_char_id, status),
    CONSTRAINT fk_warrants_target FOREIGN KEY (target_char_id) REFERENCES characters (id) ON DELETE CASCADE,
    CONSTRAINT fk_warrants_issuer FOREIGN KEY (issuer_char_id) REFERENCES characters (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS mdc_charges (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    target_char_id INT UNSIGNED NOT NULL,
    target_name VARCHAR(32) NOT NULL,
    issuer_char_id INT UNSIGNED NULL DEFAULT NULL,
    issuer_name VARCHAR(32) NOT NULL,
    description VARCHAR(200) NOT NULL,
    fine_amount INT UNSIGNED NOT NULL DEFAULT 0,
    jail_minutes SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    active TINYINT(1) NOT NULL DEFAULT 1,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_charges_target_active (target_char_id, active),
    CONSTRAINT fk_charges_target FOREIGN KEY (target_char_id) REFERENCES characters (id) ON DELETE CASCADE,
    CONSTRAINT fk_charges_issuer FOREIGN KEY (issuer_char_id) REFERENCES characters (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS mdc_bulletins (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    issuer_char_id INT UNSIGNED NULL DEFAULT NULL,
    issuer_name VARCHAR(32) NOT NULL,
    suspect_name VARCHAR(48) NOT NULL DEFAULT '',
    title VARCHAR(96) NOT NULL,
    content TEXT NOT NULL,
    active TINYINT(1) NOT NULL DEFAULT 1,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_bulletins_active (active, created_at),
    CONSTRAINT fk_bulletins_issuer FOREIGN KEY (issuer_char_id) REFERENCES characters (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 7. Log Luka / Damage Per Bagian Tubuh (`damage_logs` untuk EMS & Admin)
CREATE TABLE IF NOT EXISTS damage_logs (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    victim_char_id INT UNSIGNED NOT NULL,
    issuer_char_id INT UNSIGNED NULL DEFAULT NULL,
    issuer_name VARCHAR(32) NOT NULL DEFAULT 'Lingkungan',
    weapon_id TINYINT UNSIGNED NOT NULL DEFAULT 0,
    body_part TINYINT UNSIGNED NOT NULL DEFAULT 3,
    damage_amount FLOAT NOT NULL DEFAULT 0.0,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_dmg_victim_time (victim_char_id, created_at),
    CONSTRAINT fk_dmg_victim FOREIGN KEY (victim_char_id) REFERENCES characters (id) ON DELETE CASCADE,
    CONSTRAINT fk_dmg_issuer FOREIGN KEY (issuer_char_id) REFERENCES characters (id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
