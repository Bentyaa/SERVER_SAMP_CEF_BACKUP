-- Grant the game account EXECUTE on these procedures only.
-- Each call returns status via OUT and owns its transaction.
DELIMITER //
-- Called inside the caller's transaction after a successful slot mutation.
-- Verify conservation before allowing the wallet trigger to observe the new total.
CREATE OR REPLACE PROCEDURE Econ_InventoryCash(IN cid INT, IN delta BIGINT, IN recipient INT, IN item INT, IN moved INT)
proc: BEGIN
    DECLARE before_cash, stack_total BIGINT;
    IF NOT (item <=> 112) OR NOT (moved <=> 1) THEN LEAVE proc; END IF;
    SELECT cash INTO before_cash FROM characters WHERE id=cid FOR UPDATE;
    SELECT COALESCE(SUM(quantity),0) INTO stack_total FROM character_inventory WHERE character_id=cid AND item_id=112 FOR UPDATE;
    IF before_cash IS NULL OR before_cash+delta<>stack_total THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Invalid inventory cash delta';
    END IF;
    UPDATE characters SET cash=stack_total WHERE id=cid;
    IF recipient>0 THEN
        SELECT cash INTO before_cash FROM characters WHERE id=recipient FOR UPDATE;
        SELECT COALESCE(SUM(quantity),0) INTO stack_total FROM character_inventory WHERE character_id=recipient AND item_id=112 FOR UPDATE;
        IF before_cash-delta<>stack_total THEN
            SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT='Invalid recipient cash delta';
        END IF;
        UPDATE characters SET cash=stack_total WHERE id=recipient;
    END IF;
END//

CREATE OR REPLACE PROCEDURE Econ_GiveCash(IN sender INT, IN recipient INT, IN n INT, OUT success INT)
tx: BEGIN
    DECLARE bal, dest BIGINT;
    DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; SET success=0; RESIGNAL; END;
    SET success=0;
    START TRANSACTION;
    IF sender=recipient OR n<=0 THEN ROLLBACK; LEAVE tx; END IF;
    SELECT cash INTO bal FROM characters WHERE id=LEAST(sender,recipient) FOR UPDATE;
    SELECT cash INTO dest FROM characters WHERE id=GREATEST(sender,recipient) FOR UPDATE;
    IF bal IS NULL OR dest IS NULL THEN ROLLBACK; LEAVE tx; END IF;
    SELECT cash INTO bal FROM characters WHERE id=sender;
    SELECT cash INTO dest FROM characters WHERE id=recipient;
    IF bal<n OR dest+n>1000000000 OR (dest=0 AND
        (SELECT COUNT(*) FROM character_inventory WHERE character_id=recipient FOR UPDATE)>=50)
    THEN ROLLBACK; LEAVE tx; END IF;
    UPDATE characters SET cash=bal-n WHERE id=sender;
    UPDATE characters SET cash=dest+n WHERE id=recipient;
    INSERT INTO bank_transactions(tx_type,wallet,owner_char_id,from_char_id,to_char_id,amount,fee,balance_after,counterparty_name,note)
    VALUES ('give_cash','cash',sender,sender,recipient,n,0,bal-n,'Player','Give cash'),
           ('recv_cash','cash',recipient,sender,recipient,n,0,dest+n,'Player','Receive cash');
    COMMIT;
    SET success=1;
END//

CREATE OR REPLACE PROCEDURE Econ_MoveStorage(IN cid INT, IN sid INT, IN anchor INT,
    IN src INT, IN dst INT, IN expected INT, IN n INT, OUT success INT)
