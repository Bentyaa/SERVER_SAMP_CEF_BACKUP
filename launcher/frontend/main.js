/**
 * Kota Impian Roleplay — Desktop Launcher Controller (Tauri v2, Vanilla ES Module)
 * Terhubung ke command Rust Tauri v2 yang sudah teruji:
 *   load_config, save_config, detect_gta_folder, pick_gta_folder,
 *   validate_gta_folder, query_server_status, fetch_news,
 *   sync_client_files, launch_game (Metode A).
 * Tanpa CDN, tanpa panggilan jaringan ke domain pihak ketiga, tanpa data palsu.
 */

const invoke = window.__TAURI__?.core?.invoke;
const getCurrentWindow = window.__TAURI__?.window?.getCurrentWindow;

const DISCORD_STORAGE_KEY = "ki_launcher_discord_url";
const DEFAULT_DISCORD_PLACEHOLDER = "https://discord.gg/kotaimpian-placeholder";

const $ = (id) => document.getElementById(id);

// Elemen Header & Window
const gtaPathChip = $("gtaPathChip");
const btnGtaTop = $("btnGtaTop");
const statusDot = $("statusDot");
const headerPlayersText = $("headerPlayersText");
const headerPingText = $("headerPingText");
const btnSettings = $("btnSettings");

// Elemen Beranda
const hostnameText = $("hostnameText");
const serverEndpointText = $("serverEndpointText");
const statusText = $("statusText");
const playersText = $("playersText");
const pingText = $("pingText");
const gamemodeText = $("gamemodeText");
const quickNickText = $("quickNickText");
const quickGtaState = $("quickGtaState");
const quickManifestState = $("quickManifestState");
const launchMessage = $("launchMessage");
const playBtn = $("playBtn");
const newsList = $("newsList");
const discordUrlPreview = $("discordUrlPreview");

// Elemen Update CEF
const syncVerBadge = $("syncVerBadge");
const updGtaPath = $("updGtaPath");
const updGtaStatus = $("updGtaStatus");
const updManifestUrl = $("updManifestUrl");
const updateMessage = $("updateMessage");
const progressPctLabel = $("progressPctLabel");
const progressFill = $("progressFill");
const syncTotalVal = $("syncTotalVal");
const syncDownVal = $("syncDownVal");
const syncOkVal = $("syncOkVal");
const verifyBtn = $("verifyBtn");

// Elemen Pengaturan
const nicknameInput = $("nicknameInput");
const hostInput = $("hostInput");
const portInput = $("portInput");
const gtaPathInput = $("gtaPathInput");
const gtaValidationText = $("gtaValidationText");
const manifestUrlInput = $("manifestUrlInput");
const newsUrlInput = $("newsUrlInput");
const discordUrlInput = $("discordUrlInput");
const settingsMsg = $("settingsMsg");

let gtaIsValid = false;

function shortPath(p, maxLen = 32) {
  if (!p) return "";
  return p.length > maxLen ? "…" + p.slice(-(maxLen - 1)) : p;
}

function setStatusLine(el, text, tone = "") {
  if (!el) return;
  el.textContent = text || "";
  el.className = "panel-status-msg" + (tone ? " " + tone : "");
}

function setProgress(pct) {
  const clamped = Math.max(0, Math.min(100, Math.round(Number(pct) || 0)));
  progressFill.style.width = `${clamped}%`;
  progressPctLabel.textContent = `${clamped}%`;
}

function loadLocalDiscordUrl() {
  try {
    return localStorage.getItem(DISCORD_STORAGE_KEY) || "";
  } catch {
    return "";
  }
}

function saveLocalDiscordUrl(raw) {
  const trimmed = String(raw || "").trim();
  if (trimmed && !/^https:\/\/[a-z0-9.-]+/i.test(trimmed)) {
    return { ok: false, msg: "URL Discord harus diawali https:// (atau kosongkan)." };
  }
  try {
    if (trimmed) localStorage.setItem(DISCORD_STORAGE_KEY, trimmed);
    else localStorage.removeItem(DISCORD_STORAGE_KEY);
  } catch {
    // Abaikan bila storage tidak tersedia
  }
  return { ok: true, value: trimmed };
}

