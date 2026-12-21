-- Apply after 021. Append to the existing ENUM without renumbering owners.
ALTER TABLE storages MODIFY owner_type ENUM(
    'personal_locker','shared_locker','vehicle','property','faction',
    'house','rusun','gudang','family','rental'
) NOT NULL;

-- The existing unique storages('rental', owner_id) maps to locker_rentals.id.
-- Expiry gates access only. Renewal reuses the same storage and storage_items.
CREATE TABLE IF NOT EXISTS locker_rentals (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    locker_id INT UNSIGNED NOT NULL,
    character_id INT UNSIGNED NOT NULL,
    expires_at DATETIME NOT NULL,
    PRIMARY KEY (id),
    UNIQUE KEY uq_locker_character (locker_id, character_id),
    CONSTRAINT fk_lease_location FOREIGN KEY (locker_id) REFERENCES storages(id) ON DELETE RESTRICT,
    CONSTRAINT fk_lease_character FOREIGN KEY (character_id) REFERENCES characters(id) ON DELETE RESTRICT
) ENGINE=InnoDB;