tx: BEGIN
    DECLARE capacity,a,b,q,r,lim INT;
    DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; SET success=0; RESIGNAL; END;
    SET success=0;
    START TRANSACTION;
    SELECT max_slots INTO capacity FROM storages s WHERE s.id=sid AND
      (s.owner_type<>'rental' OR EXISTS (SELECT 1 FROM locker_rentals l WHERE l.id=s.owner_id
        AND l.locker_id=anchor AND l.character_id=cid AND l.expires_at>NOW())) FOR UPDATE;
    IF capacity IS NULL OR src=dst OR LEAST(src,dst)<0 OR GREATEST(src,dst)>=LEAST(50,capacity) OR n<1
      THEN ROLLBACK; LEAVE tx; END IF;
    SELECT item_id,quantity,max_stack INTO a,q,lim FROM storage_items JOIN items ON items.id=item_id
      WHERE storage_id=sid AND slot=src FOR UPDATE;
    SELECT item_id,quantity INTO b,r FROM storage_items WHERE storage_id=sid AND slot=dst FOR UPDATE;
    IF a IS NULL OR a<>expected OR n>q OR n>lim OR (a=b AND n+r>lim) OR (a<>b AND n<>q)
      THEN ROLLBACK; LEAVE tx; END IF;
    IF b IS NOT NULL AND b<>a THEN
        UPDATE storage_items SET item_id=b,quantity=r WHERE storage_id=sid AND slot=src;
        UPDATE storage_items SET item_id=a,quantity=q WHERE storage_id=sid AND slot=dst;
    ELSE
        IF q=n THEN DELETE FROM storage_items WHERE storage_id=sid AND slot=src;
        ELSE UPDATE storage_items SET quantity=q-n WHERE storage_id=sid AND slot=src; END IF;
        IF b IS NULL THEN INSERT INTO storage_items(storage_id,slot,item_id,quantity) VALUES(sid,dst,a,n);
        ELSE UPDATE storage_items SET quantity=r+n WHERE storage_id=sid AND slot=dst; END IF;
    END IF;
    COMMIT;
    SET success=1;
END//

-- from_bag=1: src is a bag slot. Otherwise src is the stable world drop ID.
-- Serialize spatial placement, even for two players sharing the same ground.
CREATE OR REPLACE PROCEDURE Econ_MoveGround(IN cid INT, IN from_bag INT, IN src INT, IN dst INT,
    IN expected INT, IN n INT, IN px DOUBLE, IN py DOUBLE, IN pz DOUBLE, IN pint INT, IN vw INT,
    IN ttl INT, OUT success INT, OUT changed_id BIGINT)
