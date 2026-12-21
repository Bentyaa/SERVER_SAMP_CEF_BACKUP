-- Offline after 022. Run as a permanent migration owner with TRIGGER + ROUTINE.
-- Keep legacy storages and their contents intact. Only anchors change location.
ALTER TABLE storages MODIFY owner_type ENUM(
    'personal_locker','shared_locker','vehicle','property','faction',
    'house','rusun','gudang','family','rental','glovebox'
) NOT NULL;
UPDATE storages SET max_slots=50 WHERE owner_type NOT IN ('personal_locker','gudang');

ALTER TABLE dropped_items ADD COLUMN IF NOT EXISTS slot_index TINYINT UNSIGNED NULL;
UPDATE dropped_items SET slot_index=MOD(id-1,50) WHERE slot_index IS NULL;
ALTER TABLE dropped_items MODIFY slot_index TINYINT UNSIGNED NOT NULL DEFAULT 0;

DELIMITER //
CREATE OR REPLACE PROCEDURE Econ_ReconcileCash(IN cid INT UNSIGNED, IN balance BIGINT)
MODIFIES SQL DATA
BEGIN
    DECLARE diff BIGINT;
    DECLARE pos INT;
    DECLARE q BIGINT;
    SELECT balance-CAST(COALESCE(SUM(quantity),0) AS SIGNED) INTO diff
      FROM character_inventory WHERE character_id=cid AND item_id=112 FOR UPDATE;
    IF balance<0 OR balance>1000000000 THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Cash outside wallet limit';
    END IF;
    -- Preserve manual placement. Consume personal stacks before hotbar.
    WHILE diff<0 DO
        SELECT slot,quantity INTO pos,q FROM character_inventory
          WHERE character_id=cid AND item_id=112 ORDER BY slot<5,slot LIMIT 1 FOR UPDATE;
        IF q<=-diff THEN
            DELETE FROM character_inventory WHERE character_id=cid AND slot=pos;
            SET diff=diff+q;
        ELSE
            UPDATE character_inventory SET quantity=q+diff WHERE character_id=cid AND slot=pos;
            SET diff=0;
        END IF;
    END WHILE;
    IF diff>0 THEN
        SELECT MIN(slot) INTO pos FROM character_inventory WHERE character_id=cid AND item_id=112 FOR UPDATE;
        IF pos IS NULL THEN
            SELECT MIN(IF(seq<5,seq+50,seq)) INTO pos FROM seq_0_to_49
              WHERE NOT EXISTS (SELECT 1 FROM character_inventory WHERE character_id=cid AND slot=seq);
            IF pos IS NULL THEN
                SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='No free cash slot; free one before retrying';
            END IF;
            INSERT INTO character_inventory(character_id,slot,item_id,quantity) VALUES(cid,MOD(pos,50),112,diff);
        ELSE
            UPDATE character_inventory SET quantity=quantity+diff WHERE character_id=cid AND slot=pos;
        END IF;
    END IF;
END//
CREATE OR REPLACE TRIGGER characters_cash_insert AFTER INSERT ON characters
FOR EACH ROW BEGIN
    IF NEW.cash>0 THEN CALL Econ_ReconcileCash(NEW.id,NEW.cash); END IF;
END//
CREATE OR REPLACE TRIGGER characters_cash_update AFTER UPDATE ON characters
FOR EACH ROW BEGIN
    IF NEW.cash<>OLD.cash THEN CALL Econ_ReconcileCash(NEW.id,NEW.cash); END IF;
END//
CREATE OR REPLACE PROCEDURE migrate_023()
BEGIN
    DECLARE done INT DEFAULT 0;
    DECLARE cid INT;
    DECLARE bal BIGINT;
    DECLARE cur CURSOR FOR SELECT id,cash FROM characters FOR UPDATE;
    DECLARE CONTINUE HANDLER FOR NOT FOUND SET done=1;
    DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; RESIGNAL; END;
    START TRANSACTION;
    IF EXISTS(SELECT 1 FROM items WHERE (id=112 AND code<>'cash') OR (id<>112 AND code='cash')) THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Reserved cash ID 112 conflicts';
    END IF;
    INSERT IGNORE INTO items(id,code,display_name,category,max_stack,weight_gram,icon_file,world_model,description,droppable,storable)
      VALUES(112,'cash','Uang Tunai','currency',1000000000,0,'money.png',1212,'Uang tunai yang dibawa karakter.',1,1);
    OPEN cur;
    balances: LOOP
        FETCH cur INTO cid,bal;
        IF done THEN LEAVE balances; END IF;
        CALL Econ_ReconcileCash(cid,bal);
    END LOOP;
    CLOSE cur;
    UPDATE storages SET pos_x=NULL,pos_y=NULL,pos_z=NULL WHERE owner_type='shared_locker';
    INSERT INTO storages(owner_type,owner_id,label,max_slots,max_weight_gram,pos_x,pos_y,pos_z,interior,virtual_world)
      SELECT 'shared_locker',g.id,LEFT(TRIM(REGEXP_REPLACE(g.name,'^((Gudang|Loker|Locker|Bersama)[ -]+)+','')),39),
             50,150000,g.pos_x,g.pos_y,g.pos_z,g.ext_interior,g.ext_vw FROM gudangs g
      ON DUPLICATE KEY UPDATE label=VALUES(label),pos_x=VALUES(pos_x),pos_y=VALUES(pos_y),pos_z=VALUES(pos_z),
        interior=VALUES(interior),virtual_world=VALUES(virtual_world),max_slots=50,max_weight_gram=150000;
    -- Honour paid time. Do not copy old stacks into a second spendable container.
    INSERT INTO locker_rentals(locker_id,character_id,expires_at)
      SELECT s.id,g.owner_char_id,g.rent_expires_at FROM gudangs g JOIN storages s
        ON s.owner_type='shared_locker' AND s.owner_id=g.id
      WHERE g.owner_char_id IS NOT NULL AND g.rent_expires_at>NOW()
      ON DUPLICATE KEY UPDATE expires_at=GREATEST(locker_rentals.expires_at,VALUES(expires_at));
    INSERT IGNORE INTO storages(owner_type,owner_id,label,max_slots,max_weight_gram)
      SELECT 'rental',id,'Locker',50,150000 FROM locker_rentals;
    COMMIT;
END//
DELIMITER ;
CALL migrate_023();
DROP PROCEDURE migrate_023;