function getCurrentConfigFromForm() {
  return {
    gta_path: gtaPathInput.value.trim(),
    nickname: nicknameInput.value.trim(),
    server_host: hostInput.value.trim() || "127.0.0.1",
    server_port: Number(portInput.value) || 7777,
    manifest_url: manifestUrlInput.value.trim(),
    news_url: newsUrlInput.value.trim(),
  };
}

function syncSummaryReadouts() {
  const cfg = getCurrentConfigFromForm();
  serverEndpointText.textContent = `${cfg.server_host}:${cfg.server_port}`;
  quickNickText.textContent = cfg.nickname || "-";

  updGtaPath.textContent = cfg.gta_path ? shortPath(cfg.gta_path, 52) : "Belum dipilih";
  updGtaPath.title = cfg.gta_path || "";

  updManifestUrl.textContent = cfg.manifest_url || "Belum diatur (atur di Pengaturan)";
  updManifestUrl.title = cfg.manifest_url || "";
  quickManifestState.textContent = cfg.manifest_url ? "Aktif (SHA-256)" : "Belum diatur";
  quickManifestState.className = cfg.manifest_url ? "ok" : "warn";

  const discordVal = discordUrlInput.value.trim();
  discordUrlPreview.textContent = discordVal || `${DEFAULT_DISCORD_PLACEHOLDER} (belum diatur)`;
  discordUrlPreview.title = discordVal || "Atur link Discord Kota Impian di Pengaturan";
}

function setGtaHint(ok, text, pathStr = "") {
  gtaIsValid = Boolean(ok);
  gtaValidationText.textContent = text;
  gtaValidationText.className = `ki-hint ${ok ? "ok" : "err"}`;
  updGtaStatus.textContent = text;

  const shownPath = pathStr || gtaPathInput.value.trim();
  gtaPathChip.textContent = ok && shownPath ? shortPath(shownPath, 26) : "GTA:SA: belum diatur";
  gtaPathChip.title = shownPath || "Folder GTA San Andreas belum diatur";
  gtaPathChip.classList.toggle("unset", !ok);
  btnGtaTop.classList.toggle("unset", !ok);

  quickGtaState.textContent = ok ? "Siap (0.3.DL-R1)" : "Perlu dipilih";
  quickGtaState.className = ok ? "ok" : "warn";
}

// ==========================================================================
// 1. Navigasi Tab & Kontrol Window Frameless (Tauri v2)
// ==========================================================================
function activateView(viewId) {
  document.querySelectorAll(".nav-tabs .ki-tab").forEach((tab) => {
    const active = tab.dataset.tab === viewId;
    tab.classList.toggle("is-active", active);
    tab.setAttribute("aria-selected", String(active));
  });
  btnSettings.classList.toggle("is-active", viewId === "settings");
  document.querySelectorAll(".views-wrap .view").forEach((view) => {
    view.classList.toggle("is-active", view.id === `view-${viewId}`);
  });
  if (viewId === "players") {
    syncPlayersTab();
  }
}

document.querySelectorAll(".nav-tabs .ki-tab").forEach((tab) => {
  tab.addEventListener("click", () => activateView(tab.dataset.tab));
});

btnSettings.addEventListener("click", () => {
  const isAlreadyOpen = btnSettings.classList.contains("is-active");
  activateView(isAlreadyOpen ? "home" : "settings");
});

$("btnGoSettings").addEventListener("click", () => activateView("settings"));
$("updGoSettingsBtn").addEventListener("click", () => activateView("settings"));
$("btnBackHome").addEventListener("click", () => activateView("home"));

$("btnMin").addEventListener("click", async () => {
  try {
    if (getCurrentWindow) await getCurrentWindow().minimize();
  } catch (err) {
    setStatusLine(launchMessage, `Gagal minimize jendela: ${err}`, "is-err");
  }
});

