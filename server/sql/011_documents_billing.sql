-- Migrasi 011 (Paket 6 UI FiveM) — Tabel Dokumen Warga & Billing Finance Tablet
-- Aturan keamanan ketat:
--   1. TANPA pernyataan USE <db>; agar aman di-source pada database aktif (samp_cef_rp).
--   2. Idempoten penuh (CREATE TABLE IF NOT EXISTS) — aman dijalankan berulang kali.
--   3. Hanya menggunakan soft-delete (is_deleted = 1 untuk dokumen/salinan, status = 'canceled' untuk tagihan).

-- 1. Dokumen yang diterbitkan oleh warga / petugas faksi
CREATE TABLE IF NOT EXISTS player_documents (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    owner_char_id INT UNSIGNED NOT NULL,
    title VARCHAR(120) NOT NULL,
    issuer_name VARCHAR(64) NOT NULL,
    issuer_job VARCHAR(48) NOT NULL DEFAULT 'CIVILIAN',
    body TEXT NOT NULL,
    fields_json TEXT NULL,
    signature VARCHAR(64) NOT NULL DEFAULT '',
    is_deleted TINYINT(1) UNSIGNED NOT NULL DEFAULT 0,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_pdocs_owner (owner_char_id, is_deleted, id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 2. Salinan dokumen yang diterima dari pemain lain
CREATE TABLE IF NOT EXISTS player_document_copies (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    recipient_char_id INT UNSIGNED NOT NULL,
    source_doc_id INT UNSIGNED NOT NULL DEFAULT 0,
    title VARCHAR(120) NOT NULL,
    issuer_name VARCHAR(64) NOT NULL,
    issuer_job VARCHAR(48) NOT NULL DEFAULT 'CIVILIAN',
    body TEXT NOT NULL,
    fields_json TEXT NULL,
    signature VARCHAR(64) NOT NULL DEFAULT '',
    is_deleted TINYINT(1) UNSIGNED NOT NULL DEFAULT 0,
    received_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (id),
    KEY idx_pdoc_copies_recipient (recipient_char_id, is_deleted, id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- 3. Tagihan / Invoice warga (mi-billing Finance Tablet)
CREATE TABLE IF NOT EXISTS player_bills (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    recipient_char_id INT UNSIGNED NOT NULL,
    sender_char_id INT UNSIGNED NOT NULL DEFAULT 0,
    sender_name VARCHAR(64) NOT NULL,
    society VARCHAR(48) NOT NULL DEFAULT 'Warga',
    amount INT UNSIGNED NOT NULL,
    pay_method ENUM('Bank','Cash') NOT NULL DEFAULT 'Bank',
    status ENUM('unpaid','paid','canceled') NOT NULL DEFAULT 'unpaid',
    reason VARCHAR(160) NOT NULL DEFAULT '',
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    paid_at TIMESTAMP NULL DEFAULT NULL,
    PRIMARY KEY (id),
    KEY idx_pbills_recipient (recipient_char_id, status, id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
