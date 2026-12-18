-- Offline after 024 and a verified backup. Preserve ownership and balances.
ALTER TABLE users
    ADD COLUMN IF NOT EXISTS evo_keys VARCHAR(96) NULL,
    ADD UNIQUE INDEX IF NOT EXISTS uq_users_discord_id(discord_id);
ALTER TABLE characters ADD COLUMN IF NOT EXISTS archived_at DATETIME NULL;

-- Oldest active character is provisional. To switch, archive it first and
-- restore the reviewed row for the same owner in a single transaction.
UPDATE characters c JOIN (
    SELECT user_id, MIN(id) keep_id FROM characters
    WHERE archived_at IS NULL GROUP BY user_id HAVING COUNT(*) > 1
) x ON c.user_id=x.user_id
SET c.archived_at=UTC_TIMESTAMP() WHERE c.id<>x.keep_id AND c.archived_at IS NULL;
ALTER TABLE characters
    ADD COLUMN IF NOT EXISTS evo_active_owner INT UNSIGNED
        AS (IF(archived_at IS NULL,user_id,NULL)) VIRTUAL,
    ADD UNIQUE INDEX IF NOT EXISTS uq_evo_active(evo_active_owner);

CREATE TABLE IF NOT EXISTS evo_tickets (
    digest BINARY(32) PRIMARY KEY,
    challenge BINARY(32) NOT NULL UNIQUE,
    user_id INT UNSIGNED NOT NULL,
    expires_at DATETIME NOT NULL,
    consumed_at DATETIME NULL,
    INDEX(expires_at),
    FOREIGN KEY(user_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS auth_sessions (
    digest BINARY(32) PRIMARY KEY,
    user_id INT UNSIGNED NOT NULL,
    discord_id VARCHAR(22) NOT NULL,
    expires_at DATETIME(6) NOT NULL,
    INDEX(expires_at),
    FOREIGN KEY(user_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB;