$("btnClose").addEventListener("click", async () => {
  try {
    if (getCurrentWindow) await getCurrentWindow().close();
  } catch (err) {
    setStatusLine(launchMessage, `Gagal menutup jendela: ${err}`, "is-err");
  }
});

// ==========================================================================
// 2. Validasi Folder GTA:SA, Query Server, Berita & Auto-Updater CEF
// ==========================================================================
async function validatePath(pathStr) {
  if (!invoke || !pathStr) return;
  try {
    const res = await invoke("validate_gta_folder", { path: pathStr });
    setGtaHint(res.valid, res.message, pathStr);
  } catch (err) {
    setGtaHint(false, String(err), pathStr);
  }
}

async function handlePickGtaFolder() {
  if (!invoke) return;
  try {
    const picked = await invoke("pick_gta_folder");
    if (picked) {
      gtaPathInput.value = picked;
      await validatePath(picked);
      syncSummaryReadouts();
    }
  } catch (err) {
    setGtaHint(false, String(err));
  }
}

async function handleDetectGtaFolder() {
  if (!invoke) return;
  try {
    const detected = await invoke("detect_gta_folder");
    if (detected) {
      gtaPathInput.value = detected;
      await validatePath(detected);
      syncSummaryReadouts();
    } else {
      setGtaHint(false, "Folder GTA:SA tidak terdeteksi otomatis. Silakan pilih manual.");
    }
  } catch (err) {
    setGtaHint(false, String(err));
  }
}

async function refreshServerStatus() {
  const cfg = getCurrentConfigFromForm();
  syncSummaryReadouts();
  if (!invoke) return;

  statusText.textContent = "Memeriksa...";
  statusText.className = "ki-badge";
  headerPlayersText.textContent = "Memeriksa...";
  try {
    const res = await invoke("query_server_status", { host: cfg.server_host, port: cfg.server_port });
    statusDot.className = `status-dot ${res.online ? "online" : "offline"}`;
    if (res.online) {
      statusText.textContent = "Online";
      statusText.className = "ki-badge ki-badge--success";
      hostnameText.textContent = res.hostname || "Kota Impian Roleplay";
      playersText.textContent = `${res.players} / ${res.max_players}`;
      pingText.textContent = `${res.ping_ms} ms`;
      gamemodeText.textContent = res.gamemode || "Roleplay ID";
      headerPlayersText.textContent = `${res.players} / ${res.max_players} online`;
      headerPingText.textContent = `${res.ping_ms} ms`;
    } else {
      statusText.textContent = "Offline";
      statusText.className = "ki-badge ki-badge--danger";
      playersText.textContent = "- / -";
      pingText.textContent = "- ms";
      gamemodeText.textContent = "-";
      headerPlayersText.textContent = "Server offline";
      headerPingText.textContent = "- ms";
    }
  } catch (err) {
    statusDot.className = "status-dot offline";
    statusText.textContent = "Gagal Query";
    statusText.className = "ki-badge ki-badge--danger";
    headerPlayersText.textContent = "Gagal query";
    setStatusLine(launchMessage, `Gagal query server: ${err}`, "is-err");
  }
}

// XSS-safe news renderer (createElement + textContent)
async function loadNews() {
  if (!invoke) return;
  const cfg = getCurrentConfigFromForm();
  try {
    const news = await invoke("fetch_news", { newsUrl: cfg.news_url || "" });
    newsList.replaceChildren();
    if (!news || !Array.isArray(news.items) || news.items.length === 0) {
      const empty = document.createElement("div");
      empty.className = "news-empty";
      empty.textContent = "Belum ada berita server.";
      newsList.appendChild(empty);
      return;
    }
    for (const item of news.items) {
      const card = document.createElement("article");
      card.className = "news-item";

      const meta = document.createElement("div");
      meta.className = "news-item-meta";
      const tag = document.createElement("span");
      tag.className = "news-tag";
      tag.textContent = item.tag || "INFO";
      const date = document.createElement("span");
      date.textContent = item.date || "";
      meta.append(tag, date);

      const h4 = document.createElement("h4");
      h4.textContent = item.title || "";
      const p = document.createElement("p");
      p.textContent = item.summary || "";

      card.append(meta, h4, p);
      newsList.appendChild(card);
    }
  } catch (err) {
    newsList.replaceChildren();
    const fail = document.createElement("div");
    fail.className = "news-empty";
    fail.textContent = `Gagal memuat berita: ${err}`;
    newsList.appendChild(fail);
  }
}

