#if defined _SRC_INVENTORY_CATALOG_INC
    #endinput
#endif
#define _SRC_INVENTORY_CATALOG_INC

// Katalog Item Dinamis dari MariaDB (`items`) + whitelist nama file ikon.
// 1 sumber kebenaran tunggal: DB `items` dimuat saat OnGameModeInit dan dikirim via `inv:catalog`.

enum E_ITEM_DEF
{
    bool:eItemExists,
    eItemId,
    eItemCode[33],
    eItemName[49],
    eItemCategory[25],
    eItemMaxStack,
    eItemWeightGram,
    eItemIconFile[65],
    eItemWorldModel,
    eItemDesc[129],
    bool:eItemDroppable,
    bool:eItemStorable,
    Float:eItemHeal,
    Float:eItemArmour,
    eItemHunger,
    eItemThirst,
    eItemStressRelief
};

new gItemCatalog[INV_MAX_CATALOG][E_ITEM_DEF];

stock bool:Inv_IsValidIconFilename(const file[])
{
    new len = strlen(file);
    if (len < 5 || len > 60)
    {
        return false;
    }
    // Harus diakhiri .png dan hanya berisi huruf/angka/'_'/'-'/'.' (anti path traversal)
    if (strcmp(file[len - 4], ".png", true) != 0)
    {
        return false;
    }
    for (new i = 0; i < len; i++)
    {
        new c = file[i];
        new bool:ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
        if (!ok)
        {
            return false;
        }
        if (c == '.' && i + 1 < len && file[i + 1] == '.')
        {
            return false;
        }
    }
    return true;
}

stock Inv_RegisterCatalogItem(
    id,
    const code[],
    const name[],
    const category[],
    maxStack,
    weightGram,
    const iconFile[],
    worldModel,
    const desc[],
    bool:droppable,
    bool:storable,
    Float:heal,
    Float:armour,
    hunger = 0,
    thirst = 0,
    stressRelief = 0
)
{
    if (id <= 0 || id >= INV_MAX_CATALOG)
    {
        return 0;
    }
    if (maxStack < 1) maxStack = 1;
    if (maxStack > INV_MAX_SLOT_QTY) maxStack = INV_MAX_SLOT_QTY;
    if (weightGram < 0) weightGram = 0;

    gItemCatalog[id][eItemExists] = true;
    gItemCatalog[id][eItemId] = id;
    Inv_SanitizeText(code, gItemCatalog[id][eItemCode], 33);
    Inv_SanitizeText(name, gItemCatalog[id][eItemName], 49);
    Inv_SanitizeText(category, gItemCatalog[id][eItemCategory], 25);
    gItemCatalog[id][eItemMaxStack] = maxStack;
    gItemCatalog[id][eItemWeightGram] = weightGram;
    if (Inv_IsValidIconFilename(iconFile))
    {
        format(gItemCatalog[id][eItemIconFile], 65, "%s", iconFile);
    }
    else
    {
        gItemCatalog[id][eItemIconFile][0] = '\0';
    }
    gItemCatalog[id][eItemWorldModel] = (worldModel > 0) ? worldModel : 1279;
    Inv_SanitizeText(desc, gItemCatalog[id][eItemDesc], 129);
    gItemCatalog[id][eItemDroppable] = droppable;
    gItemCatalog[id][eItemStorable] = storable;
    gItemCatalog[id][eItemHeal] = heal;
    gItemCatalog[id][eItemArmour] = armour;
    gItemCatalog[id][eItemHunger] = hunger;
    gItemCatalog[id][eItemThirst] = thirst;
    gItemCatalog[id][eItemStressRelief] = stressRelief;
    return 1;
}

