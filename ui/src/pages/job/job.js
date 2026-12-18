/**
 * Disnaker & Pasar Kota UI Controller — Kota Impian Roleplay (Fase M4 / BROWSER_ID_JOB = 1011)
 * - 100% Vanilla ES Modules, 0 innerHTML (murni createElement + textContent), 0 <select> native.
 * - Mendukung 2 mode dalam 1 panel ringan: "disnaker" & "pasar".
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const JOB_CATALOG = Object.freeze([
  {
    id: 1,
    key: "miner",
    name: "Penambang",
    tag: "Pekerjaan Inti · Fisik",
    summary: "Gali batuan di Gua Tambang Interior 10, cuci di sungai, lalu lebur menjadi Besi Olahan & Emas Murni.",
    payHint: "$140/Besi · $320/Emas (Pasar #3)",
    selectable: true,
    steps: [
      "Masuk Gua Tambang lewat pintu tambang, lalu tekan ALT + RMB / /tambang di batu (23 titik).",
      "Bawa 2x Batu Kotor ke Sungai Pencucian lalu tekan ALT + RMB / /cuci -> 2x Batu Bersih.",
      "Bawa 2x Batu Bersih ke Tungku Peleburan lalu tekan ALT + RMB / /lebur -> Besi / Emas.",
      "Jual hasil tambang di Pasar Hasil Tambang (#3) melalui ALT + RMB / /pasar.",
    ],
    gps: [
      { code: 1, label: "GPS Pintu Tambang" },
      { code: 2, label: "GPS Sungai Cuci" },
      { code: 3, label: "GPS Peleburan" },
      { code: 7, label: "GPS Pasar Tambang" },
    ],
  },
  {
    id: 2,
    key: "lumber",
    name: "Tukang Kayu",
    tag: "Pekerjaan Inti · Fisik",
    summary: "Tebang pohon di hutan bukit, olah dan kemas menjadi Kayu Kemas siap jual di Pasar Kayu.",
    payHint: "$165/Kayu Kemas (Pasar #6)",
    selectable: true,
    steps: [
      "Datangi hutan Tukang Kayu dan tekan ALT + RMB / /tebang di dekat 12 pohon.",
      "Bawa 2x Kayu Mentah ke pos Gergaji / Kemas Kayu lalu tekan ALT + RMB / /kemaskayu.",
      "Jual Kayu Kemas di Pasar Kayu Kemas (#6) melalui ALT + RMB / /pasar.",
    ],
    gps: [
      { code: 4, label: "GPS Area Tukang Kayu" },
      { code: 8, label: "GPS Pasar Kayu" },
    ],
  },
  {
    id: 3,
    key: "bus",
    name: "Supir Bus",
    tag: "Pekerjaan Inti · Transportasi",
    summary: "Kemudikan armada Bus Kota Impian di 3 rute resmi Terminal Desa (Bandara, Kantor Polisi, Rumah Sakit).",
    payHint: "$650 – $900 / Rute",
    selectable: true,
    steps: [
      "Datangi Terminal Bus Desa dan tekan ALT + RMB di rute pilihan (atau /mulaibus 1..3).",
      "Ikuti checkpoint halte demi halte, berhenti 3 detik di setiap halte penumpang.",
      "Kembali ke Terminal Desa untuk menerima upah tunai otomatis ($650–$900).",
    ],
    gps: [
      { code: 5, label: "GPS Terminal Bus" },
    ],
  },
  {
    id: 4,
    key: "butcher",
    name: "Pabrik Ayam",
    tag: "Pekerjaan Utama · Peternakan & Olahan",
    summary: "Tangkap ayam hidup di peternakan Red County, potong & bersihkan bulu, lalu kemas menjadi Ayam Kemas siap jual di Pasar.",
    payHint: "$190/Ayam Kemas · $50/Bulu (Pasar #4)",
    selectable: true,
    steps: [
      "Datangi Peternakan Kandang Ayam lalu tahan ALT dan klik kanan pada Ayam Ternak -> +2x Ayam Hidup.",
      "Bawa Ayam Hidup ke Meja Potong Pabrik Ayam (tahan ALT, klik kanan) -> Ayam Potong + bonus Bulu Ayam.",
      "Kemas Ayam Potong di Meja Kemas Ayam (tahan ALT, klik kanan) -> 2x Ayam Kemas, lalu jual di Pasar Ayam Kemas (#4).",
    ],
    gps: [
      { code: 13, label: "GPS Kandang Ayam" },
      { code: 14, label: "GPS Pabrik Potong" },
      { code: 15, label: "GPS Pasar Ayam (#4)" },
    ],
  },
  {
    id: 5,
    key: "sawit",
    name: "Perkebunan Sawit",
    tag: "Pekerjaan Utama · Perkebunan",
    summary: "Panen tandan buah kelapa sawit segar di kebun Red County dan olah menjadi Minyak Sawit Kemas bernilai jual stabil.",
    payHint: "$195/Minyak Sawit Kemas (Pasar #2/#5/#7)",
    selectable: true,
    steps: [
      "Datangi Kebun Kelapa Sawit (16 titik pohon) lalu tahan ALT dan klik kanan pada pohon sawit -> +2x Tandan Buah Sawit.",
      "Bawa 2x Tandan Buah Sawit ke Mesin Pengolahan Sawit di pos kebun (tahan ALT, klik kanan) -> 2x Minyak Sawit Kemas.",
      "Jual Minyak Sawit Kemas di Pasar Hasil Daur (#2), Pasar Susu (#5), atau Pasar Gas (#7).",
    ],
    gps: [
      { code: 16, label: "GPS Kebun & Olah Sawit" },
      { code: 17, label: "GPS Pasar Sawit (#2)" },
    ],
  },
  {
    id: 6,
    key: "oilman",
    name: "Pekerja Minyak",
    tag: "Pekerjaan Utama · Energi & Migas",
    summary: "Pompa minyak bumi mentah di Bone County, suling menjadi Petrol Olahan, dan isi menjadi Tabung Gas Industri berharga tinggi.",
    payHint: "$175/Petrol · $265/Tabung Gas (Pasar #7)",
    selectable: true,
    steps: [
      "Datangi Ladang Sumur Minyak Bone County (4 sumur) lalu tahan ALT dan klik kanan pada pompa -> +2x Minyak Mentah.",
      "Suling 2x Minyak Mentah di Penyulingan Minyak -> 2x Petrol Olahan.",
      "Isi 2x Petrol Olahan di Kilang Gas Industri -> 2x Tabung Gas Industri, lalu jual di Pasar Gas Kota (#7).",
    ],
    gps: [
      { code: 18, label: "GPS Sumur Minyak" },
      { code: 19, label: "GPS Penyulingan" },
      { code: 20, label: "GPS Kilang Gas" },
      { code: 21, label: "GPS Pasar Gas (#7)" },
    ],
  },
  {
    id: 7,
    key: "hauling",
    name: "Truk Kargo",
    tag: "Pekerjaan Utama · Logistik Berat",
    summary: "Kemudikan Roadtrain gandeng trailer Tanker BBM atau Kontainer Logistik antar kota dari Dermaga Easter Basin SF.",
    payHint: "$1.550 – $2.000 / Kontrak Trailer",
    selectable: true,
    steps: [
      "Datangi Mandor Kargo di Dermaga Easter Basin SF lalu tahan ALT, klik kanan untuk memilih Kontrak BBM atau Kontrak Logistik.",
      "Kemudikan Roadtrain beserta trailer tergandeng mengikuti rute kuning menuju depot muat antar kota.",
      "Setelah muatan terisi ke trailer, antarkan kembali ke Dermaga Bongkar SF (trailer wajib tetap tergandeng) untuk menerima upah tunai.",
    ],
    gps: [
      { code: 22, label: "GPS Dermaga Kargo SF" },
    ],
  },
  {
    id: 8,
    key: "tailor",
    name: "Penjahit",
    tag: "Pekerjaan Utama · Tekstil & Busana",
    summary: "Pintal serat benang, tenun menjadi lembaran kain, lalu jahit menjadi Pakaian Jadi di Workshop Tekstil Palomino Creek.",
    payHint: "$250/Pakaian Jadi (Pasar #1)",
    selectable: true,
    steps: [
      "Masuk Workshop Penjahit Palomino Creek lalu tahan ALT, klik kanan di Mesin Pintal -> +2x Gulungan Benang.",
      "Bawa 2x Gulungan Benang ke Meja Tenun & Jahit (opsi Tenun) -> +2x Lembaran Kain.",
      "Pilih opsi Jahit pada Meja Tenun & Jahit (2x Kain -> 2x Pakaian Jadi), lalu jual di Pasar Pakaian (#1).",
    ],
    gps: [
      { code: 23, label: "GPS Workshop Tailor" },
      { code: 24, label: "GPS Pasar Pakaian (#1)" },
    ],
  },
  {
    id: 9,
    key: "milker",
    name: "Peternak Susu",
    tag: "Pekerjaan Utama · Peternakan Sapi",
    summary: "Perah susu segar dari sapi perah Blueberry Acres, pasteurisasi menjadi Susu Murni, lalu kemas menjadi Susu Olahan Kemas.",
    payHint: "$145/Susu Murni · $225/Susu Olahan (Pasar #5)",
    selectable: true,
    steps: [
      "Datangi Peternakan Sapi Blueberry Acres (7 sapi perah) lalu tahan ALT dan klik kanan pada sapi -> +2x Susu Segar.",
      "Olah 2x Susu Segar di Pengolahan Susu Blueberry (opsi Pasteurisasi) -> +2x Susu Murni.",
      "Pilih opsi Kemas Susu Olahan (2x Susu Murni -> 2x Susu Olahan Kemas), lalu jual di Pasar Susu Olahan (#5).",
    ],
    gps: [
      { code: 25, label: "GPS Peternakan Susu" },
      { code: 26, label: "GPS Pasar Susu (#5)" },
    ],
  },
  {
    id: 10,
    key: "farmer",
    name: "Petani",
    tag: "Pekerjaan DB · Pertanian & Lumbung",
    summary: "Beli bibit Padi, Cabai, & Tebu, tanam di ladang Flint County, panen hasil ladang, lalu setor ke Lumbung Tani atau jual di Pasar.",
    payHint: "$240/Setor Lumbung · $135–$150/Item (Pasar #5)",
    selectable: true,
    steps: [
      "Datangi Toko Bibit Pertanian (tahan ALT, klik kanan) untuk membeli Bibit Padi, Cabe, atau Tebu.",
      "Tanam bibit di ladang Flint County (/tanam atau lewat Lumbung), tunggu 45 detik lalu bidik tanaman [ALT + RMB] untuk panen.",
      "Setor hasil panen ke Lumbung Tani Flint (+$240) atau jual langsung di Pasar Susu & Pangan (#5).",
    ],
    gps: [
      { code: 27, label: "GPS Toko Bibit" },
      { code: 28, label: "GPS Lumbung & Ladang" },
      { code: 26, label: "GPS Pasar Pangan (#5)" },
    ],
  },
  {
    id: 11,
    key: "fisher",
    name: "Nelayan",
    tag: "Pekerjaan Mini-Game · Perairan",
    summary: "Memancing di Dermaga Santa Maria atau berlayar ke laut lepas dengan Perahu Reefer menggunakan Mini-Game Fishing Tension.",
    payHint: "$145–$185/Ikan · $390–$420 Langka (Pasar #8)",
    selectable: true,
    steps: [
      "Datangi NPC Dermaga Nelayan (tahan ALT, klik kanan) untuk membeli Alat Pancing ($120) dan menyewa Perahu Reefer.",
      "Mulai memancing lewat Otot Mata atau /mancing di dermaga / laut lepas -> selesaikan Mini-Game Fishing Tension.",
      "Jual hasil tangkapan Ikan Laut, Ikan Tawar, atau tangkapan langka di Pasar Ikan Nelayan (#8).",
    ],
    gps: [
      { code: 29, label: "GPS Dermaga Nelayan" },
      { code: 30, label: "GPS Pasar Ikan (#8)" },
    ],
  },
  {
    id: 12,
    key: "recycler",
    name: "Recycler Daur Ulang",
    tag: "Pekerjaan DB · 79 Titik Sampah",
    summary: "Kumpulkan botol & sampah organik dari 79 titik tempat sampah kota, lalu olah di Mesin Daur Ulang Bone County.",
    payHint: "$145 Plastik · $160 Kaca · $170 Karet (Pasar #2)",
    selectable: true,
    steps: [
      "Bidik tempat sampah kota yang tersebar di 79 titik (tahan ALT, klik kanan) -> kumpulkan Botol Bekas & Sampah Makanan.",
      "Bawa minimal 2x rongsokan ke 4 Mesin Daur Ulang Bone County (tahan ALT, klik kanan) -> Plastik / Kaca / Karet Daur Ulang.",
      "Jual seluruh hasil olahan daur ulang di Pasar Hasil Daur (#2).",
    ],
    gps: [
      { code: 31, label: "GPS Mesin Recycler" },
      { code: 17, label: "GPS Pasar Daur (#2)" },
    ],
  },
  {
    id: 13,
    key: "mixer",
    name: "Mixer Beton",
    tag: "Pekerjaan Mini-Game · Konstruksi",
    summary: "Racik adonan beton stabil dengan Mini-Game Mixer Bar di Batching Plant Bone County dan kirim coran dengan Truk Cement.",
    payHint: "$1.450/Kontrak Truk · $210/Adonan (Pasar #3)",
    selectable: true,
    steps: [
      "Datangi Mandor Batching Plant Bone County (tahan ALT, klik kanan) untuk racik adonan via Mini-Game Mixer Bar atau mulai Shift Truk Mixer.",
      "Jaga takaran adukan tetap di zona target selama 3 detik untuk menghasilkan beton bermutu tinggi.",
      "Antarkan truk coran mengikuti rute GPS kuning ke lokasi proyek konstruksi lalu kembali ke plant (+$1.450).",
    ],
    gps: [
      { code: 32, label: "GPS Batching Plant" },
      { code: 7, label: "GPS Pasar Material (#3)" },
    ],
  },
  {
    id: 14,
    key: "electric",
    name: "Teknisi Listrik",
    tag: "Pekerjaan Grup & Mini-Game · 15 Socket",
    summary: "Perbaiki 15 panel listrik kota (solo atau grup 2–4 pemain) menggunakan Mini-Game Electric Wire dengan bagi hasil tim atomik.",
    payHint: "$450–$550/Panel + $350 Bonus Rekan Grup",
    selectable: true,
    steps: [
      "Opsional: buat grup 2–4 pemain (/listrikgrup, /listrikinvite [ID], /listrikterima), lalu bidik Mandor PLN di Missionary Hill SF.",
      "Ikuti rute GPS kuning menuju Panel Listrik yang rusak dan bidik panel dengan Otot Mata [ALT].",
      "Sambungkan 4 pasang kabel warna di Mini-Game Electric Wire -> upah & bonus rekan grup langsung masuk tunai.",
    ],
    gps: [
      { code: 33, label: "GPS Markas Teknisi Listrik" },
    ],
  },
  {
    id: -1,
    key: "delivery",
    name: "Kurir Paket (Sidejob Bebas)",
    tag: "Sidejob · Tanpa Ganti Profesi",
    summary: "Pekerjaan sampingan bebas untuk semua warga! Antarkan 5 kardus paket ke rumah warga menggunakan Boxville.",
    payHint: "$1.000 / Shift (5 Rumah)",
    selectable: false,
    steps: [
      "Datangi Depot Kurir Paket lalu tekan ALT + RMB atau /mulaikurir (tidak perlu ganti profesi).",
      "Kemudikan van ke rumah merah, turun, tekan ALT + RMB / H dekat van untuk angkat kardus.",
      "Jalan kaki ke checkpoint depan rumah hingga 5/5 terkirim, lalu kembalikan van ke depot.",
    ],
    gps: [
      { code: 6, label: "GPS Depot Kurir" },
    ],
  },
  {
    id: -2,
    key: "forklift",
    name: "Forklift (Sidejob Bebas)",
    tag: "Sidejob · Tanpa Ganti Profesi",
    summary: "Sidejob bebas untuk semua warga! Kemudikan forklift di Depot Gudang, angkut 6 palet dari titik muat ke titik pembongkaran, lalu kembali ke depot.",
    payHint: "$1.550 / Shift (6 Palet)",
    selectable: false,
    steps: [
      "Datangi Depot Forklift dan bidik NPC Foreman dengan Otot Mata (Mulai Sidejob Forklift).",
      "Ambil palet di titik muat, antar ke titik pembongkaran, lalu tekan SPACE saat indikator minigame berada di zona emas.",
      "Setelah 6 palet selesai, kembali ke Depot Forklift untuk menerima upah $1.550. Tanpa waktu tunggu — shift berikutnya bisa langsung dimulai.",
    ],
    gps: [
      { code: 9, label: "GPS Depot Forklift" },
    ],
  },
  {
    id: -3,
    key: "mowing",
    name: "Petani Rumput (Sidejob Bebas)",
    tag: "Sidejob · Tanpa Ganti Profesi",
    summary: "Sidejob bebas untuk semua warga! Pangkas 107 rumpun rumput di Verona Mower Park dengan mower, lalu kembali ke depot.",
    payHint: "$1.584 / Shift (107 Rumpun)",
    selectable: false,
    steps: [
      "Datangi Verona Mower Park dan bidik NPC Foreman dengan Otot Mata (Mulai Sidejob Petani Rumput).",
      "Kendarai mower bebas menjelajah taman — tanpa rute/checkpoint, setiap rumpun rumput yang disentuh terpotong otomatis.",
      "Setelah 107 rumpun selesai, kembali ke depot untuk menerima upah $1.584. Tanpa waktu tunggu.",
    ],
    gps: [
      { code: 10, label: "GPS Verona Mower Park" },
    ],
  },
  {
    id: -4,
    key: "sweeper",
    name: "Sweeper Kota (Sidejob Bebas)",
    tag: "Sidejob · Tanpa Ganti Profesi",
    summary: "Sidejob bebas untuk semua warga! Ikuti 14 titik rute cleaning jalan Kota Impian dengan kendaraan Sweeper, lalu kembali ke depot.",
    payHint: "$1.140 / Shift (14 Titik Rute)",
    selectable: false,
    steps: [
      "Datangi Depot Sweeper Kota dan bidik NPC Foreman dengan Otot Mata (Mulai Sidejob Sweeper).",
      "Kendarai Sweeper mengikuti rute kuning pada minimap hingga 13 titik rute selesai.",
      "Kembali ke Depot Sweeper Kota untuk menerima upah $1.140. Tanpa waktu tunggu.",
    ],
    gps: [
      { code: 11, label: "GPS Depot Sweeper" },
    ],
  },
  {
    id: -5,
    key: "trashmaster",
    name: "Trashmaster (Sidejob Bebas)",
    tag: "Sidejob · Tanpa Ganti Profesi",
    summary: "Sidejob bebas untuk semua warga! Angkut 25 container sampah keliling kota dengan truk Trashmaster, buang di TPA, lalu kembali ke depot.",
    payHint: "$2.000 / Shift (25 Container)",
    selectable: false,
    steps: [
      "Datangi Depot Trashmaster dan bidik NPC Foreman dengan Otot Mata (Mulai Sidejob Trashmaster).",
      "Kumpulkan 25 container sampah di bahu jalan raya terbuka (semua bisa dilindas dari dalam truk), lalu buang di titik TPA.",
      "Kembali ke Depot Trashmaster untuk menerima upah $2.000. Tanpa waktu tunggu.",
    ],
    gps: [
      { code: 12, label: "GPS Depot Trashmaster" },
    ],
  },
  {
    id: 0,
    key: "none",
    name: "Pengangguran",
    tag: "Status Warga Bebas",
    summary: "Lepas pekerjaan resmi saat ini. Anda tetap bisa bekerja bebas sebagai Kurir Paket kapan saja.",
    payHint: "Tanpa ikatan profesi",
    selectable: true,
    steps: [
      "Memilih status ini menghentikan kontrak profesi utama Anda saat ini.",
      "Anda tetap dapat mendaftar pekerjaan resmi lain kapan saja di Disnaker.",
    ],
    gps: [],
  },
]);

export function formatUsd(amount) {
  const num = Math.trunc(Number(amount) || 0);
  const abs = Math.abs(num);
  const formatted = abs.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".");
  return `${num < 0 ? "-" : ""}$${formatted}`;
}

export function parseJobStatePayload(rawJson) {
  if (typeof rawJson !== "string" || !rawJson.trim()) return null;
  try {
    const parsed = JSON.parse(rawJson);
    if (!parsed || typeof parsed !== "object") return null;
    return {
      mode: parsed.mode === "pasar" ? "pasar" : "disnaker",
      title: String(parsed.title || "DISNAKER KOTA IMPIAN"),
      subtitle: String(parsed.subtitle || ""),
      cash: Number(parsed.cash) || 0,
      bank: Number(parsed.bank) || 0,
      jobId: Number(parsed.jobId) || 0,
      jobName: String(parsed.jobName || "Pengangguran"),
      jobExp: Number(parsed.jobExp) || 0,
      hasKtp: Boolean(parsed.hasKtp),
      ktpPrice: Number(parsed.ktpPrice) || 1500,
      online: {
        miner: Number(parsed.online?.miner) || 0,
        lumber: Number(parsed.online?.lumber) || 0,
        bus: Number(parsed.online?.bus) || 0,
        butcher: Number(parsed.online?.butcher) || 0,
        sawit: Number(parsed.online?.sawit) || 0,
        oilman: Number(parsed.online?.oilman) || 0,
        hauling: Number(parsed.online?.hauling) || 0,
        tailor: Number(parsed.online?.tailor) || 0,
        milker: Number(parsed.online?.milker) || 0,
        farmer: Number(parsed.online?.farmer) || 0,
        fisher: Number(parsed.online?.fisher) || 0,
        recycler: Number(parsed.online?.recycler) || 0,
        mixer: Number(parsed.online?.mixer) || 0,
        electric: Number(parsed.online?.electric) || 0,
        delivery: Number(parsed.online?.delivery) || 0,
        forklift: Number(parsed.online?.forklift) || 0,
        mowing: Number(parsed.online?.mowing) || 0,
        sweeper: Number(parsed.online?.sweeper) || 0,
        trashmaster: Number(parsed.online?.trashmaster) || 0,
      },
      pasar: {
        id: Number(parsed.pasar?.id) || 0,
        type: Number(parsed.pasar?.type) || 0,
        name: String(parsed.pasar?.name || "Pasar Kota"),
      },
      prices: Array.isArray(parsed.prices) ? parsed.prices : [],
      bag: Array.isArray(parsed.bag) ? parsed.bag : [],
    };
  } catch {
    return null;
  }
}

export function validateSellAmount(rawQty, maxQty) {
  const parsed = Number.parseInt(String(rawQty ?? "").trim(), 10);
  const limit = Math.max(0, Math.trunc(Number(maxQty) || 0));
  if (!Number.isInteger(parsed) || parsed < 1) {
    return { ok: false, qty: 0, error: "Jumlah jual minimal 1 unit." };
  }
  if (parsed > limit) {
    return { ok: false, qty: 0, error: `Jumlah melebihi stok di slot (${limit}x).` };
  }
  return { ok: true, qty: parsed, error: "" };
}

export function computeSellTotal(qty, unitPrice) {
  const q = Math.max(0, Math.trunc(Number(qty) || 0));
  const p = Math.max(0, Math.trunc(Number(unitPrice) || 0));
  return q * p;
}

export function renderJobCardElement(doc, jobDef, { isSelected, isCurrentJob, onlineCount }) {
  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = `job-card${isSelected ? " is-selected" : ""}`;

  const top = doc.createElement("div");
  top.className = "job-card-top";

  const nameEl = doc.createElement("span");
  nameEl.className = "job-card-name";
  nameEl.textContent = jobDef.name;

  const badge = doc.createElement("span");
  if (isCurrentJob) {
    badge.className = "status-badge is-ok";
    badge.textContent = "PROFESI AKTIF";
  } else if (!jobDef.selectable) {
    badge.className = "status-badge is-info";
    badge.textContent = `${onlineCount} Aktif`;
  } else if (jobDef.id > 0) {
    badge.className = "status-badge is-warn";
    badge.textContent = `${onlineCount} Pekerja`;
  } else {
    badge.className = "status-badge is-info";
    badge.textContent = "Bebas";
  }
  top.append(nameEl, badge);

  const meta = doc.createElement("div");
  meta.className = "job-card-meta";
  meta.textContent = jobDef.summary;

  const foot = doc.createElement("div");
  foot.className = "job-card-foot";
  const tagEl = doc.createElement("span");
  tagEl.textContent = jobDef.tag;
  const payEl = doc.createElement("span");
  payEl.textContent = jobDef.payHint;
  foot.append(tagEl, payEl);

  btn.append(top, meta, foot);
  return btn;
}

export function renderPasarBagRowElement(doc, bagItem, { isSelected }) {
  const btn = doc.createElement("button");
  btn.type = "button";
  btn.className = `job-card${isSelected ? " is-selected" : ""}`;

  const top = doc.createElement("div");
  top.className = "job-card-top";

  const nameEl = doc.createElement("span");
  nameEl.className = "job-card-name";
  nameEl.textContent = `${bagItem.name} (x${bagItem.qty})`;

  const badge = doc.createElement("span");
  badge.className = "status-badge is-ok";
  badge.textContent = formatUsd(computeSellTotal(bagItem.qty, bagItem.price));
  top.append(nameEl, badge);

  const foot = doc.createElement("div");
  foot.className = "job-card-foot";
  const slotEl = doc.createElement("span");
  slotEl.textContent = `Slot Tas #${bagItem.slot + 1}`;
  const priceEl = doc.createElement("span");
  priceEl.textContent = `${formatUsd(bagItem.price)} / pcs`;
  foot.append(slotEl, priceEl);

  btn.append(top, foot);
  return btn;
}

function initJobApp() {
  const titleEl = document.getElementById("jobTitle");
  const subtitleEl = document.getElementById("jobSubtitle");
  const cashValEl = document.getElementById("cashVal");
  const bankValEl = document.getElementById("bankVal");
  const metaPillEl = document.getElementById("jobMetaPill");
  const closeBtn = document.getElementById("closeBtn");
  const feedbackEl = document.getElementById("feedbackBanner");

  const disnakerView = document.getElementById("disnakerView");
  const pasarView = document.getElementById("pasarView");

  const ktpBadgeEl = document.getElementById("ktpBadge");
  const jobCardsListEl = document.getElementById("jobCardsList");
  const detailJobNameEl = document.getElementById("detailJobName");
  const detailJobDescEl = document.getElementById("detailJobDesc");
  const detailJobStepsEl = document.getElementById("detailJobSteps");
  const detailGpsRowEl = document.getElementById("detailGpsRow");
  const selectJobBtn = document.getElementById("selectJobBtn");
  const ktpPriceTagEl = document.getElementById("ktpPriceTag");
  const ktpDescEl = document.getElementById("ktpDesc");
  const ktpWalletPills = document.getElementById("ktpWalletPills");
  const buyKtpBtn = document.getElementById("buyKtpBtn");

  const pasarStallBadgeEl = document.getElementById("pasarStallBadge");
  const pasarBagListEl = document.getElementById("pasarBagList");
  const pasarPricesListEl = document.getElementById("pasarPricesList");
  const sellItemTitleEl = document.getElementById("sellItemTitle");
  const sellItemMetaEl = document.getElementById("sellItemMeta");
  const sellQtyInput = document.getElementById("sellQtyInput");
  const qtyOneBtn = document.getElementById("qtyOneBtn");
  const qtyHalfBtn = document.getElementById("qtyHalfBtn");
  const qtyAllBtn = document.getElementById("qtyAllBtn");
  const sellWalletPills = document.getElementById("sellWalletPills");
  const sellTotalValEl = document.getElementById("sellTotalVal");
  const sellConfirmBtn = document.getElementById("sellConfirmBtn");

  let state = null;
  let selectedJobKey = "miner";
  let selectedBagSlot = -1;
  let ktpWallet = "cash";
  let sellWallet = "cash";
  let feedbackTimer = null;

  function showFeedback(ok, text) {
    const msg = String(text || "").trim();
    if (feedbackTimer) {
      clearTimeout(feedbackTimer);
      feedbackTimer = null;
    }
    feedbackEl.textContent = msg;
    feedbackEl.classList.remove("is-ok", "is-err");
    if (!msg) {
      feedbackEl.classList.add("hidden");
      return;
    }
    feedbackEl.classList.add(ok ? "is-ok" : "is-err");
    feedbackEl.classList.remove("hidden");
    feedbackTimer = setTimeout(() => {
      feedbackEl.classList.add("hidden");
    }, 4500);
  }

  function requestClose() {
    emitCef("job:close");
  }

  function renderDisnaker() {
    disnakerView.classList.remove("hidden");
    pasarView.classList.add("hidden");

    ktpBadgeEl.textContent = state.hasKtp ? "KTP: Aktif" : "KTP: Belum Punya";
    ktpBadgeEl.className = `status-badge ${state.hasKtp ? "is-ok" : "is-warn"}`;

    ktpPriceTagEl.textContent = formatUsd(state.ktpPrice);
    if (state.hasKtp) {
      ktpDescEl.textContent = "KTP resmi warga Kota Impian Anda sudah terdaftar dan aktif.";
      buyKtpBtn.textContent = "KTP Sudah Aktif";
      buyKtpBtn.disabled = true;
    } else {
      ktpDescEl.textContent = "Dokumen identitas resmi warga Kota Impian. Pembayaran diproses secara atomik melalui kas kota.";
      buyKtpBtn.textContent = `Buat KTP (${formatUsd(state.ktpPrice)})`;
      buyKtpBtn.disabled = false;
    }

    jobCardsListEl.replaceChildren();
    for (const def of JOB_CATALOG) {
      const onlineCount = def.key === "none" ? 0 : (state.online[def.key] || 0);
      const isCurrent = def.selectable && state.jobId === def.id;
      const card = renderJobCardElement(document, def, {
        isSelected: selectedJobKey === def.key,
        isCurrentJob: isCurrent,
        onlineCount,
      });
      card.addEventListener("click", () => {
        selectedJobKey = def.key;
        renderDisnaker();
      });
      jobCardsListEl.appendChild(card);
    }

    const activeDef = JOB_CATALOG.find((j) => j.key === selectedJobKey) || JOB_CATALOG[0];
    detailJobNameEl.textContent = activeDef.name;
    detailJobDescEl.textContent = `${activeDef.summary} (${activeDef.payHint})`;

    detailJobStepsEl.replaceChildren();
    for (const st of activeDef.steps) {
      const li = document.createElement("li");
      li.textContent = st;
      detailJobStepsEl.appendChild(li);
    }

    detailGpsRowEl.replaceChildren();
    for (const g of activeDef.gps) {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "ki-btn ki-btn--ghost ki-btn--sm";
      btn.textContent = g.label;
      btn.addEventListener("click", () => {
        emitCef("job:gps", g.code);
        if (!isCefRuntime()) {
          showFeedback(true, `GPS diarahkan ke ${g.label} (mock).`);
        }
      });
      detailGpsRowEl.appendChild(btn);
    }

    if (!activeDef.selectable) {
      selectJobBtn.textContent = "Sidejob Bebas — Gunakan GPS ke Depot";
      selectJobBtn.disabled = true;
    } else if (state.jobId === activeDef.id) {
      selectJobBtn.textContent = "Profesi Anda Saat Ini";
      selectJobBtn.disabled = true;
    } else {
      selectJobBtn.textContent = activeDef.id === 0 ? "Lepas Pekerjaan (Pengangguran)" : `Daftar Jadi ${activeDef.name}`;
      selectJobBtn.disabled = false;
    }
  }

  function updateSellPreview() {
    const item = state ? state.bag.find((b) => b.slot === selectedBagSlot) : null;
    if (!item) {
      sellItemTitleEl.textContent = "Pilih Barang di Kiri";
      sellItemMetaEl.textContent = "Klik salah satu komoditas di tas Anda untuk dijual ke kios Pasar.";
      sellTotalValEl.textContent = "$0";
      sellConfirmBtn.disabled = true;
      return;
    }

    sellItemTitleEl.textContent = `${item.name} (Stok ${item.qty}x)`;
    sellItemMetaEl.textContent = `Slot Tas #${item.slot + 1} · Harga beli kios ${formatUsd(item.price)} per unit.`;
    sellQtyInput.max = String(item.qty);

    const check = validateSellAmount(sellQtyInput.value, item.qty);
    if (!check.ok) {
      sellTotalValEl.textContent = "$0";
      sellConfirmBtn.disabled = true;
      return;
    }
    sellTotalValEl.textContent = formatUsd(computeSellTotal(check.qty, item.price));
    sellConfirmBtn.disabled = false;
  }

  function renderPasar() {
    disnakerView.classList.add("hidden");
    pasarView.classList.remove("hidden");

    pasarStallBadgeEl.textContent = `Kios #${state.pasar.id} · ${state.pasar.name}`;

    // Render harga kios
    pasarPricesListEl.replaceChildren();
    if (state.prices.length === 0) {
      const emptyP = document.createElement("div");
      emptyP.className = "empty-state";
      emptyP.textContent = "Kios ini khusus komoditas pekerjaan lanjutan. Untuk menjual hasil Penambang kunjungi Pasar #3, atau Tukang Kayu di Pasar #6.";
      pasarPricesListEl.appendChild(emptyP);
    } else {
      for (const p of state.prices) {
        const row = document.createElement("div");
        row.className = "price-row";
        const nameSpan = document.createElement("span");
        nameSpan.textContent = p.name;
        const valEl = document.createElement("strong");
        valEl.textContent = `${formatUsd(p.price)} / pcs`;
        row.append(nameSpan, valEl);
        pasarPricesListEl.appendChild(row);
      }
    }

    // Pastikan selectedBagSlot valid
    if (!state.bag.some((b) => b.slot === selectedBagSlot)) {
      selectedBagSlot = state.bag.length > 0 ? state.bag[0].slot : -1;
      if (selectedBagSlot !== -1) {
        const first = state.bag[0];
        sellQtyInput.value = String(first.qty);
      }
    }

    pasarBagListEl.replaceChildren();
    if (state.bag.length === 0) {
      const empty = document.createElement("div");
      empty.className = "empty-state";
      empty.textContent = state.prices.length === 0
        ? "Belum ada komoditas yang diperdagangkan di kios ini."
        : "Tas Anda tidak memiliki komoditas yang diterima kios ini. Bekerja dulu lalu kembali ke Pasar!";
      pasarBagListEl.appendChild(empty);
    } else {
      for (const b of state.bag) {
        const row = renderPasarBagRowElement(document, b, { isSelected: b.slot === selectedBagSlot });
        row.addEventListener("click", () => {
          selectedBagSlot = b.slot;
          sellQtyInput.value = String(b.qty);
          renderPasar();
        });
        pasarBagListEl.appendChild(row);
      }
    }

    updateSellPreview();
  }

  function renderAll() {
    if (!state) return;
    titleEl.textContent = state.title;
    subtitleEl.textContent = state.subtitle;
    cashValEl.textContent = formatUsd(state.cash);
    bankValEl.textContent = formatUsd(state.bank);
    metaPillEl.textContent = `Profesi: ${state.jobName} · EXP ${state.jobExp}`;

    if (state.mode === "pasar") {
      renderPasar();
    } else {
      renderDisnaker();
    }
  }

  closeBtn.addEventListener("click", requestClose);

  selectJobBtn.addEventListener("click", () => {
    const activeDef = JOB_CATALOG.find((j) => j.key === selectedJobKey);
    if (!activeDef || !activeDef.selectable) return;
    emitCef("job:select", activeDef.id);
    if (!isCefRuntime() && state) {
      state.jobId = activeDef.id;
      state.jobName = activeDef.name;
      showFeedback(true, `Berhasil terdaftar sebagai ${activeDef.name} (mock).`);
      renderAll();
    }
  });

  ktpWalletPills.addEventListener("click", (ev) => {
    const btn = ev.target.closest("[data-ktp-wallet]");
    if (!btn) return;
    ktpWallet = btn.getAttribute("data-ktp-wallet") === "bank" ? "bank" : "cash";
    for (const b of ktpWalletPills.querySelectorAll("[data-ktp-wallet]")) {
      b.classList.toggle("is-active", b === btn);
    }
  });

  buyKtpBtn.addEventListener("click", () => {
    if (!state || state.hasKtp) return;
    emitCef("job:buy_ktp", ktpWallet);
    if (!isCefRuntime()) {
      state.hasKtp = true;
      showFeedback(true, "KTP berhasil dibuat (mock).");
      renderAll();
    }
  });

  sellWalletPills.addEventListener("click", (ev) => {
    const btn = ev.target.closest("[data-sell-wallet]");
    if (!btn) return;
    sellWallet = btn.getAttribute("data-sell-wallet") === "bank" ? "bank" : "cash";
    for (const b of sellWalletPills.querySelectorAll("[data-sell-wallet]")) {
      b.classList.toggle("is-active", b === btn);
    }
  });

  sellQtyInput.addEventListener("input", updateSellPreview);
  qtyOneBtn.addEventListener("click", () => {
    sellQtyInput.value = "1";
    updateSellPreview();
  });
  qtyHalfBtn.addEventListener("click", () => {
    const item = state ? state.bag.find((b) => b.slot === selectedBagSlot) : null;
    if (!item) return;
    sellQtyInput.value = String(Math.max(1, Math.floor(item.qty / 2)));
    updateSellPreview();
  });
  qtyAllBtn.addEventListener("click", () => {
    const item = state ? state.bag.find((b) => b.slot === selectedBagSlot) : null;
    if (!item) return;
    sellQtyInput.value = String(item.qty);
    updateSellPreview();
  });

  sellConfirmBtn.addEventListener("click", () => {
    if (!state) return;
    const item = state.bag.find((b) => b.slot === selectedBagSlot);
    if (!item) return;
    const check = validateSellAmount(sellQtyInput.value, item.qty);
    if (!check.ok) {
      showFeedback(false, check.error);
      return;
    }
    emitCef("job:pasar_sell", item.slot, check.qty, sellWallet);
    if (!isCefRuntime()) {
      const earned = computeSellTotal(check.qty, item.price);
      item.qty -= check.qty;
      if (item.qty <= 0) {
        state.bag = state.bag.filter((b) => b.slot !== item.slot);
      }
      if (sellWallet === "bank") state.bank += earned;
      else state.cash += earned;
      showFeedback(true, `Terjual ${check.qty}x ${item.name} seharga ${formatUsd(earned)} (mock).`);
      renderAll();
    }
  });

  onCef("job:state", (rawJson) => {
    const parsed = parseJobStatePayload(rawJson);
    if (!parsed) return;
    state = parsed;
    renderAll();
  });

  onCef("job:feedback", (ok, message) => {
    showFeedback(Boolean(ok), String(message || ""));
  });

  onCef("cef:escape_menu", () => {
    requestClose();
  });

  window.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") {
      ev.preventDefault();
      requestClose();
    }
  });

  emitCef("job:ui_ready");

  if (!isCefRuntime()) {
    const params = new URLSearchParams(window.location.search);
    const mockMode = params.get("mode") === "pasar" ? "pasar" : "disnaker";
    simulateServerEvent("job:state", JSON.stringify({
      mode: mockMode,
      title: mockMode === "pasar" ? "PASAR KOTA · Pasar Hasil Tambang" : "DISNAKER KOTA IMPIAN",
      subtitle: mockMode === "pasar" ? "Kios #3 · Jual hasil kerja langsung masuk Tunai atau Bank" : "Pendaftaran Pekerjaan Resmi, GPS Lokasi & Pembuatan KTP",
      cash: 5200,
      bank: 25000,
      jobId: 1,
      jobName: "Penambang",
      jobExp: 14,
      hasKtp: false,
      ktpPrice: 1500,
      online: { miner: 2, lumber: 1, bus: 1, delivery: 3 },
      pasar: { id: 3, type: 2, name: "Pasar Hasil Tambang" },
      prices: [
        { itemId: 9, name: "Batu Kotor", price: 35 },
        { itemId: 10, name: "Batu Bersih", price: 65 },
        { itemId: 11, name: "Besi Olahan", price: 140 },
        { itemId: 12, name: "Emas Murni", price: 320 },
      ],
      bag: [
        { slot: 2, itemId: 11, name: "Besi Olahan", qty: 6, price: 140 },
        { slot: 3, itemId: 12, name: "Emas Murni", qty: 2, price: 320 },
      ],
    }));
  }
}

if (typeof document !== "undefined") {
  initJobApp();
}