async function runSyncClientFiles() {
  if (!invoke) return null;
  const cfg = getCurrentConfigFromForm();
  if (!cfg.gta_path) {
    updateMessage.textContent = "Pilih folder GTA:SA terlebih dahulu.";
    setStatusLine(launchMessage, "Pilih folder GTA:SA terlebih dahulu.", "is-err");
    return null;
  }
  if (!cfg.manifest_url) {
    updateMessage.textContent = "Isi Manifest URL di Pengaturan untuk menjalankan verifikasi & auto-update.";
    return null;
  }

  verifyBtn.disabled = true;
  playBtn.disabled = true;
  setProgress(25);
  updateMessage.textContent = "Memeriksa manifest & hash SHA-256...";
  try {
    const report = await invoke("sync_client_files", {
      gtaPath: cfg.gta_path,
      manifestUrl: cfg.manifest_url,
    });
    setProgress(100);
    syncVerBadge.textContent = `versi ${report.version}`;
    syncTotalVal.textContent = String(report.total_files);
    syncDownVal.textContent = String(report.downloaded);
    syncOkVal.textContent = String(report.verified_existing);
    updateMessage.textContent = `Sinkronisasi selesai (v${report.version}): ${report.downloaded} diunduh, ${report.verified_existing} sudah cocok.`;
    return report;
  } catch (err) {
    setProgress(0);
    updateMessage.textContent = `Verifikasi gagal: ${err}`;
    throw err;
  } finally {
    verifyBtn.disabled = false;
    playBtn.disabled = false;
  }
}

verifyBtn.addEventListener("click", async () => {
  try {
    await runSyncClientFiles();
  } catch {
    // Pesan error sudah ditampilkan di updateMessage
  }
});

playBtn.addEventListener("click", async () => {
  if (!invoke) {
    setStatusLine(launchMessage, "Mode pratinjau HTML (jalankan melalui aplikasi Tauri untuk peluncuran game).", "");
    return;
  }
  const cfg = getCurrentConfigFromForm();
  playBtn.disabled = true;
  verifyBtn.disabled = true;
  try {
    await invoke("save_config", { config: cfg });
    if (cfg.manifest_url) {
      setStatusLine(launchMessage, "Memverifikasi integritas file runtime CEF (SHA-256)...", "");
      setProgress(25);
      const report = await invoke("sync_client_files", {
        gtaPath: cfg.gta_path,
        manifestUrl: cfg.manifest_url,
      });
      setProgress(100);
      syncVerBadge.textContent = `versi ${report.version}`;
      syncTotalVal.textContent = String(report.total_files);
      syncDownVal.textContent = String(report.downloaded);
      syncOkVal.textContent = String(report.verified_existing);
      updateMessage.textContent = `Sinkronisasi selesai (v${report.version}): ${report.downloaded} diunduh, ${report.verified_existing} sudah cocok.`;
    }
    const res = await invoke("launch_game", {
      gtaPath: cfg.gta_path,
      host: cfg.server_host,
      port: cfg.server_port,
      nickname: cfg.nickname,
    });
    setStatusLine(launchMessage, res, "is-ok");
  } catch (err) {
    setStatusLine(launchMessage, `Gagal meluncurkan game: ${err}`, "is-err");
  } finally {
    playBtn.disabled = false;
    verifyBtn.disabled = false;
  }
});