tx: BEGIN
    DECLARE a,b,q,r,lim,oldslot,owner,allowed,locked_id,active_count INT;
    DECLARE other BIGINT;
    DECLARE expiry DATETIME;
    DECLARE x,y,z DOUBLE;
    DECLARE EXIT HANDLER FOR SQLEXCEPTION BEGIN ROLLBACK; SET success=0; RESIGNAL; END;
    SET success=0;
    SET changed_id=0;
    START TRANSACTION;
    SELECT id INTO locked_id FROM characters WHERE id=cid FOR UPDATE;
    IF locked_id IS NULL OR dst NOT BETWEEN -1 AND 49 OR n<1 THEN ROLLBACK; LEAVE tx; END IF;
    SELECT COUNT(*) INTO active_count FROM dropped_items WHERE expires_at>NOW() FOR UPDATE;
    IF from_bag=1 THEN
        SELECT item_id,quantity,max_stack,droppable INTO a,q,lim,allowed
          FROM character_inventory JOIN items ON items.id=item_id WHERE character_id=cid AND slot=src FOR UPDATE;
        SET x=px,y=py,z=pz,owner=cid,expiry=DATE_ADD(NOW(),INTERVAL ttl MINUTE);
    ELSE
        SELECT item_id,quantity,max_stack,slot_index,dropped_by_char_id,expires_at,pos_x,pos_y,pos_z
          INTO a,q,lim,oldslot,owner,expiry,x,y,z FROM dropped_items d JOIN items i ON i.id=d.item_id
          WHERE d.id=src AND interior=pint AND virtual_world=vw AND expires_at>NOW()
          AND POW(pos_x-px,2)+POW(pos_y-py,2)+POW(pos_z-pz,2)<=6.25 FOR UPDATE;
        SET allowed=1;
    END IF;
    IF a IS NULL OR allowed<>1 OR a<>expected OR n>q OR n>lim OR oldslot=dst THEN ROLLBACK; LEAVE tx; END IF;
    IF dst=-1 THEN
        SELECT MIN(slot_index) INTO dst FROM dropped_items WHERE interior=pint AND virtual_world=vw
          AND expires_at>NOW() AND item_id=a AND quantity+n<=lim
          AND POW(pos_x-px,2)+POW(pos_y-py,2)+POW(pos_z-pz,2)<=6.25;
        IF dst IS NULL THEN
            SELECT MIN(seq) INTO dst FROM seq_0_to_49 WHERE NOT EXISTS (
              SELECT 1 FROM dropped_items WHERE interior=pint AND virtual_world=vw AND slot_index=seq
              AND expires_at>NOW() AND POW(pos_x-x,2)+POW(pos_y-y,2)+POW(pos_z-z,2)<=25);
        END IF;
    END IF;
    IF dst IS NULL THEN ROLLBACK; LEAVE tx; END IF;
    SELECT id,item_id,quantity INTO other,b,r FROM dropped_items WHERE interior=pint AND virtual_world=vw
      AND slot_index=dst AND expires_at>NOW()
      AND POW(pos_x-px,2)+POW(pos_y-py,2)+POW(pos_z-pz,2)<=6.25 ORDER BY id LIMIT 1 FOR UPDATE;
    IF b IS NULL AND EXISTS (SELECT 1 FROM dropped_items WHERE interior=pint AND virtual_world=vw
      AND expires_at>NOW() AND slot_index=dst AND POW(pos_x-x,2)+POW(pos_y-y,2)+POW(pos_z-z,2)<=25)
      THEN ROLLBACK; LEAVE tx; END IF;
    IF b IS NOT NULL AND b<>a THEN
        IF from_bag=1 OR n<>q THEN ROLLBACK; LEAVE tx; END IF;
        UPDATE dropped_items SET slot_index=oldslot WHERE id=other;
        UPDATE dropped_items SET slot_index=dst WHERE id=src;
        SET changed_id=other;
    ELSEIF from_bag=0 AND n=q AND b IS NULL THEN
        UPDATE dropped_items SET slot_index=dst WHERE id=src;
        SET changed_id=src;
    ELSE
        IF r+n>lim OR (b IS NULL AND (active_count>=256 OR
          (SELECT COUNT(*) FROM dropped_items WHERE dropped_by_char_id=owner AND expires_at>NOW())>=50))
          THEN ROLLBACK; LEAVE tx; END IF;
        IF from_bag=1 THEN
            IF n=q THEN DELETE FROM character_inventory WHERE character_id=cid AND slot=src;
            ELSE UPDATE character_inventory SET quantity=q-n WHERE character_id=cid AND slot=src; END IF;
            CALL Econ_InventoryCash(cid,-n,0,a,1);
            INSERT INTO audit_logs(category,action,actor_char_id,summary)
              VALUES('inventory','drop',cid,CONCAT('Drop #',a,' x',n,' slot ',dst));
        ELSEIF n=q THEN DELETE FROM dropped_items WHERE id=src;
        ELSE UPDATE dropped_items SET quantity=q-n WHERE id=src; END IF;
        IF b IS NULL THEN
            INSERT INTO dropped_items(slot_index,item_id,quantity,dropped_by_char_id,pos_x,pos_y,pos_z,interior,virtual_world,expires_at)
              VALUES(dst,a,n,owner,x,y,z,pint,vw,expiry);
            SET changed_id=LAST_INSERT_ID();
        ELSE
            UPDATE dropped_items SET quantity=r+n WHERE id=other;
            SET changed_id=other;
        END IF;
    END IF;
    COMMIT;
    SET success=1;
END//
DELIMITER ;
