-- ============================================================================
-- Kota Impian Roleplay — Migrasi 009: Upgrade UI Smartphone, HUD GTA VI & GF-UI
-- Idempoten (aman dijalankan berulang, hanya ALTER TABLE ADD COLUMN IF NOT EXISTS).
-- Jalankan pada database aktif `samp_cef_rp` sebagai user `root` MariaDB.
-- ============================================================================

ALTER TABLE characters
    ADD COLUMN IF NOT EXISTS phone_ui_style TINYINT UNSIGNED NOT NULL DEFAULT 0
        COMMENT '0=iPhone14 Default, 1=SkySeries, 2=YSeries Titanium'
        AFTER phone_number,
    ADD COLUMN IF NOT EXISTS hud_style VARCHAR(16) NOT NULL DEFAULT 'classic'
        COMMENT 'classic | gta6'
        AFTER phone_ui_style;
