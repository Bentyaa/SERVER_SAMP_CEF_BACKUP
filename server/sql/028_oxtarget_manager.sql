-- 028_oxtarget_manager.sql
-- Sistem in-game ox_target Manager & Inspector (Admin Lv.5 / Owner)
-- Non-destruktif & idempoten: hanya CREATE TABLE IF NOT EXISTS (tanpa DROP/DELETE/USE).

CREATE TABLE IF NOT EXISTS ox_target_rules (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    target_key VARCHAR(64) NOT NULL,
    source_type ENUM('builtin', 'custom') NOT NULL DEFAULT 'custom',
    target_type ENUM('model', 'object', 'point', 'npc', 'vehicle_model') NOT NULL,
    model_id INT NULL DEFAULT NULL,
    world_x FLOAT NOT NULL DEFAULT 0,
    world_y FLOAT NOT NULL DEFAULT 0,
    world_z FLOAT NOT NULL DEFAULT 0,
    offset_x FLOAT NOT NULL DEFAULT 0,
    offset_y FLOAT NOT NULL DEFAULT 0,
    offset_z FLOAT NOT NULL DEFAULT 0,
    radius FLOAT NOT NULL DEFAULT 3.5,
    virtual_world INT NOT NULL DEFAULT 0,
    interior INT NOT NULL DEFAULT 0,
    npc_ref INT NULL DEFAULT NULL,
    label VARCHAR(64) NOT NULL DEFAULT '',
    icon VARCHAR(24) NOT NULL DEFAULT 'default',
    action_key VARCHAR(32) NOT NULL DEFAULT '',
    action_param VARCHAR(96) NOT NULL DEFAULT '',
    priority INT NOT NULL DEFAULT 0,
    is_enabled TINYINT(1) NOT NULL DEFAULT 1,
    updated_by INT UNSIGNED NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    UNIQUE KEY uq_ox_target_rules_key (target_key),
    KEY idx_ox_target_rules_type_enabled (target_type, is_enabled),
    KEY idx_ox_target_rules_model (model_id),
    KEY idx_ox_target_rules_pos (virtual_world, interior)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

CREATE TABLE IF NOT EXISTS ox_target_audit (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    admin_user_id INT UNSIGNED NOT NULL DEFAULT 0,
    action VARCHAR(24) NOT NULL,
    target_key VARCHAR(64) NOT NULL,
    before_summary TEXT NULL,
    after_summary TEXT NULL,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_ox_target_audit_key (target_key),
    KEY idx_ox_target_audit_admin (admin_user_id),
    KEY idx_ox_target_audit_created (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