// Fallback awal sebelum DB terhubung (segera ditimpa oleh Inv_LoadCatalogFromDb)
stock Inv_InitCatalogDefaults()
{
    for (new i = 0; i < INV_MAX_CATALOG; i++)
    {
        gItemCatalog[i][eItemExists] = false;
        gItemCatalog[i][eItemId] = 0;
    }

    Inv_RegisterCatalogItem(1, "water_bottle",   "Air Mineral",         "consumable", 10,  250, "water.png",          1484,  "Menyegarkan dahaga (+5 HP, +35 Haus, -5 Stres).", true, true,  5.0,  0.0,  0, 35, 5);
    Inv_RegisterCatalogItem(2, "fried_rice",     "Nasi Goreng",         "consumable", 10,  350, "burger.png",         2768,  "Makanan hangat mengenyangkan (+10 HP, +40 Lapar, -5 Stres).", true, true, 10.0,  0.0, 40,  0, 5);
    Inv_RegisterCatalogItem(3, "medkit",         "Kotak P3K",           "medical",     5,  600, "medikit.png",        11738, "Memulihkan luka berat (+50 HP).", true, true, 50.0,  0.0,  0,  0, 0);
    Inv_RegisterCatalogItem(4, "kevlar_vest",    "Rompi Anti Peluru",   "armor",       2, 2500, "armour.png",         1242,  "Menambah pelindung tubuh (+50 Armor).", true, true,  0.0, 50.0,  0,  0, 0);
    Inv_RegisterCatalogItem(5, "sprunk_can",     "Minuman Soda Sprunk", "consumable", 10,  330, "sprunk.png",         1546,  "Minuman kaleng dingin (+5 HP, +45 Haus, -5 Stres).", true, true,  5.0,  0.0,  0, 45, 5);
    Inv_RegisterCatalogItem(6, "chicken_burger", "Burger Ayam",         "consumable", 10,  300, "burger_chicken.png", 2703,  "Burger renyah cepat saji (+12 HP, +45 Lapar, -5 Stres).", true, true, 12.0,  0.0, 45,  0, 5);
    Inv_RegisterCatalogItem(7, "bandage",        "Perban Medis",        "medical",    10,  150, "bandage.png",        11736, "Pertolongan pertama luka ringan (+20 HP).", true, true, 20.0,  0.0,  0,  0, 0);
    Inv_RegisterCatalogItem(8, "repair_kit",     "Kotak Perkakas",      "tool",        3, 1500, "advancedkit.png",    19921, "Peralatan perbaikan dasar kendaraan.", true, true,  0.0,  0.0,  0,  0, 0);
    Inv_RegisterCatalogItem(9,  "batu_kotor",    "Batu Kotor",          "material",   25,  400, "",                    3930, "Batu mentah hasil tambang. Cuci di sungai tambang sebelum dilebur.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(10, "batu_bersih",   "Batu Bersih",         "material",   25,  350, "",                    3930, "Batu tambang bersih siap dilebur di tungku peleburan.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(11, "bijih_besi",    "Besi Olahan",         "material",   25,  350, "",                    1279, "Hasil peleburan bijih tambang. Jual di Pasar Hasil Tambang.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(12, "bijih_emas",    "Emas Murni",          "material",   25,  250, "",                    1279, "Logam mulia langka hasil peleburan. Nilai jual tinggi di Pasar Tambang.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(13, "kayu_log",      "Kayu Mentah",         "material",   20,  600, "",                    1463, "Batang kayu hasil tebangan. Gergaji dan kemas di pos Tukang Kayu.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(14, "kayu_kemas",    "Kayu Kemas",          "material",   20,  450, "",                    1463, "Kayu olahan siap dijual di Pasar Kayu Kemas.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(15, "kanabis_mentah","Daun Kanabis",        "illegal",    25,  200, "",                   19473, "Tanaman ilegal mentah dari ladang tersembunyi.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(16, "kanabis_olah",  "Paket Kanabis",       "illegal",    25,  150, "",                    1279, "Barang terlarang siap jual di Pengepul Pasar Gelap.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(17, "uranium_mentah","Bijih Uranium",       "illegal",    20,  500, "",                    3632, "Material radioaktif ilegal mentah.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(18, "uranium_olah",  "Kapsul Uranium",      "illegal",    20,  350, "",                    1279, "Kapsul uranium terlarang bernilai tinggi di Pasar Gelap.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(19, "daging_rusa",   "Daging Rusa",         "material",   20,  400, "",                    2804, "Hasil buruan hutan. Jual legal di Pasar #4.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(20, "kulit_rusa",    "Kulit Rusa",          "material",   20,  300, "",                    1279, "Kulit hasil berburu bernilai tinggi. Jual di Pasar #4.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(21, "komponen_bengkel","Komponen Bengkel",  "tool",       50,  150, "",                   19627, "Suku cadang mekanik untuk perbaikan & pengecatan kendaraan.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(22, "card_ktp",      "Kartu Tanda Penduduk (KTP)", "document", 1, 10, "",                 1581, "Kartu identitas resmi Kota Impian. Gunakan untuk memperlihatkan ke sekitar.", false, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(23, "card_sim",      "Surat Izin Mengemudi (SIM)", "document", 1, 10, "",                 1581, "Kartu SIM resmi SAPD Kota Impian. Gunakan untuk memperlihatkan ke sekitar.", false, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(24, "card_bpjs",     "Kartu Kesehatan (BPJS)",     "document", 1, 10, "",                 1581, "Kartu jaminan kesehatan resmi EMS. Gunakan untuk memperlihatkan ke sekitar.", false, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(25, "card_hunt",     "Kartu Lisensi Berburu",      "document", 1, 10, "",                 1581, "Kartu lisensi berburu resmi Pemerintah. Gunakan untuk memperlihatkan.", false, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(26, "jerigen_kosong","Jerigen Kosong",             "tool",     3, 500, "",                1650, "Jerigen kosong. Isi di mesin pompa SPBU melalui Otot Mata.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(27, "jerigen_bensin","Jerigen Bensin",             "tool",     3, 2500, "",               1650, "Jerigen berisi BBM darurat (+40% BBM ke kendaraan terdekat).", true, true, 0.0, 0.0, 0, 0, 0);

    // Fallback Komoditas Fase 3B-1 (6 Pekerjaan Utama — sinkron 1:1 dengan 015 & 020 SQL)
    Inv_RegisterCatalogItem(56, "tandan_sawit",  "Tandan Buah Sawit",  "material",   20, 600, "",            1463,  "Buah kelapa sawit segar hasil perkebunan.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(57, "minyak_sawit",  "Minyak Sawit Kemas", "material",   20, 450, "",            1650,  "Hasil olahan kelapa sawit siap jual di Pasar.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(59, "ayam_hidup",    "Ayam Hidup",         "material",   15, 650, "",            16776, "Ayam hidup dari peternakan. Bawa ke tempat potong ayam.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(60, "ayam_potong",   "Ayam Potong",        "material",   20, 450, "venison.png", 2804,  "Daging ayam potongan siap dikemas atau dimasak.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(61, "ayam_kemas",    "Ayam Kemas",         "material",   20, 400, "paperbag.png",2768,  "Ayam kemasan higienis siap jual di Pasar Kota.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(62, "bulu_ayam",     "Bulu Ayam",          "material",   30, 100, "",            19517, "Hasil sampingan pemotongan ayam untuk bahan kerajinan.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(63, "susu_fresh",    "Susu Segar",         "material",   20, 400, "water.png",   19569, "Susu mentah hasil perahan sapi peternakan.", true, true, 0.0, 0.0, 0, 20, 0);
    Inv_RegisterCatalogItem(64, "susu_murni",    "Susu Murni",         "consumable", 20, 350, "water.png",   19570, "Susu murni pasteurisasi siap minum atau olah.", true, true, 5.0, 0.0, 5, 35, 5);
    Inv_RegisterCatalogItem(65, "susu_olahan",   "Susu Olahan Kemas",  "consumable", 20, 350, "water.png",   19570, "Produk susu olahan siap jual di Pasar Kota.", true, true, 8.0, 0.0, 10, 40, 8);
    Inv_RegisterCatalogItem(74, "pure_oil",      "Minyak Mentah",      "material",   20, 600, "",            3632,  "Minyak bumi mentah dari sumur kilang Oilman.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(75, "petrol",        "Petrol Olahan",      "material",   20, 450, "",            19621, "Hasil penyulingan minyak siap jual di Pasar.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(76, "gas_tabung",    "Tabung Gas Industri","material",   15, 700, "",            1650,  "Tabung gas hasil kilang untuk Pasar Gas Kota.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(77, "benang",        "Gulungan Benang",    "material",   30, 120, "",            1902,  "Bahan dasar benang untuk pekerjaan Penjahit.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(78, "kain",          "Lembaran Kain",      "material",   25, 250, "",            11747, "Kain hasil pintalan siap dijahit menjadi pakaian.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(79, "pakaian_jadi",  "Pakaian Jadi",       "material",   20, 350, "paperbag.png",2399,  "Pakaian hasil jahitan siap jual di Pasar Tekstil.", true, true, 0.0, 0.0, 0, 0, 0);

    // Fallback Komoditas Fase 3C (Petani, Nelayan, Recycler, Mixer — sinkron 1:1 dengan 021 SQL)
    Inv_RegisterCatalogItem(50, "bibit_padi",    "Bibit Padi",            "material", 30,  100, "",              2663,  "Bibit padi siap tanam di lahan pertanian.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(51, "bibit_cabe",    "Bibit Cabe",            "material", 30,  100, "",              2663,  "Bibit cabai siap tanam di lahan pertanian.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(52, "bibit_tebu",    "Bibit Tebu",            "material", 30,  100, "",              2663,  "Bibit tebu siap tanam di lahan pertanian.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(53, "padi",          "Padi Panen",            "material", 25,  300, "",               804,  "Hasil panen padi. Setor ke Lumbung atau jual di Pasar.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(54, "cabe",          "Cabai Segar",           "material", 25,  200, "",              2253,  "Hasil panen cabai segar untuk Lumbung atau Pasar.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(55, "tebu",          "Batang Tebu",           "material", 25,  350, "",               806,  "Hasil panen tebu untuk Lumbung atau Pasar.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(58, "sampah_makanan","Sampah Makanan",        "material", 25,  200, "garbage.png",   2840,  "Limbah organik untuk didaur ulang.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(68, "pancingan",     "Alat Pancing",          "tool",      2,  800, "",             18632,  "Joran pancing lengkap untuk memancing di laut/danau.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(69, "umpan_ikan",    "Umpan Pancing",         "material", 50,   40, "",              1603,  "Umpan pancing untuk menangkap ikan.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(70, "ikan_laut",     "Ikan Laut Segar",       "material", 20,  400, "",             19630,  "Hasil tangkapan ikan laut siap jual di Pasar Ikan.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(71, "ikan_tawar",    "Ikan Air Tawar",        "material", 20,  350, "",              1599,  "Hasil pancingan air tawar untuk Pasar Ikan.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(72, "ikan_hiu",      "Ikan Hiu",              "illegal",   5, 1800, "",              1608,  "Tangkapan satwa laut langka bernilai tinggi.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(73, "penyu",         "Penyu Langka",          "illegal",   5, 1500, "",              1609,  "Satwa laut langka dilindungi.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(81, "botol_bekas",   "Botol Bekas",           "material", 30,  150, "garbage.png",  19570,  "Rongsokan botol untuk didaur ulang di Recycler.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(82, "plastik_bekas", "Plastik Daur Ulang",    "material", 30,  150, "garbage.png",   1264,  "Bahan plastik olahan hasil mesin daur ulang.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(83, "kaca_bekas",    "Kaca Daur Ulang",       "material", 30,  200, "scrapmetal.png",1649,  "Material kaca hasil daur ulang untuk Pasar.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(84, "karet_mentah",  "Karet Mentah",          "material", 30,  220, "scrapmetal.png",1316,  "Bahan karet hasil daur ulang untuk Pasar.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(111,"beton_campuran","Adonan Beton Siap Cor", "material", 20,  500, "scrapmetal.png",2912,  "Adonan beton mutu tinggi hasil racikan Batching Plant Mixer.", true, true, 0.0, 0.0, 0, 0, 0);

    Inv_RegisterCatalogItem(INV_ITEM_CASH, "cash", "Uang Tunai", "currency", 1000000000, 0, "money.png", 1212, "Uang tunai yang dibawa karakter.", true, true, 0.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(INV_ITEM_RED_MONEY, "red_money", "Uang Kotor (RedMoney)", "illegal", 10000000, 0, "black_money.png", 1212, "Uang hasil tindak kriminal ilegal. Cuci di lokasi rahasia (/cuciuang).", true, true, 0.0, 0.0, 0, 0, 0);
}

stock Inv_LoadCatalogFromDb()
{
    if (!Db_IsConnected())
    {
        print("[INV][CAT] DB belum terhubung; memakai katalog fallback sementara.");
        return 0;
    }

    mysql_tquery(
        gDbHandle,
        "SELECT id, code, display_name, category, max_stack, weight_gram, icon_file, world_model, description, droppable, storable, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief FROM items ORDER BY id ASC",
        "OnInvCatalogLoaded", ""
    );
    return 1;
}

forward OnInvCatalogLoaded();
public OnInvCatalogLoaded()
{
    new rows = cache_num_rows();
    if (rows <= 0)
    {
        print("[INV][CAT] PERINGATAN: Tabel `items` kosong; mempertahankan katalog default.");
        return 1;
    }

    for (new i = 0; i < INV_MAX_CATALOG; i++)
    {
        gItemCatalog[i][eItemExists] = false;
        gItemCatalog[i][eItemId] = 0;
    }

    new loaded = 0;
    new code[33], name[49], category[25], iconFile[65], desc[129];
    for (new r = 0; r < rows; r++)
    {
        new id = 0, maxStack = 1, weightGram = 250, worldModel = 1279, droppable = 1, storable = 1;
        new Float:heal = 0.0, Float:armour = 0.0, Float:hunger = 0.0, Float:thirst = 0.0, Float:stress = 0.0;

        cache_get_value_name_int(r, "id", id);
        cache_get_value_name(r, "code", code, sizeof(code));
        cache_get_value_name(r, "display_name", name, sizeof(name));
        cache_get_value_name(r, "category", category, sizeof(category));
        cache_get_value_name_int(r, "max_stack", maxStack);
        cache_get_value_name_int(r, "weight_gram", weightGram);
        cache_get_value_name(r, "icon_file", iconFile, sizeof(iconFile));
        cache_get_value_name_int(r, "world_model", worldModel);
        cache_get_value_name(r, "description", desc, sizeof(desc));
        cache_get_value_name_int(r, "droppable", droppable);
        cache_get_value_name_int(r, "storable", storable);
        cache_get_value_name_float(r, "heal_amount", heal);
        cache_get_value_name_float(r, "armour_amount", armour);
        cache_get_value_name_float(r, "hunger_amount", hunger);
        cache_get_value_name_float(r, "thirst_amount", thirst);
        cache_get_value_name_float(r, "stress_relief", stress);

        if (Inv_RegisterCatalogItem(
            id, code, name, category, maxStack, weightGram, iconFile, worldModel, desc,
            droppable != 0, storable != 0,
            heal, armour, floatround(hunger), floatround(thirst), floatround(stress)
        ))
        {
            loaded++;
        }
    }

    printf("[INV][CAT] Katalog item dimuat dari MariaDB (%d item).", loaded);

    // Pastikan item Jerigen Kosong (#26) & Jerigen Bensin (#27) selalu tersedia (idempoten)
    if (!gItemCatalog[INV_ITEM_JERIGEN_KOSONG][eItemExists])
    {
        Inv_RegisterCatalogItem(INV_ITEM_JERIGEN_KOSONG, "jerigen_kosong", "Jerigen Kosong", "tool", 3, 500, "", 1650,
            "Jerigen kosong. Isi di mesin pompa SPBU melalui Otot Mata.", true, true, 0.0, 0.0, 0, 0, 0);
        if (Db_IsConnected())
        {
            mysql_tquery(gDbHandle,
                "INSERT IGNORE INTO items (id, code, display_name, category, max_stack, weight_gram, icon_file, world_model, description, droppable, storable, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief) VALUES (26,'jerigen_kosong','Jerigen Kosong','tool',3,500,'',1650,'Jerigen kosong. Isi di mesin pompa SPBU melalui Otot Mata.',1,1,0,0,0,0,0)");
        }
    }
    if (!gItemCatalog[INV_ITEM_JERIGEN_BENSIN][eItemExists])
    {
        Inv_RegisterCatalogItem(INV_ITEM_JERIGEN_BENSIN, "jerigen_bensin", "Jerigen Bensin", "tool", 3, 2500, "", 1650,
            "Jerigen berisi BBM darurat (+40% BBM ke kendaraan terdekat).", true, true, 0.0, 0.0, 0, 0, 0);
        if (Db_IsConnected())
        {
            mysql_tquery(gDbHandle,
                "INSERT IGNORE INTO items (id, code, display_name, category, max_stack, weight_gram, icon_file, world_model, description, droppable, storable, heal_amount, armour_amount, hunger_amount, thirst_amount, stress_relief) VALUES (27,'jerigen_bensin','Jerigen Bensin','tool',3,2500,'',1650,'Jerigen berisi BBM darurat (+40% BBM ke kendaraan terdekat).',1,1,0,0,0,0,0)");
        }
    }

    // Setelah katalog siap, muat drop aktif, loker stasioner, dan warung dari DB
    CallLocalFunction("Drop_InitFromDb", "");
    CallLocalFunction("Storage_InitFromDb", "");
    CallLocalFunction("Shop_InitFromDb", "");
    return 1;
}

stock Inv_SendCatalogToCef(playerid)
{
    if (!Inv_HasPanel(playerid))
    {
        return 0;
    }

    // Kirim katalog dalam potongan <= 2200 byte/chunk agar aman terhadap batas 4096 byte omp-cef v1.4.1
    // (mendukung 101..255 item penuh tanpa pemotongan string).
    static payload[2400];
    new entry[320];
    new bool:isFirst = true;
    payload[0] = '\0';

    for (new id = 1; id < INV_MAX_CATALOG; id++)
    {
        if (!gItemCatalog[id][eItemExists])
        {
            continue;
        }
        new bool:isUsable = (gItemCatalog[id][eItemHeal] > 0.0
            || gItemCatalog[id][eItemArmour] > 0.0
            || gItemCatalog[id][eItemHunger] > 0
            || gItemCatalog[id][eItemThirst] > 0
            || gItemCatalog[id][eItemStressRelief] > 0
            || !strcmp(gItemCatalog[id][eItemCode], "repair_kit", true)
            || !strcmp(gItemCatalog[id][eItemCode], "jerigen_bensin", true)
            || !strcmp(gItemCatalog[id][eItemCategory], "document", true));
        format(entry, sizeof(entry), "%d~%s~%s~%s~%d~%d~%s~%s~%d~%d~%d",
            id,
            gItemCatalog[id][eItemCode],
            gItemCatalog[id][eItemName],
            gItemCatalog[id][eItemCategory],
            gItemCatalog[id][eItemMaxStack],
            gItemCatalog[id][eItemWeightGram],
            gItemCatalog[id][eItemIconFile],
            gItemCatalog[id][eItemDesc],
            gItemCatalog[id][eItemDroppable] ? 1 : 0,
            gItemCatalog[id][eItemStorable] ? 1 : 0,
            isUsable ? 1 : 0
        );

        new needLen = strlen(entry) + (payload[0] == '\0' ? 0 : 1);
        if (payload[0] != '\0' && (strlen(payload) + needLen + 4) >= sizeof(payload))
        {
            CEF_EmitEvent(playerid, Inv_Browser(playerid), "inv:catalog_chunk", CEF_BOOL(isFirst), CEF_BOOL(false), CEF_STR(payload));
            isFirst = false;
            payload[0] = '\0';
        }

        if (payload[0] != '\0')
        {
            strcat(payload, "|", sizeof(payload));
        }
        strcat(payload, entry, sizeof(payload));
    }

    CEF_EmitEvent(playerid, Inv_Browser(playerid), "inv:catalog_chunk", CEF_BOOL(isFirst), CEF_BOOL(true), CEF_STR(payload));
    return 1;
}