$("saveConfigBtn").addEventListener("click", async () => {
  const discordCheck = saveLocalDiscordUrl(discordUrlInput.value);
  if (!discordCheck.ok) {
    setStatusLine(settingsMsg, discordCheck.msg, "is-err");
    return;
  }
  syncSummaryReadouts();
  if (!invoke) {
    setStatusLine(settingsMsg, "Mode pratinjau: pengaturan hanya berlaku saat dijalankan via Tauri.", "");
    return;
  }
  try {
    await invoke("save_config", { config: getCurrentConfigFromForm() });
    setStatusLine(settingsMsg, "Konfigurasi launcher tersimpan.", "is-ok");
    await Promise.all([refreshServerStatus(), loadNews()]);
  } catch (err) {
    setStatusLine(settingsMsg, `Gagal menyimpan konfigurasi: ${err}`, "is-err");
  }
});

$("discordCardBtn").addEventListener("click", async () => {
  const url = discordUrlInput.value.trim();
  if (!url) {
    setStatusLine(launchMessage, "URL Discord belum diatur. Atur di menu Pengaturan (ikon roda gigi).", "");
    activateView("settings");
    discordUrlInput.focus();
    return;
  }
  try {
    if (navigator.clipboard && navigator.clipboard.writeText) {
      await navigator.clipboard.writeText(url);
      setStatusLine(launchMessage, `Link Discord disalin: ${url} (command buka browser menyusul di Fase 3).`, "is-ok");
      return;
    }
  } catch {
    // Fallback pesan saja
  }
  setStatusLine(launchMessage, `Link Discord tersimpan: ${url}`, "");
});

$("copyFolderBtn").addEventListener("click", async () => {
  const p = gtaPathInput.value.trim();
  if (!p) {
    updateMessage.textContent = "Folder GTA:SA belum dipilih.";
    return;
  }
  try {
    if (navigator.clipboard && navigator.clipboard.writeText) {
      await navigator.clipboard.writeText(p);
      updateMessage.textContent = `Path folder disalin ke clipboard: ${p}`;
      return;
    }
  } catch {
    // Abaikan
  }
  updateMessage.textContent = `Folder GTA:SA aktif: ${p}`;
});

btnGtaTop.addEventListener("click", handlePickGtaFolder);
$("browseGtaBtn").addEventListener("click", handlePickGtaFolder);
$("updPickGtaBtn").addEventListener("click", handlePickGtaFolder);
$("detectGtaBtn").addEventListener("click", handleDetectGtaFolder);
$("updDetectBtn").addEventListener("click", handleDetectGtaFolder);
$("refreshStatusBtn").addEventListener("click", refreshServerStatus);
$("refreshNewsBtn").addEventListener("click", loadNews);

// ==========================================================================
// 3. Tab Pemain Online (Virtual Scroll XSS-Safe, Search, Sort, Skeleton)
//    Tanpa data palsu: bila backend belum menyediakan query_players, tampilkan
//    state "belum tersedia" secara jujur.
// ==========================================================================
const PL_ROW_H = 38;
const PL_THEAD_H = 34;
const PL_OVERSCAN = 8;
const PL_DEBOUNCE_MS = 150;
const PL_COOLDOWN_MS = 3000;

let plRaw = [];
let plFiltered = [];
let plLoaded = false;
let plFetching = false;
let plUnavailable = true;
let plErrorText = "";
let plSortKey = "id";
let plSortDir = 1;
let plQuery = "";
let plUpdatedAt = 0;
let plCooldownUntil = 0;
let plCooldownTimer = null;
let plSearchTimer = null;
let plScrollRaf = 0;
let plLastRangeKey = "";

const plTable = $("plTable");
const plBody = $("plBody");
const plWrap = $("plWrap");
const plSkeleton = $("plSkeleton");
const plEmpty = $("plEmpty");
const plEmptyTitle = $("plEmptyTitle");
const plEmptySub = $("plEmptySub");
const plError = $("plError");
const plErrorMsg = $("plErrorMsg");
const plCount = $("plCount");
const plUpdated = $("plUpdated");
const plSearch = $("plSearch");
const btnPlRefresh = $("btnPlRefresh");
const btnPlRefreshTxt = $("btnPlRefreshTxt");

