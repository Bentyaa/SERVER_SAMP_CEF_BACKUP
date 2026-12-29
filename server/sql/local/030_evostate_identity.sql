-- Offline local stage2 only. Back up before running. Audit records are immutable.
SET SESSION sql_mode='STRICT_ALL_TABLES,NO_ENGINE_SUBSTITUTION';
START TRANSACTION;
UPDATE factions SET name=REPLACE(name,'Kota Impian','EVOSTATE Roleplay') WHERE name LIKE '%Kota Impian%';
UPDATE items SET description=REPLACE(description,'Kota Impian','EVOSTATE Roleplay') WHERE description LIKE '%Kota Impian%';
UPDATE world_actors SET name=REPLACE(name,'KOTA IMPIAN','EVOSTATE ROLEPLAY') WHERE name LIKE '%KOTA IMPIAN%';
UPDATE bank_transactions SET counterparty_name=REPLACE(counterparty_name,'Kota Impian','EVOSTATE Roleplay') WHERE counterparty_name LIKE '%Kota Impian%';
UPDATE faction_duty_logs SET summary=REPLACE(summary,'Kota Impian','EVOSTATE Roleplay') WHERE summary LIKE '%Kota Impian%';
UPDATE vehicles SET plate=CONCAT('EVO',SUBSTRING(plate,3)) WHERE BINARY plate REGEXP '^KI(-[0-9]+|-NEW| [0-9]+ [A-Z]{2})$';
UPDATE storages SET label=REPLACE(label,'[KI-','[EVO-') WHERE label REGEXP '[[]KI-[0-9]+[]]';
UPDATE player_bills SET reason=REPLACE(reason,'[KI-','[EVO-') WHERE reason REGEXP '[[]KI-[0-9]+[]]';
COMMIT;
ALTER TABLE vehicles ALTER COLUMN plate SET DEFAULT 'EVO-0000';
