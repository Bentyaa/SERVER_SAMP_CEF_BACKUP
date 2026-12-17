// Run from repository root. Pipe stdout into a fresh, disposable MariaDB schema.
// Does not connect to any database. Every check must return PASS.
import { readFileSync } from 'node:fs';
import assert from 'node:assert/strict';
const read = (file) => readFileSync(file, 'utf8').replaceAll('\r', '');
const sv = 'server/src/',
  si = sv + 'inventory/';
const opts = {
  charId: 1,
  userId: 1,
  amount: 500,
  lockerId: 7,
  cleanType: 'locker_rent',
  cleanCounter: 'Locker',
  cleanReason: 'test',
  summary: 'test',
  'rentalDays * 24': 24,
  'gInvPlayer[playerid][invLockerId]': 7,
  storageId: '@lease',
  invSlot: 49,
  stSlot: 4,
  targetSlot: 4,
  itemId: 1,
  INV_MAX_SLOTS: 50,
  INV_MAX_WEIGHT_GRAM: 85000,
  shopItemId: 1,
  shopId: 1,
  dstSlot: 49,
  qty: 4,
  expectedItemId: 1,
  expectedUnitPrice: 25,
  ECON_MAX_TX_AMOUNT: 1000000,
  maxInvWeightGram: 85000,
  dropId: 1,
};
function template(file, marker, n) {
  const s = read(file)
    .split(marker)[1]
    .split('"ROLLBACK;START TRANSACTION;"')[1]
    .split(/\n\s*\);/)[0];
  const t = 'ROLLBACK;START TRANSACTION;' + [...s.matchAll(/"([^"]+)"/g)].map((m) => m[1]).join('');
  const args = s
    .slice(s.lastIndexOf('"') + 1)
    .trim()
    .slice(1)
    .split(',')
    .map((x) => x.trim());
  assert.equal((t.match(/%[de]/g) || []).length, args.length);

  assert.equal(t.split(';').length - 1, n);
  return (override = {}) => {
    let i = 0;
    return (
      t.replace(/%[de]/g, () => {
        const name = args[i++],
          v = override[name] ?? opts[name];
        assert.notEqual(v, undefined, name);
        return v;
      }) + '\n'
    );
  };
}
const e = sv + 'economy/economy_api.inc',
  st = si + 'storage_system.inc';
const rent = template(e, 'if (lockerId > 0)', 10),
  buy = template(e, 'stock bool:Econ_BuildShopGrantQuery', 24),
  deposit = template(st, 'stock bool:Storage_Deposit', 24),
  withdraw = template(st, 'stock bool:Storage_Withdraw', 24),
  pickup = template(si + 'drop_system.inc', 'stock bool:Drop_ExecutePickup', 24);