function pingLevel(ping) {
  if (typeof ping !== "number" || Number.isNaN(ping) || ping < 0) return "";
  if (ping < 80) return "good";
  if (ping < 150) return "warn";
  return "bad";
}

function fmtClock(ms) {
  if (!ms) return "";
  return new Date(ms)
    .toLocaleTimeString("id-ID", { hour: "2-digit", minute: "2-digit", second: "2-digit", hour12: false })
    .replace(/\./g, ":");
}

function updatePlayersHeader() {
  if (plUnavailable || !plLoaded) {
    plCount.textContent = "- pemain";
  } else if (plQuery.trim()) {
    plCount.textContent = `${plFiltered.length} / ${plRaw.length} pemain`;
  } else {
    plCount.textContent = `${plRaw.length} pemain`;
  }
  plUpdated.textContent = plUpdatedAt ? `Diperbarui ${fmtClock(plUpdatedAt)}` : "Menunggu query Fase 3";
}

function updateSortIndicators() {
  document.querySelectorAll("#plTable .pl-sort").forEach((btn) => {
    const isActive = btn.dataset.sort === plSortKey;
    btn.classList.toggle("is-active", isActive);
    const arrow = btn.querySelector(".pl-arrow");
    if (arrow) arrow.textContent = isActive ? (plSortDir > 0 ? "\u25B2" : "\u25BC") : "\u21C5";
    const th = btn.closest("th");
    if (th) th.setAttribute("aria-sort", isActive ? (plSortDir > 0 ? "ascending" : "descending") : "none");
  });
}

function comparePlayers(a, b) {
  let diff = 0;
  if (plSortKey === "name") {
    diff = String(a.name || "").localeCompare(String(b.name || ""), "id", { numeric: true, sensitivity: "base" });
  } else if (plSortKey === "ping") {
    const ap = typeof a.ping === "number" && a.ping >= 0 ? a.ping : Number.MAX_SAFE_INTEGER;
    const bp = typeof b.ping === "number" && b.ping >= 0 ? b.ping : Number.MAX_SAFE_INTEGER;
    diff = ap - bp;
  } else {
    diff = (Number(a.id) || 0) - (Number(b.id) || 0);
  }
  if (diff === 0) diff = (Number(a.id) || 0) - (Number(b.id) || 0);
  return diff * plSortDir;
}

function makeSpacerRow(heightPx) {
  const tr = document.createElement("tr");
  tr.className = "pl-vspacer";
  tr.setAttribute("aria-hidden", "true");
  const td = document.createElement("td");
  td.colSpan = 3;
  td.style.height = `${heightPx}px`;
  tr.appendChild(td);
  return tr;
}

// Konstruksi baris XSS-safe murni dengan createElement + textContent
function makePlayerRow(p) {
  const tr = document.createElement("tr");

  const tdId = document.createElement("td");
  tdId.className = "pl-id";
  tdId.textContent = String(p.id ?? "-");

  const tdName = document.createElement("td");
  const nameDiv = document.createElement("div");
  nameDiv.className = "pl-name-txt";
  const hasName = typeof p.name === "string" && p.name.length > 0;
  nameDiv.textContent = hasName ? p.name : "(Tanpa Nama)";
  if (hasName) nameDiv.title = p.name;
  tdName.appendChild(nameDiv);

  const tdPing = document.createElement("td");
  tdPing.className = "pl-ping";
  const badge = document.createElement("span");
  const lvl = pingLevel(p.ping);
  badge.className = "pl-ping-badge" + (lvl ? ` ${lvl}` : "");
  const dot = document.createElement("i");
  dot.className = "pl-pdot";
  dot.setAttribute("aria-hidden", "true");
  const txt = document.createElement("span");
  txt.textContent = typeof p.ping === "number" && p.ping >= 0 ? `${p.ping} ms` : "-";
  badge.append(dot, txt);
  tdPing.appendChild(badge);

  tr.append(tdId, tdName, tdPing);
  return tr;
}