const migration = read('server/sql/022_locker_rentals.sql');
const baseline = read('server/sql/003b_inventory_storage_shop.sql');
let sql =
  `CREATE TABLE users(id INT UNSIGNED PRIMARY KEY);
CREATE TABLE characters(id INT UNSIGNED PRIMARY KEY,cash INT,bank INT,payday_accrued INT);
CREATE TABLE items(id SMALLINT UNSIGNED PRIMARY KEY,weight_gram INT,max_stack INT,storable INT);
CREATE TABLE shop_items(id INT,shop_id INT,item_id INT,price INT,stock INT);
CREATE TABLE character_inventory(character_id INT,slot INT,item_id INT,quantity INT,PRIMARY KEY(character_id,slot));
CREATE TABLE dropped_items(id INT AUTO_INCREMENT PRIMARY KEY,item_id INT,quantity INT,expires_at DATETIME,dropped_by_char_id INT,pos_x DOUBLE,pos_y DOUBLE,pos_z DOUBLE,interior INT,virtual_world INT);
CREATE TABLE audit_logs(category TEXT,action TEXT,actor_user_id INT,actor_char_id INT,target_user_id INT,target_char_id INT,summary TEXT);
CREATE TABLE bank_transactions(tx_type TEXT,wallet TEXT,owner_char_id INT,from_char_id INT,to_char_id INT,amount INT,fee INT,balance_after INT,counterparty_name TEXT,note TEXT);
` +
  baseline
    .slice(
      baseline.indexOf('CREATE TABLE IF NOT EXISTS storages'),
      baseline.indexOf('CREATE TABLE IF NOT EXISTS storage_items'),
    )
    .split(';')[0] +
  ';\n' +
  migration +
  migration +
  `
CREATE TABLE storage_items(storage_id INT,slot INT,item_id INT,quantity INT,PRIMARY KEY(storage_id,slot));
INSERT INTO characters VALUES(1,3000,0,0),(2,1500,0,0),(3,0,0,0);
INSERT INTO storages(id,owner_type,owner_id) VALUES(7,'shared_locker',7);
INSERT INTO shop_items VALUES(1,1,1,25,5);
INSERT INTO items VALUES(1,500,20,1),(2,500,20,1);
INSERT INTO dropped_items(id,item_id,quantity,expires_at) VALUES(1,1,6,NOW()+INTERVAL 1 HOUR);
`;
sql += `
ALTER TABLE items ADD code VARCHAR(32),ADD display_name VARCHAR(48),ADD category VARCHAR(24),ADD icon_file VARCHAR(64),ADD world_model INT,ADD description VARCHAR(128),ADD droppable INT DEFAULT 1;
CREATE TABLE gudangs(id INT,name VARCHAR(48),pos_x DOUBLE,pos_y DOUBLE,pos_z DOUBLE,ext_interior INT,ext_vw INT,owner_char_id INT,rent_expires_at DATETIME);
INSERT INTO gudangs VALUES (7,'Gudang Willowfield',2075,-2033,13,0,0,NULL,NULL);
`;
const cashMigration=read('server/sql/023_cash_lockers.sql');
sql += cashMigration + cashMigration + read('server/sql/024_container_moves.sql');
const check = (x) => (sql += 'SELECT IF((' + x + "),'PASS','FAIL') AS test;\n");
const synced = () => check('NOT EXISTS(SELECT 1 FROM characters c WHERE cash<>(SELECT COALESCE(SUM(quantity),0) FROM character_inventory WHERE character_id=c.id AND item_id=112))');
synced();
check("(SELECT label='Willowfield' AND pos_x=2075 FROM storages WHERE id=7)");
sql += rent() + rent({ charId: 2 }) + rent({ charId: 3 });
sql += "SELECT s.id INTO @lease FROM storages s JOIN locker_rentals r ON s.owner_id=r.id WHERE s.owner_type='rental' AND r.character_id=1;\n";
check('(SELECT COUNT(*) FROM locker_rentals)=2 AND (SELECT COUNT(*) FROM storages)=3');
synced();
sql += buy();
synced();
check('@ok=1 AND (SELECT cash FROM characters WHERE id=1)=2400 AND (SELECT stock FROM shop_items)=1');
sql += buy();
check('@ok=0 AND (SELECT cash FROM characters WHERE id=1)=2400');
sql += deposit({ amount: 3 });
check('@ok=1 AND (SELECT quantity FROM storage_items WHERE storage_id=@lease)=3');
sql += withdraw({ amount: 1, charId: 2, targetSlot: 2 });
check('@ok=0');
sql +=
  'UPDATE locker_rentals SET expires_at=NOW() WHERE character_id=1;\n' +
  withdraw({ amount: 1 }) +
  deposit({ amount: 1 });
check('@ok=0 AND (SELECT quantity FROM storage_items WHERE storage_id=@lease)=3');
sql += rent() + rent() + withdraw({ amount: 1 });
check(
  '@ok=1 AND (SELECT quantity FROM storage_items WHERE storage_id=@lease)=2 AND (SELECT TIMESTAMPDIFF(SECOND,NOW(),expires_at) FROM locker_rentals WHERE character_id=1) BETWEEN 172797 AND 172800',
);
sql += pickup({ qty: 2, dstSlot: 3 });
check(
  '@ok=1 AND (SELECT quantity FROM dropped_items)=4 AND (SELECT quantity FROM character_inventory WHERE slot=3)=2',
);
sql += pickup({ qty: 4, dstSlot: 3 });
check(
  '@ok=1 AND (SELECT COUNT(*) FROM dropped_items)=0 AND (SELECT quantity FROM character_inventory WHERE slot=3)=6',
);
sql += 'UPDATE shop_items SET stock=-1;\n' + buy({ dstSlot: 0 });
check('@ok=1 AND (SELECT stock FROM shop_items)=-1');
sql += 'INSERT INTO character_inventory VALUES(1,6,2,1);\n' + buy({ dstSlot: 6 });
check('@ok=0 AND (SELECT cash FROM characters WHERE id=1)=1300');
sql += buy({ maxInvWeightGram: 1 });
check('@ok=0 AND (SELECT cash FROM characters WHERE id=1)=1300');
const move=template(si+'inventory_system.inc','public OnCefInvMove(',20);
sql += move({srcSlot:5,dstSlot:48,itemId:112,amount:1200});
check('@ok=1 AND (SELECT quantity FROM character_inventory WHERE character_id=1 AND slot=48)=1200');
sql += rent();
check('@ok=1 AND (SELECT quantity FROM character_inventory WHERE character_id=1 AND slot=48)=800');
synced();
sql += deposit({invSlot:48,itemId:112,amount:200,targetSlot:49});
check('@ok=1 AND (SELECT cash FROM characters WHERE id=1)=600');
sql += 'CALL Econ_MoveStorage(2,@lease,7,49,3,112,50,@ok);\n';
check('@ok=0');
sql += 'CALL Econ_MoveStorage(1,@lease,7,49,3,112,50,@ok);\n';
check('@ok=1 AND (SELECT quantity FROM storage_items WHERE storage_id=@lease AND slot=49)=150');
sql += withdraw({stSlot:3,itemId:112,amount:25,targetSlot:47});
check('@ok=1 AND (SELECT quantity FROM character_inventory WHERE character_id=1 AND slot=47)=25');
synced();
sql += 'CALL Econ_MoveGround(1,1,48,49,112,100,1,2,3,0,0,30,@ok,@did);\n';
check('@ok=1 AND (SELECT cash FROM characters WHERE id=1)=525');
sql += 'CALL Econ_MoveGround(1,0,@did,21,112,40,1,2,3,0,0,30,@ok,@split);\n';
check('@ok=1 AND (SELECT quantity FROM dropped_items WHERE slot_index=49)=60 AND (SELECT quantity FROM dropped_items WHERE slot_index=21)=40');
sql += pickup({dropId:'@split',itemId:112,qty:11,dstSlot:40});
check('@ok=1 AND (SELECT quantity FROM dropped_items WHERE slot_index=21)=29 AND (SELECT cash FROM characters WHERE id=1)=536');
synced();
sql += 'CALL Econ_GiveCash(1,2,300,@ok);\n';
check('@ok=1 AND (SELECT cash FROM characters WHERE id=1)=236');
synced();
sql += 'CALL Econ_GiveCash(1,2,300,@ok);\n';
check('@ok=0 AND (SELECT cash FROM characters WHERE id=1)=236');
const give=template(si+'inventory_system.inc','public OnCefInvGive(',23);
sql += give({firstLockId:1,secondLockId:2,srcCharId:1,dstCharId:2,slot:48,dstSlot:45,itemId:112,amount:20,'gPlayer[playerid][pUserId]':1,'gPlayer[targetid][pUserId]':2});
check('@ok=1 AND (SELECT cash FROM characters WHERE id=1)=216');
synced();
for (const kind of ['vehicle','rusun','glovebox','faction','family','house']) {
  sql += "INSERT INTO storages(owner_type,owner_id,max_slots) VALUES('"+kind+"',1,50);SET @sid=LAST_INSERT_ID();\n";
  sql += 'INSERT INTO storage_items VALUES(@sid,0,1,10),(@sid,9,2,1);CALL Econ_MoveStorage(1,@sid,0,0,49,1,4,@ok);\n';
  check('@ok=1 AND (SELECT quantity FROM storage_items WHERE storage_id=@sid AND slot=49)=4');
  sql += 'CALL Econ_MoveStorage(1,@sid,0,49,9,1,4,@ok);\n';
  check('@ok=1 AND (SELECT item_id FROM storage_items WHERE storage_id=@sid AND slot=49)=2');
  sql += 'CALL Econ_MoveStorage(1,@sid,0,9,0,1,4,@ok);\n';
  check('@ok=1 AND (SELECT quantity FROM storage_items WHERE storage_id=@sid AND slot=0)=10');
}
sql += 'UPDATE characters SET cash=cash+250 WHERE id=3;UPDATE characters SET bank=bank+30,cash=cash-30 WHERE id=3;\n';
synced();
sql += 'CALL Econ_MoveGround(1,0,@split,49,112,9,1,2,3,0,0,30,@ok,@merged);\n';
check('@ok=1 AND (SELECT quantity FROM dropped_items WHERE slot_index=49)=69');
sql += 'CALL Econ_MoveGround(1,0,@split,0,112,20,1,2,3,0,0,30,@ok,@moved);\n';
check('@ok=1 AND (SELECT quantity FROM dropped_items WHERE slot_index=0)=20');
sql += 'CALL Econ_MoveGround(1,0,@split,4,112,20,9,2,3,0,0,30,@ok,@moved);\n';
check('@ok=0 AND (SELECT SUM(quantity) FROM dropped_items)=89');
sql += 'INSERT INTO characters VALUES(4,100,0,0);\n';
synced();
process.stdout.write(sql);