function renderPlayersVirtualRows(force) {
  const total = plFiltered.length;
  if (total === 0) {
    plLastRangeKey = "";
    plBody.replaceChildren();
    return;
  }
  const viewH = plWrap.clientHeight > 0 ? plWrap.clientHeight : 320;
  const scrollY = Math.max(0, plWrap.scrollTop - PL_THEAD_H);
  const start = Math.max(0, Math.floor(scrollY / PL_ROW_H) - PL_OVERSCAN);
  const visible = Math.ceil(viewH / PL_ROW_H) + PL_OVERSCAN * 2;
  const end = Math.min(total, start + visible);

  const key = `${start}:${end}:${total}`;
  if (!force && key === plLastRangeKey) return;
  plLastRangeKey = key;

  const frag = document.createDocumentFragment();
  if (start > 0) frag.appendChild(makeSpacerRow(start * PL_ROW_H));
  for (let i = start; i < end; i += 1) {
    frag.appendChild(makePlayerRow(plFiltered[i]));
  }
  if (end < total) frag.appendChild(makeSpacerRow((total - end) * PL_ROW_H));
  plBody.replaceChildren(frag);
}

function renderPlayersState() {
  if (plErrorText) {
    plTable.hidden = true;
    plSkeleton.hidden = true;
    plEmpty.hidden = true;
    plErrorMsg.textContent = plErrorText;
    plError.hidden = false;
    return;
  }
  if (plFetching) {
    plTable.hidden = true;
    plEmpty.hidden = true;
    plError.hidden = true;
    plSkeleton.hidden = false;
    return;
  }
  if (plUnavailable) {
    plTable.hidden = true;
    plSkeleton.hidden = true;
    plError.hidden = true;
    plEmptyTitle.textContent = "Daftar pemain online belum tersedia";
    plEmptySub.textContent =
      "Backend query daftar pemain SA-MP (opcode d) belum diaktifkan pada Fase 2. Tidak ada data pemain palsu yang ditampilkan.";
    plEmpty.hidden = false;
    return;
  }
  if (plFiltered.length === 0) {
    plTable.hidden = true;
    plSkeleton.hidden = true;
    plError.hidden = true;
    plEmptyTitle.textContent = "Tidak ada pemain ditemukan";
    const q = plQuery.trim();
    plEmptySub.textContent = q
      ? `Tidak ada pemain yang cocok dengan "${q}".`
      : "Belum ada pemain yang sedang online di server.";
    plEmpty.hidden = false;
    return;
  }
  plSkeleton.hidden = true;
  plEmpty.hidden = true;
  plError.hidden = true;
  plTable.hidden = false;
  renderPlayersVirtualRows(true);
}

function applyPlayersFilterAndSort(resetScroll) {
  const q = plQuery.trim().toLowerCase();
  plFiltered = q
    ? plRaw.filter((p) => String(p.name || "").toLowerCase().includes(q) || String(p.id ?? "").includes(q))
    : plRaw.slice();
  plFiltered.sort(comparePlayers);
  plLastRangeKey = "";
  if (resetScroll) plWrap.scrollTop = 0;
  updatePlayersHeader();
  renderPlayersState();
}

function syncRefreshBtn() {
  const inCooldown = Date.now() < plCooldownUntil;
  btnPlRefresh.classList.toggle("is-loading", plFetching);
  btnPlRefresh.setAttribute("aria-busy", String(plFetching));
  btnPlRefresh.disabled = plFetching || inCooldown;
  btnPlRefreshTxt.textContent = plFetching ? "Memuat..." : "Refresh";
}

function startCooldown() {
  plCooldownUntil = Date.now() + PL_COOLDOWN_MS;
  if (plCooldownTimer) clearTimeout(plCooldownTimer);
  syncRefreshBtn();
  plCooldownTimer = setTimeout(() => {
    plCooldownTimer = null;
    plCooldownUntil = 0;
    syncRefreshBtn();
  }, PL_COOLDOWN_MS);
}

async function fetchPlayersList(manual = false) {
  if (plFetching) return;
  if (manual && Date.now() < plCooldownUntil) return;

  if (!invoke) {
    plUnavailable = true;
    plLoaded = false;
    plErrorText = "";
    updatePlayersHeader();
    renderPlayersState();
    return;
  }

  plFetching = true;
  plErrorText = "";
  syncRefreshBtn();
  renderPlayersState();

  try {
    const cfg = getCurrentConfigFromForm();
    const list = await invoke("query_online_players", {
      host: cfg.server_host,
      port: cfg.server_port,
    });
    plRaw = Array.isArray(list) ? list : [];
    plUnavailable = false;
    plLoaded = true;
    plUpdatedAt = Date.now();
    applyPlayersFilterAndSort(false);
  } catch (err) {
    const msg = String(err || "");
    if (/not found|unknown command|command .* not found/i.test(msg)) {
      plUnavailable = true;
      plLoaded = false;
      plErrorText = "";
    } else {
      plUnavailable = false;
      plErrorText = msg || "Tidak dapat menghubungi server.";
    }
    updatePlayersHeader();
    renderPlayersState();
  } finally {
    plFetching = false;
    if (manual) startCooldown();
    else syncRefreshBtn();
  }
}

function syncPlayersTab() {
  updateSortIndicators();
  updatePlayersHeader();
  renderPlayersState();
}

plSearch.addEventListener("input", (e) => {
  const val = e.target.value || "";
  if (plSearchTimer) clearTimeout(plSearchTimer);
  plSearchTimer = setTimeout(() => {
    plSearchTimer = null;
    plQuery = val;
    if (plLoaded) applyPlayersFilterAndSort(true);
  }, PL_DEBOUNCE_MS);
});

plWrap.addEventListener(
  "scroll",
  () => {
    if (plScrollRaf) return;
    plScrollRaf = requestAnimationFrame(() => {
      plScrollRaf = 0;
      if (plLoaded && !plErrorText) renderPlayersVirtualRows(false);
    });
  },
  { passive: true }
);

document.querySelectorAll("#plTable .pl-sort").forEach((btn) => {
  btn.addEventListener("click", () => {
    const key = btn.dataset.sort;
    if (!key) return;
    if (plSortKey === key) plSortDir = -plSortDir;
    else {
      plSortKey = key;
      plSortDir = 1;
    }
    updateSortIndicators();
    if (plLoaded) applyPlayersFilterAndSort(true);
  });
});

btnPlRefresh.addEventListener("click", () => fetchPlayersList(true));
$("btnPlRetry").addEventListener("click", () => {
  plCooldownUntil = 0;
  fetchPlayersList(true);
});

// ==========================================================================
// 4. Bootstrap Awal
// ==========================================================================
async function bootstrap() {
  discordUrlInput.value = loadLocalDiscordUrl();
  if (!invoke) {
    nicknameInput.value = "Warga_Baru";
    hostInput.value = "127.0.0.1";
    portInput.value = "7777";
    syncSummaryReadouts();
    setStatusLine(launchMessage, "Mode pratinjau HTML (jalankan melalui aplikasi Tauri untuk fitur penuh).", "");
    syncPlayersTab();
    return;
  }

  const cfg = await invoke("load_config");
  gtaPathInput.value = cfg.gta_path || "";
  nicknameInput.value = cfg.nickname || "Warga_Baru";
  hostInput.value = cfg.server_host || "127.0.0.1";
  portInput.value = String(cfg.server_port || 7777);
  manifestUrlInput.value = cfg.manifest_url || "";
  newsUrlInput.value = cfg.news_url || "";

  syncSummaryReadouts();
  if (cfg.gta_path) {
    await validatePath(cfg.gta_path);
  }
  await Promise.all([refreshServerStatus(), loadNews()]);
  syncPlayersTab();
}

bootstrap();
