/**
 * Kota Impian Roleplay — Desktop Launcher Controller (Tauri v2, Vanilla ES Module)
 * Terhubung ke command & event Rust Tauri v2:
 *   load_config, save_config, detect_gta_folder, pick_gta_folder,
 *   validate_gta_folder, query_server_status, query_online_players,
 *   fetch_news, sync_client_files (+ event sync:progress), launch_game (Metode A),
 *   open_folder, open_url.
 * Tanpa CDN, tanpa panggilan jaringan ke domain pihak ketiga, tanpa data palsu.
 */

const invoke = window.__TAURI__?.core?.invoke;
const listen = window.__TAURI__?.event?.listen;
const getCurrentWindow = window.__TAURI__?.window?.getCurrentWindow;

const DISCORD_STORAGE_KEY = "ki_launcher_discord_url";
const DEFAULT_DISCORD_PLACEHOLDER = "https://discord.gg/kotaimpian-placeholder";

// Server produksi EVOSTATE ROLEPLAY (Azure Indonesia Central).
const DEFAULT_SERVER_HOST = "play.novastate.my.id";
const DEFAULT_SERVER_PORT = 7022;

// Mode sumber GTA: "local" (Mode A) atau "server" (Mode B).
const GTA_MODE_LOCAL = "local";
const GTA_MODE_SERVER = "server";
const DEFAULT_INSTALL_DIR = "D:\\Games\\KotaImpianRP";

// Paket GTA dasar (Mode B) — TERTANAM di biner Launcher (lihat config.rs).
// Nilai yang sama ada di backend; konstanta ini hanya untuk pratinjau HTML.
const DEFAULT_BASE_GAME = {
  filename: "KotaImpian_GTA_Base.zip",
  url: "https://www.mediafire.com/file/ztf8atb7sammadm/KotaImpian_GTA_Base.zip/file",
  size_bytes: 1241969325,
  sha256: "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61",
};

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

// Elemen Beranda: Download GTA Dasar (Mode B 1-tombol)
const homeDownloadCard = $("homeDownloadCard");
const homeDownloadSize = $("homeDownloadSize");
const homeDownloadBtn = $("homeDownloadBtn");
const homeDownloadBrowserBtn = $("homeDownloadBrowserBtn");
const homeDownloadPickZipBtn = $("homeDownloadPickZipBtn");
const homeDownloadProgress = $("homeDownloadProgress");
const homeDownloadProgressFill = $("homeDownloadProgressFill");
const homeDownloadPctLabel = $("homeDownloadPctLabel");
const homeDownloadMessage = $("homeDownloadMessage");
const homeDownloadMsg = $("homeDownloadMsg");

// Elemen Self-Update Launcher
const launcherVersionPill = $("launcherVersionPill");
const checkLauncherUpdateBtn = $("checkLauncherUpdateBtn");
const installLauncherUpdateBtn = $("installLauncherUpdateBtn");
const openLauncherUpdatePageBtn = $("openLauncherUpdatePageBtn");
const launcherUpdateVersionBadge = $("launcherUpdateVersionBadge");
const launcherUpdateCurrentText = $("launcherUpdateCurrentText");
const launcherUpdateLatestText = $("launcherUpdateLatestText");
const launcherUpdateStatusText = $("launcherUpdateStatusText");
const launcherUpdateProgress = $("launcherUpdateProgress");
const launcherUpdateProgressFill = $("launcherUpdateProgressFill");
const launcherUpdatePctLabel = $("launcherUpdatePctLabel");
const launcherUpdateMessage = $("launcherUpdateMessage");
const launcherUpdateMsg = $("launcherUpdateMsg");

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

// Elemen Mode Sumber GTA
const gtaModeLocal = $("gtaModeLocal");
const gtaModeServer = $("gtaModeServer");
const gtaLocalBlock = $("gtaLocalBlock");
const gtaServerBlock = $("gtaServerBlock");
const gtaServerConfigBlock = $("gtaServerConfigBlock");
const gtaInstallDirInput = $("gtaInstallDirInput");
const gtaInstallDirHint = $("gtaInstallDirHint");
const baseGameUrlInput = $("baseGameUrlInput");
const baseGameShaInput = $("baseGameShaInput");
const baseGameSizeInput = $("baseGameSizeInput");
const baseGameConfigHint = $("baseGameConfigHint");

// Elemen endpoint metadata pembaruan Launcher
const launcherUpdateUrlInput = $("launcherUpdateUrlInput");

// Elemen Panel Mode B (unduhan GTA dasar)
const baseGamePanel = $("baseGamePanel");
const baseGameStageBadge = $("baseGameStageBadge");
const baseGameTargetPath = $("baseGameTargetPath");
const baseGameSourceText = $("baseGameSourceText");
const baseGameMessage = $("baseGameMessage");
const baseGamePctLabel = $("baseGamePctLabel");
const baseGameProgressFill = $("baseGameProgressFill");
const baseGameSpeedVal = $("baseGameSpeedVal");
const baseGameFileVal = $("baseGameFileVal");
const baseGameBytesVal = $("baseGameBytesVal");
const baseGameDoneVal = $("baseGameDoneVal");
const baseGameDownloadBtn = $("baseGameDownloadBtn");
const baseGameBrowserBtn = $("baseGameBrowserBtn");
const baseGamePickZipBtn = $("baseGamePickZipBtn");
const baseGamePickDirBtn = $("baseGamePickDirBtn");
const baseGameMsg = $("baseGameMsg");

let gtaIsValid = false;
let syncRunningFromPlay = false;
let gtaSourceMode = GTA_MODE_LOCAL;
let baseGameRunning = false;

// Build Player vs Developer (feature Cargo `dev-tools` di backend Rust).
// `false` -> enam bagian konfigurasi infrastruktur disembunyikan penuh.
let isDeveloperBuild = false;

// Konfigurasi infrastruktur aktif (diisi dari `config.json` / endpoint remote).
let activeConfig = null;

// Elemen Developer-only (panel payload remote config).
const devToolsPanel = $("devToolsPanel");
const devToolsMsg = $("devToolsMsg");
const copyLauncherUpdateJsonBtn = $("copyLauncherUpdateJsonBtn");
const copyRemoteConfigJsonBtn = $("copyRemoteConfigJsonBtn");
const syncRemoteConfigBtn = $("syncRemoteConfigBtn");

// State self-update Launcher
let launcherUpdateMeta = null;
let launcherUpdateBusy = false;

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

function currentGtaSourceMode() {
  return gtaModeServer && gtaModeServer.checked ? GTA_MODE_SERVER : GTA_MODE_LOCAL;
}

function getCurrentConfigFromForm() {
  // Pada build Player, keenam field infrastruktur TIDAK boleh diedit pemain:
  // nilainya selalu diambil dari `activeConfig` (hasil sinkronisasi endpoint
  // jarak jauh / cache lokal) sehingga pemain tidak pernah melihat atau
  // mengisi URL maupun alamat server sendiri.
  const infra = isDeveloperBuild
    ? {
      server_host: hostInput.value.trim() || DEFAULT_SERVER_HOST,
      server_port: Number(portInput.value) || DEFAULT_SERVER_PORT,
      manifest_url: manifestUrlInput.value.trim(),
      news_url: newsUrlInput.value.trim(),
      launcher_update_url: launcherUpdateUrlInput ? launcherUpdateUrlInput.value.trim() : "",
      base_game: {
        filename: DEFAULT_BASE_GAME.filename,
        url: baseGameUrlInput.value.trim() || DEFAULT_BASE_GAME.url,
        size_bytes: Number(baseGameSizeInput.value) || DEFAULT_BASE_GAME.size_bytes,
        sha256: baseGameShaInput.value.trim() || DEFAULT_BASE_GAME.sha256,
        parts: [],
      },
      discord_url: discordUrlInput.value.trim(),
    }
    : {
      server_host: activeConfig?.server_host || DEFAULT_SERVER_HOST,
      server_port: Number(activeConfig?.server_port) || DEFAULT_SERVER_PORT,
      manifest_url: activeConfig?.manifest_url || "",
      news_url: activeConfig?.news_url || "",
      launcher_update_url: activeConfig?.launcher_update_url || "",
      base_game: {
        filename: activeConfig?.base_game?.filename || DEFAULT_BASE_GAME.filename,
        url: activeConfig?.base_game?.url || DEFAULT_BASE_GAME.url,
        size_bytes: Number(activeConfig?.base_game?.size_bytes) || DEFAULT_BASE_GAME.size_bytes,
        sha256: activeConfig?.base_game?.sha256 || DEFAULT_BASE_GAME.sha256,
        parts: Array.isArray(activeConfig?.base_game?.parts) ? activeConfig.base_game.parts : [],
      },
      discord_url: activeConfig?.discord_url || "",
    };

  return {
    gta_path: gtaPathInput.value.trim(),
    nickname: nicknameInput.value.trim(),
    server_host: infra.server_host,
    server_port: infra.server_port,
    manifest_url: infra.manifest_url,
    news_url: infra.news_url,
    discord_url: infra.discord_url,
    gta_source_mode: currentGtaSourceMode(),
    gta_install_dir: gtaInstallDirInput.value.trim() || DEFAULT_INSTALL_DIR,
    base_game: infra.base_game,
    launcher_update_url: infra.launcher_update_url,
  };
}

/**
 * Terapkan mode build (Player / Developer) ke UI.
 *
 * Build Player  -> seluruh elemen `data-dev-only` disembunyikan penuh.
 * Build Developer -> elemen `data-dev-only` ditampilkan kembali.
 */
function applyBuildMode() {
  // Class pada <body> mengunci CSS: `body.ki-player-build [data-dev-only]`
  // disembunyikan penuh pada build Player, sedangkan build Developer tetap
  // menampilkan seluruh bagian konfigurasi infrastruktur.
  document.body.classList.toggle("ki-player-build", !isDeveloperBuild);
  document.body.classList.toggle("ki-developer-build", isDeveloperBuild);

  document.querySelectorAll("[data-dev-only]").forEach((el) => {
    el.classList.toggle("is-hidden", !isDeveloperBuild);
    if (!isDeveloperBuild) {
      el.setAttribute("hidden", "");
    } else if (el.id !== "gtaServerConfigBlock") {
      el.removeAttribute("hidden");
    }
  });

  // Pada build Player, input infrastruktur dikunci (readonly + disabled)
  // supaya tidak dapat diedit lewat UI walau markup terlihat di DevTools.
  if (!isDeveloperBuild) {
    [hostInput, portInput, manifestUrlInput, newsUrlInput, discordUrlInput, launcherUpdateUrlInput,
      baseGameUrlInput, baseGameShaInput, baseGameSizeInput]
      .filter(Boolean)
      .forEach((input) => {
        input.readOnly = true;
        input.disabled = true;
      });
  } else {
    [hostInput, portInput, manifestUrlInput, newsUrlInput, discordUrlInput, launcherUpdateUrlInput,
      baseGameUrlInput, baseGameShaInput, baseGameSizeInput]
      .filter(Boolean)
      .forEach((input) => {
        input.readOnly = false;
        input.disabled = false;
      });
  }

  if (devToolsPanel) {
    devToolsPanel.hidden = !isDeveloperBuild;
  }

  // Badge mode pada header tab Pengaturan.
  const modeBadge = document.querySelector("#view-settings .panel-head .ki-badge");
  if (modeBadge && isDeveloperBuild) {
    modeBadge.textContent = "Developer · dev-tools";
  }
}

/**
 * Salin teks ke clipboard (dengan fallback `execCommand` untuk WebView lama).
 */
async function copyTextToClipboard(text) {
  if (!text) return false;
  try {
    if (navigator.clipboard?.writeText) {
      await navigator.clipboard.writeText(text);
      return true;
    }
  } catch {
    // Abaikan dan lanjut ke fallback.
  }
  try {
    const ta = document.createElement("textarea");
    ta.value = text;
    ta.setAttribute("readonly", "");
    ta.style.position = "fixed";
    ta.style.opacity = "0";
    document.body.appendChild(ta);
    ta.select();
    const ok = document.execCommand("copy");
    document.body.removeChild(ta);
    return ok;
  } catch {
    return false;
  }
}

/**
 * Susun payload `launcher-update.json` siap unggah ke Worker Cloudflare
 * `launcher-update` (blok `launcher_update` + blok `remote_config`).
 */
function buildLauncherUpdatePayload(cfg) {
  const source = cfg || activeConfig || {};
  const bg = source.base_game || {};
  return {
    launcher_update: {
      version: launcherVersionPill ? launcherVersionPill.textContent.replace(/^v/, "") : "0.1.2",
      url: "",
      size_bytes: 0,
      sha256: "",
    },
    remote_config: {
      base_game: {
        filename: bg.filename || DEFAULT_BASE_GAME.filename,
        url: bg.url || DEFAULT_BASE_GAME.url,
        size_bytes: Number(bg.size_bytes) || DEFAULT_BASE_GAME.size_bytes,
        sha256: bg.sha256 || DEFAULT_BASE_GAME.sha256,
      },
      manifest_url: source.manifest_url || "",
      launcher_update_url: source.launcher_update_url || "",
      news_feed_url: source.news_url || "",
      discord_url: source.discord_url || "",
      server: {
        host: source.server_host || DEFAULT_SERVER_HOST,
        port: Number(source.server_port) || DEFAULT_SERVER_PORT,
      },
    },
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

// --------------------------------------------------------------------------
// Mode Sumber GTA: Mode A (local) vs Mode B (server)
// --------------------------------------------------------------------------
function applyGtaSourceMode() {
  gtaSourceMode = currentGtaSourceMode();
  const isServer = gtaSourceMode === GTA_MODE_SERVER;

  if (gtaLocalBlock) gtaLocalBlock.hidden = isServer;
  if (gtaServerBlock) gtaServerBlock.hidden = !isServer;
  // Konfigurasi paket GTA dasar hanya tampil pada build Developer.
  if (gtaServerConfigBlock) gtaServerConfigBlock.hidden = !isServer || !isDeveloperBuild;
  if (baseGamePanel) baseGamePanel.hidden = !isServer;

  // Badge Mode A / Mode B pada header tab Pengaturan.
  const modeBadge = document.querySelector("#view-settings .panel-head .ki-badge");
  if (modeBadge) {
    modeBadge.textContent = isServer ? "Mode B · Unduh dari Server" : "Mode A · HKCU\\Software\\SAMP";
  }

  // Kesiapan klien di Beranda mengikuti mode aktif.
  if (quickGtaState) {
    if (isServer) {
      const target = gtaInstallDirInput.value.trim() || DEFAULT_INSTALL_DIR;
      quickGtaState.textContent = "Mode B (unduh dari server)";
      quickGtaState.className = "warn";
      quickGtaState.title = target;
    } else if (gtaIsValid) {
      quickGtaState.textContent = "Siap (0.3.DL-R1)";
      quickGtaState.className = "ok";
    }
  }

  const launchBadge = document.querySelector("#view-settings .panel-head .ki-badge");
  if (launchBadge && isServer) {
    launchBadge.textContent = "Mode B · Unduh dari Server";
  }

  // Panel Mode B: ringkasan sumber unduhan.
  if (baseGameTargetPath) {
    baseGameTargetPath.textContent = gtaInstallDirInput.value.trim() || DEFAULT_INSTALL_DIR;
  }
  if (baseGameSourceText) {
    const url = isDeveloperBuild
      ? baseGameUrlInput.value.trim()
      : activeConfig?.base_game?.url || DEFAULT_BASE_GAME.url;
    baseGameSourceText.textContent = url || "Belum diatur (atur di Pengaturan)";
    baseGameSourceText.title = url || "";
  }
}

function formatBytes(bytes) {
  const n = Number(bytes);
  if (!Number.isFinite(n) || n <= 0) return "-";
  const units = ["B", "KB", "MB", "GB", "TB"];
  let value = n;
  let idx = 0;
  while (value >= 1024 && idx < units.length - 1) {
    value /= 1024;
    idx += 1;
  }
  return `${value.toFixed(value >= 10 || idx === 0 ? 0 : 2)} ${units[idx]}`;
}

function setBaseGameProgress(pct) {
  const clamped = Math.max(0, Math.min(100, Math.round(Number(pct) || 0)));
  if (baseGameProgressFill) baseGameProgressFill.style.width = `${clamped}%`;
  if (baseGamePctLabel) baseGamePctLabel.textContent = `${clamped}%`;
}

function setBaseGameRunning(running) {
  baseGameRunning = running;
  [baseGameDownloadBtn, baseGameBrowserBtn, baseGamePickZipBtn, baseGamePickDirBtn]
    .filter(Boolean)
    .forEach((b) => {
      b.disabled = running;
    });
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
  if (!invoke || !pathStr) return false;
  try {
    const res = await invoke("validate_gta_folder", { path: pathStr });
    setGtaHint(res.valid, res.message, pathStr);
    return Boolean(res.valid);
  } catch (err) {
    setGtaHint(false, String(err), pathStr);
    return false;
  }
}

async function handlePickGtaFolder() {
  if (!invoke) return;
  try {
    const picked = await invoke("pick_gta_folder");
    if (picked) {
      gtaPathInput.value = picked;
      const valid = await validatePath(picked);
      syncSummaryReadouts();
      if (valid) {
        try {
          await invoke("save_config", { config: getCurrentConfigFromForm() });
        } catch {
          // Pengaturan tetap bisa disimpan manual lewat tab Pengaturan
        }
      }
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
      const valid = await validatePath(detected);
      syncSummaryReadouts();
      if (valid) {
        try {
          await invoke("save_config", { config: getCurrentConfigFromForm() });
        } catch {
          // Abaikan jika gagal simpan otomatis
        }
      }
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
  setProgress(0);
  updateMessage.textContent = "Memulai pemeriksaan manifest & hash SHA-256...";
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

// ==========================================================================
// 2c. Mode B — Unduh GTA Dasar dari Server (MediaFire)
//     Alur: unduh paket -> verifikasi SHA-256 -> ekstrak -> hapus arsip ->
//     sinkronisasi manifest.json (cef/client.dll & cef/renderer.exe terbaru).
//     Fallback: captcha MediaFire -> "Buka di Browser" + "Pilih File .zip".
// ==========================================================================
function buildBaseGamePackage() {
  return {
    filename: DEFAULT_BASE_GAME.filename,
    url: baseGameUrlInput.value.trim() || DEFAULT_BASE_GAME.url,
    size_bytes: Number(baseGameSizeInput.value) || DEFAULT_BASE_GAME.size_bytes,
    sha256: baseGameShaInput.value.trim() || DEFAULT_BASE_GAME.sha256,
    parts: [],
  };
}

function baseGameTargetDir() {
  return gtaInstallDirInput.value.trim() || DEFAULT_INSTALL_DIR;
}

function resetBaseGameMetrics() {
  setBaseGameProgress(0);
  if (baseGameSpeedVal) baseGameSpeedVal.textContent = "- MB/s";
  if (baseGameFileVal) baseGameFileVal.textContent = "-";
  if (baseGameBytesVal) baseGameBytesVal.textContent = "-";
  if (baseGameDoneVal) baseGameDoneVal.textContent = "-";
  if (baseGameStageBadge) {
    baseGameStageBadge.textContent = "siap";
    baseGameStageBadge.className = "ki-badge ki-badge--gold";
  }
}

async function syncRuntimeAfterInstall(targetDir) {
  const cfg = getCurrentConfigFromForm();
  if (!cfg.manifest_url) {
    setStatusLine(
      baseGameMsg,
      "Instalasi GTA:SA selesai. Isi Manifest URL di Pengaturan untuk sinkronisasi runtime CEF.",
      "is-ok"
    );
    return;
  }
  try {
    const report = await invoke("sync_client_files", {
      gtaPath: targetDir,
      manifestUrl: cfg.manifest_url,
    });
    setStatusLine(
      baseGameMsg,
      `Instalasi selesai + runtime CEF tersinkron (v${report.version}): ${report.downloaded} diunduh, ${report.verified_existing} sudah cocok.`,
      "is-ok"
    );
    if (baseGameDoneVal) baseGameDoneVal.textContent = "CEF OK";
  } catch (err) {
    setStatusLine(
      baseGameMsg,
      `Instalasi GTA:SA selesai, tetapi sinkronisasi runtime CEF gagal: ${err}`,
      "is-err"
    );
  }
}

async function runBaseGameDownload() {
  if (!invoke || baseGameRunning) return;
  const pkg = buildBaseGamePackage();
  const target = baseGameTargetDir();

  if (!pkg.url) {
    setStatusLine(
      baseGameMsg,
      "URL paket GTA dasar belum diatur. Buka Pengaturan dan isi kolom Konfigurasi Paket GTA Dasar.",
      "is-err"
    );
    activateView("settings");
    baseGameUrlInput.focus();
    return;
  }

  setBaseGameRunning(true);
  resetBaseGameMetrics();
  setStatusLine(baseGameMsg, "Menyiapkan unduhan paket GTA dasar...", "");

  try {
    await invoke("save_config", { config: getCurrentConfigFromForm() });
    const report = await invoke("install_base_game", { targetDir: target, package: pkg });
    if (baseGameDoneVal) baseGameDoneVal.textContent = `${report.files_installed} file`;
    if (baseGameTargetPath) baseGameTargetPath.textContent = report.installed_path;
    await syncRuntimeAfterInstall(report.installed_path);
  } catch (err) {
    setStatusLine(
      baseGameMsg,
      `Gagal mengunduh GTA dasar: ${err}. Bila MediaFire menampilkan captcha, gunakan tombol 'Buka di Browser' lalu 'Pilih File .zip Hasil Unduhan'.`,
      "is-err"
    );
  } finally {
    setBaseGameRunning(false);
  }
}

async function pickAndInstallBaseGameZip() {
  if (!invoke || baseGameRunning) return;
  let picked = null;
  try {
    picked = await invoke("pick_base_archive");
  } catch (err) {
    setStatusLine(baseGameMsg, `Gagal membuka pemilih berkas: ${err}`, "is-err");
    return;
  }
  if (!picked) return;

  const target = baseGameTargetDir();
  const expectedSha = baseGameShaInput.value.trim();

  setBaseGameRunning(true);
  resetBaseGameMetrics();
  setStatusLine(baseGameMsg, "Memasang GTA dari arsip lokal yang dipilih...", "");

  try {
    await invoke("save_config", { config: getCurrentConfigFromForm() });
    const report = await invoke("install_base_game_from_file", {
      archivePath: picked,
      targetDir: target,
      expectedSha256: expectedSha,
    });
    if (baseGameDoneVal) baseGameDoneVal.textContent = `${report.files_installed} file`;
    if (baseGameTargetPath) baseGameTargetPath.textContent = report.installed_path;
    await syncRuntimeAfterInstall(report.installed_path);
  } catch (err) {
    setStatusLine(baseGameMsg, `Gagal memasang arsip .zip: ${err}`, "is-err");
  } finally {
    setBaseGameRunning(false);
  }
}

async function openBaseGameInBrowser() {
  if (!invoke) return;
  const url = baseGameUrlInput.value.trim();
  if (!url) {
    setStatusLine(
      baseGameMsg,
      "URL paket GTA dasar belum diatur. Buka Pengaturan dan isi kolom Konfigurasi Paket GTA Dasar.",
      "is-err"
    );
    activateView("settings");
    baseGameUrlInput.focus();
    return;
  }
  try {
    await invoke("open_base_game_in_browser", { url });
    setStatusLine(
      baseGameMsg,
      "Halaman unduhan dibuka di browser. Selesaikan unduhan, lalu tekan 'Pilih File .zip Hasil Unduhan'.",
      ""
    );
  } catch (err) {
    setStatusLine(baseGameMsg, `Gagal membuka browser: ${err}`, "is-err");
  }
}

// ---------------------------------------------------------------------------
// 2d. Beranda — Download GTA Dasar (1 tombol) Mode B
//    Paket GTA dasar TERTANAM di biner: pemain baru cukup menekan
//    satu tombol "Download GTA Dasar (1,16 GB)" tanpa membuka Pengaturan.
// ---------------------------------------------------------------------------
function setHomeDownloadVisible(visible) {
  if (homeDownloadCard) homeDownloadCard.hidden = !visible;
}

function setHomeDownloadProgress(pct) {
  const clamped = Math.max(0, Math.min(100, Math.round(Number(pct) || 0)));
  if (homeDownloadProgressFill) homeDownloadProgressFill.style.width = `${clamped}%`;
  if (homeDownloadPctLabel) homeDownloadPctLabel.textContent = `${clamped}%`;
}

function setHomeDownloadRunning(running) {
  [homeDownloadBtn, homeDownloadBrowserBtn, homeDownloadPickZipBtn]
    .filter(Boolean)
    .forEach((b) => {
      b.disabled = running;
    });
  if (running && homeDownloadProgress) homeDownloadProgress.hidden = false;
}

/**
 * Tampilkan kartu Download GTA Dasar bila `gta_sa.exe` belum ditemukan di
 * folder instalasi Mode B.
 */
async function refreshHomeDownloadCard() {
  if (!homeDownloadCard) return;
  const cfg = getCurrentConfigFromForm();
  const target = cfg.gta_install_dir || DEFAULT_INSTALL_DIR;

  let gtaPresent = false;
  if (invoke) {
    try {
      const res = await invoke("validate_gta_folder", { path: target });
      gtaPresent = Boolean(res && res.valid);
    } catch {
      gtaPresent = false;
    }
  }

  setHomeDownloadVisible(!gtaPresent);
  if (homeDownloadSize) {
    homeDownloadSize.textContent = formatBytes(DEFAULT_BASE_GAME.size_bytes);
  }
}

async function runHomeBaseGameDownload() {
  if (!invoke || baseGameRunning) return;
  const pkg = buildBaseGamePackage();
  const target = baseGameTargetDir();

  setBaseGameRunning(true);
  setHomeDownloadRunning(true);
  resetBaseGameMetrics();
  setHomeDownloadProgress(0);
  setStatusLine(homeDownloadMsg, "Menyiapkan unduhan paket GTA dasar (1,16 GB)...", "");

  try {
    await invoke("save_config", { config: getCurrentConfigFromForm() });
    const report = await invoke("install_base_game", { targetDir: target, package: pkg });
    setStatusLine(
      homeDownloadMsg,
      `Instalasi GTA:SA selesai (${report.files_installed} file) di ${report.installed_path}.`,
      "is-ok"
    );
    await refreshHomeDownloadCard();
  } catch (err) {
    setStatusLine(
      homeDownloadMsg,
      `Gagal mengunduh GTA dasar: ${err}. Bila MediaFire menampilkan captcha, gunakan 'Buka di Browser' lalu 'Pilih File .zip Hasil Unduhan'.`,
      "is-err"
    );
  } finally {
    setBaseGameRunning(false);
    setHomeDownloadRunning(false);
  }
}

async function openHomeBaseGameInBrowser() {
  if (!invoke) return;
  const url = baseGameUrlInput.value.trim() || DEFAULT_BASE_GAME.url;
  try {
    await invoke("open_base_game_in_browser", { url });
    setStatusLine(
      homeDownloadMsg,
      "Halaman unduhan dibuka di browser. Selesaikan unduhan, lalu tekan 'Pilih File .zip Hasil Unduhan'.",
      ""
    );
  } catch (err) {
    setStatusLine(homeDownloadMsg, `Gagal membuka browser: ${err}`, "is-err");
  }
}

async function pickAndInstallBaseGameZipFromHome() {
  if (!invoke || baseGameRunning) return;
  let picked = null;
  try {
    picked = await invoke("pick_base_archive");
  } catch (err) {
    setStatusLine(homeDownloadMsg, `Gagal membuka pemilih berkas: ${err}`, "is-err");
    return;
  }
  if (!picked) return;

  const target = baseGameTargetDir();
  const expectedSha = baseGameShaInput.value.trim() || DEFAULT_BASE_GAME.sha256;

  setBaseGameRunning(true);
  setHomeDownloadRunning(true);
  resetBaseGameMetrics();
  setStatusLine(homeDownloadMsg, "Memasang GTA dari arsip .zip lokal yang dipilih...", "");

  try {
    await invoke("save_config", { config: getCurrentConfigFromForm() });
    const report = await invoke("install_base_game_from_file", {
      archivePath: picked,
      targetDir: target,
      expectedSha256: expectedSha,
    });
    setStatusLine(
      homeDownloadMsg,
      `Instalasi GTA:SA selesai (${report.files_installed} file) di ${report.installed_path}.`,
      "is-ok"
    );
    await refreshHomeDownloadCard();
  } catch (err) {
    setStatusLine(homeDownloadMsg, `Gagal memasang arsip .zip: ${err}`, "is-err");
  } finally {
    setBaseGameRunning(false);
    setHomeDownloadRunning(false);
  }
}

async function handlePickInstallDir() {
  if (!invoke) return;
  try {
    const picked = await invoke("pick_install_dir");
    if (picked) {
      gtaInstallDirInput.value = picked;
      if (baseGameTargetPath) baseGameTargetPath.textContent = picked;
      gtaInstallDirHint.textContent = `Folder tujuan: ${picked}`;
      gtaInstallDirHint.className = "ki-hint ok";
    }
  } catch (err) {
    gtaInstallDirHint.textContent = `Gagal memilih folder: ${err}`;
    gtaInstallDirHint.className = "ki-hint err";
  }
}

// ---------------------------------------------------------------------------
// 2e. Self-Update Launcher — "Cek & Update Launcher"
// ---------------------------------------------------------------------------
function setLauncherUpdateProgress(pct) {
  const clamped = Math.max(0, Math.min(100, Math.round(Number(pct) || 0)));
  if (launcherUpdateProgressFill) launcherUpdateProgressFill.style.width = `${clamped}%`;
  if (launcherUpdatePctLabel) launcherUpdatePctLabel.textContent = `${clamped}%`;
}

function setLauncherUpdateBusy(busy) {
  launcherUpdateBusy = busy;
  if (checkLauncherUpdateBtn) checkLauncherUpdateBtn.disabled = busy;
  if (installLauncherUpdateBtn) installLauncherUpdateBtn.disabled = busy;
}

function renderLauncherUpdateCheck(res) {
  if (!res) return;
  launcherUpdateMeta = res;

  const current = res.current_version || "-";
  const latest = res.latest_version || "-";

  if (launcherUpdateCurrentText) launcherUpdateCurrentText.textContent = `v${current}`;
  if (launcherUpdateLatestText) launcherUpdateLatestText.textContent = `v${latest}`;
  if (launcherUpdateVersionBadge) launcherUpdateVersionBadge.textContent = `v${latest}`;
  if (launcherUpdateStatusText) launcherUpdateStatusText.textContent = res.message || "";

  if (launcherVersionPill) {
    launcherVersionPill.textContent = `v${current}`;
    launcherVersionPill.title = `Versi Launcher aktif: v${current}`;
  }

  const hasUpdate = Boolean(res.update_available);
  if (installLauncherUpdateBtn) {
    installLauncherUpdateBtn.hidden = !hasUpdate;
    installLauncherUpdateBtn.textContent = hasUpdate ? `Update Launcher ke v${latest}` : "Update Launcher";
  }
  if (openLauncherUpdatePageBtn) {
    openLauncherUpdatePageBtn.hidden = !hasUpdate || !res.url;
  }

  if (hasUpdate) {
    setStatusLine(
      launcherUpdateMsg,
      `Pembaruan tersedia: v${current} → v${latest}. Tekan 'Update Launcher ke v${latest}'.`,
      ""
    );
  } else {
    setStatusLine(launcherUpdateMsg, "Launcher sudah versi terbaru.", "is-ok");
  }
}

async function checkLauncherUpdate() {
  if (!invoke || launcherUpdateBusy) return;
  setLauncherUpdateBusy(true);
  if (launcherUpdateStatusText) launcherUpdateStatusText.textContent = "Memeriksa versi terbaru...";
  try {
    // Sinkronisasi konfigurasi infrastruktur dari endpoint bootstrap:
    // setiap kali pemain menekan "Cek Update Launcher", keenam nilai
    // infrastruktur ditarik ulang (nilai manual pemain DIABAIKAN).
    try {
      const syncResult = await invoke("sync_remote_config");
      if (syncResult?.config) {
        activeConfig = syncResult.config;
        const sc = syncResult.config;
        hostInput.value = sc.server_host || DEFAULT_SERVER_HOST;
        portInput.value = String(sc.server_port || DEFAULT_SERVER_PORT);
        manifestUrlInput.value = sc.manifest_url || "";
        newsUrlInput.value = sc.news_url || "";
        if (launcherUpdateUrlInput) launcherUpdateUrlInput.value = sc.launcher_update_url || "";
        const bg = sc.base_game || {};
        baseGameUrlInput.value = bg.url || DEFAULT_BASE_GAME.url;
        baseGameShaInput.value = bg.sha256 || DEFAULT_BASE_GAME.sha256;
        baseGameSizeInput.value = String(bg.size_bytes || DEFAULT_BASE_GAME.size_bytes);
        if ((sc.discord_url || "").trim()) {
          discordUrlInput.value = sc.discord_url.trim();
        }
      }
    } catch {
      // Offline: config lokal (cache) tetap dipakai.
    }

    const cfg = getCurrentConfigFromForm();
    const res = await invoke("check_launcher_update", {
      manifestUrl: cfg.manifest_url || null,
      updateUrl: cfg.launcher_update_url || null,
    });
    renderLauncherUpdateCheck(res);
  } catch (err) {
    setStatusLine(launcherUpdateMsg, `Gagal memeriksa pembaruan: ${err}`, "is-err");
    if (launcherUpdateStatusText) {
      launcherUpdateStatusText.textContent = "Pemeriksaan pembaruan gagal. Periksa koneksi internet.";
    }
  } finally {
    setLauncherUpdateBusy(false);
  }
}

async function installLauncherUpdate() {
  if (!invoke || launcherUpdateBusy) return;
  if (!launcherUpdateMeta) {
    setStatusLine(launcherUpdateMsg, "Tekan 'Cek Update Launcher' terlebih dahulu.", "is-err");
    return;
  }

  const meta = {
    version: launcherUpdateMeta.latest_version || "",
    url: launcherUpdateMeta.url || "",
    size_bytes: Number(launcherUpdateMeta.size_bytes) || 0,
    sha256: launcherUpdateMeta.sha256 || "",
  };

  if (!meta.url) {
    setStatusLine(launcherUpdateMsg, "URL installer belum tersedia. Periksa sumber metadata pembaruan.", "is-err");
    return;
  }

  setLauncherUpdateBusy(true);
  if (launcherUpdateProgress) launcherUpdateProgress.hidden = false;
  setLauncherUpdateProgress(0);
  setStatusLine(launcherUpdateMsg, "Mengunduh installer Launcher baru...", "");

  try {
    await invoke("install_launcher_update", { meta, silent: false });
    setStatusLine(
      launcherUpdateMsg,
      "Installer dijalankan. Launcher akan ditutup agar installer dapat menimpa berkas lama.",
      "is-ok"
    );
  } catch (err) {
    setStatusLine(launcherUpdateMsg, `Gagal memasang pembaruan: ${err}`, "is-err");
    if (launcherUpdateProgress) launcherUpdateProgress.hidden = true;
  } finally {
    setLauncherUpdateBusy(false);
  }
}

async function openLauncherUpdatePage() {
  if (!invoke || !launcherUpdateMeta?.url) return;
  try {
    await invoke("open_url", { url: launcherUpdateMeta.url });
    setStatusLine(
      launcherUpdateMsg,
      "Halaman installer dibuka di browser. Unduh manual bila unduhan otomatis gagal.",
      ""
    );
  } catch (err) {
    setStatusLine(launcherUpdateMsg, `Gagal membuka halaman installer: ${err}`, "is-err");
  }
}

baseGameDownloadBtn.addEventListener("click", runBaseGameDownload);
baseGameBrowserBtn.addEventListener("click", openBaseGameInBrowser);
baseGamePickZipBtn.addEventListener("click", pickAndInstallBaseGameZip);
$("baseGameGoSettingsBtn").addEventListener("click", () => activateView("settings"));
baseGamePickDirBtn.addEventListener("click", handlePickInstallDir);
$("browseInstallDirBtn").addEventListener("click", handlePickInstallDir);

// Tombol Beranda — Download GTA Dasar (Mode B 1 tombol)
if (homeDownloadBtn) homeDownloadBtn.addEventListener("click", runHomeBaseGameDownload);
if (homeDownloadBrowserBtn) homeDownloadBrowserBtn.addEventListener("click", openHomeBaseGameInBrowser);
if (homeDownloadPickZipBtn) {
  homeDownloadPickZipBtn.addEventListener("click", pickAndInstallBaseGameZipFromHome);
}

// ==========================================================================
// 2f. Developer Tools (HANYA build dengan feature Cargo `dev-tools`)
//     Panel payload siap unggah ke Worker Cloudflare `launcher-update`.
// ==========================================================================
async function handleCopyLauncherUpdateJson() {
  const payload = buildLauncherUpdatePayload(getCurrentConfigFromForm());
  const json = JSON.stringify(payload, null, 2);
  const ok = await copyTextToClipboard(json);
  setStatusLine(
    devToolsMsg,
    ok
      ? "JSON launcher-update.json disalin. Tempel ke Worker Cloudflare `launcher-update` (deploy) lalu unggah."
      : "Gagal menyalin ke clipboard. Salin manual dari log.",
    ok ? "is-ok" : "is-err"
  );
}

async function handleCopyRemoteConfigJson() {
  const payload = buildLauncherUpdatePayload(getCurrentConfigFromForm());
  const json = JSON.stringify(payload.remote_config, null, 2);
  const ok = await copyTextToClipboard(json);
  setStatusLine(
    devToolsMsg,
    ok
      ? "Blok JSON remote_config disalin (tempel ke dalam launcher-update.json)."
      : "Gagal menyalin ke clipboard. Salin manual dari log.",
    ok ? "is-ok" : "is-err"
  );
}

async function handleSyncRemoteConfig() {
  if (!invoke) return;
  setStatusLine(devToolsMsg, "Mengambil launcher-update.json dari endpoint bootstrap...", "");
  try {
    const res = await invoke("sync_remote_config");
    if (res?.config) {
      activeConfig = res.config;
      hostInput.value = res.config.server_host || DEFAULT_SERVER_HOST;
      portInput.value = String(res.config.server_port || DEFAULT_SERVER_PORT);
      manifestUrlInput.value = res.config.manifest_url || "";
      newsUrlInput.value = res.config.news_url || "";
      if (launcherUpdateUrlInput) launcherUpdateUrlInput.value = res.config.launcher_update_url || "";
      const bg = res.config.base_game || {};
      baseGameUrlInput.value = bg.url || DEFAULT_BASE_GAME.url;
      baseGameShaInput.value = bg.sha256 || DEFAULT_BASE_GAME.sha256;
      baseGameSizeInput.value = String(bg.size_bytes || DEFAULT_BASE_GAME.size_bytes);
    }
    setStatusLine(devToolsMsg, res?.message || "Sinkronisasi selesai.", res?.source === "remote" ? "is-ok" : "");
  } catch (err) {
    setStatusLine(devToolsMsg, `Gagal mengambil konfigurasi jarak jauh: ${err}`, "is-err");
  }
}

if (copyLauncherUpdateJsonBtn) {
  copyLauncherUpdateJsonBtn.addEventListener("click", handleCopyLauncherUpdateJson);
}
if (copyRemoteConfigJsonBtn) {
  copyRemoteConfigJsonBtn.addEventListener("click", handleCopyRemoteConfigJson);
}
if (syncRemoteConfigBtn) {
  syncRemoteConfigBtn.addEventListener("click", handleSyncRemoteConfig);
}

// Tombol self-update Launcher
if (checkLauncherUpdateBtn) checkLauncherUpdateBtn.addEventListener("click", checkLauncherUpdate);
if (installLauncherUpdateBtn) installLauncherUpdateBtn.addEventListener("click", installLauncherUpdate);
if (openLauncherUpdatePageBtn) {
  openLauncherUpdatePageBtn.addEventListener("click", openLauncherUpdatePage);
}

$("resetInstallDirBtn").addEventListener("click", () => {
  gtaInstallDirInput.value = DEFAULT_INSTALL_DIR;
  if (baseGameTargetPath) baseGameTargetPath.textContent = DEFAULT_INSTALL_DIR;
  gtaInstallDirHint.textContent = `Folder default: ${DEFAULT_INSTALL_DIR}`;
  gtaInstallDirHint.className = "ki-hint";
});

[gtaModeLocal, gtaModeServer].filter(Boolean).forEach((radio) => {
  radio.addEventListener("change", () => {
    applyGtaSourceMode();
    syncSummaryReadouts();
  });
});

[baseGameUrlInput, baseGameShaInput, baseGameSizeInput].filter(Boolean).forEach((input) => {
  input.addEventListener("input", () => {
    applyGtaSourceMode();
  });
});

$("logoutDiscord").addEventListener("click", async () => {
  if (!invoke || playBtn.disabled) return;
  playBtn.disabled = true;
  try {
    await invoke("logout_discord");
    setStatusLine(launchMessage, "Sesi Discord di perangkat ini telah dicabut.", "is-ok");
  } catch (err) { setStatusLine(launchMessage, String(err), "is-err"); }
  finally { playBtn.disabled = false; }
});
playBtn.addEventListener("click", async () => {
  if (!invoke) {
    setStatusLine(launchMessage, "Mode pratinjau HTML (jalankan melalui aplikasi Tauri untuk peluncuran game).", "");
    return;
  }
  const cfg = getCurrentConfigFromForm();

  // Mode B: GTA belum terpasang -> arahkan ke alur unduh paket GTA dasar.
  if (cfg.gta_source_mode === GTA_MODE_SERVER) {
    const target = cfg.gta_install_dir || DEFAULT_INSTALL_DIR;
    setStatusLine(
      launchMessage,
      "Mode B aktif: GTA:SA belum terpasang. Gunakan tab 'Update CEF' untuk mengunduh paket GTA dasar, lalu tekan Login Discord & Main.",
      ""
    );
    activateView("updater");
    if (baseGameTargetPath) baseGameTargetPath.textContent = target;
    return;
  }

  playBtn.disabled = true;
  verifyBtn.disabled = true;
  try {
    await invoke("save_config", { config: cfg });
    // Keep the locally compiled CEF build for development on loopback.
    const localDev = isDeveloperBuild && cfg.server_host === "127.0.0.1" && Number(cfg.server_port) === 7777;
    if (cfg.manifest_url && !localDev) {
      syncRunningFromPlay = true;
      setStatusLine(launchMessage, "Memverifikasi integritas file runtime CEF (SHA-256)...", "");
      setProgress(0);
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
      } finally {
        syncRunningFromPlay = false;
      }
    }
    setStatusLine(launchMessage, "Memeriksa sesi Discord. Jika diminta, login di browser dan biarkan Launcher terbuka.", "");
    const res = await invoke("launch_game", {
      gtaPath: cfg.gta_path,
      host: cfg.server_host,
      port: cfg.server_port,
      nickname: cfg.nickname,
    });
    setStatusLine(launchMessage, res + " • Biarkan Launcher terbuka sampai karakter muncul.", "is-ok");
  } catch (err) {
    setStatusLine(launchMessage, `Gagal meluncurkan game: ${err}`, "is-err");
  } finally {
    playBtn.disabled = false;
    verifyBtn.disabled = false;
  }
});

$("saveConfigBtn").addEventListener("click", async () => {
  // Validasi URL Discord hanya relevan pada build Developer (build Player
  // memakai nilai jarak jauh yang sudah divalidasi di backend).
  if (isDeveloperBuild) {
    const discordCheck = saveLocalDiscordUrl(discordUrlInput.value);
    if (!discordCheck.ok) {
      setStatusLine(settingsMsg, discordCheck.msg, "is-err");
      return;
    }
  }
  syncSummaryReadouts();
  if (!invoke) {
    setStatusLine(settingsMsg, "Mode pratinjau: pengaturan hanya berlaku saat dijalankan via Tauri.", "");
    return;
  }
  try {
    // Pada build Player, keenam nilai infrastruktur SELALU berasal dari
    // `activeConfig` (hasil sinkronisasi endpoint / cache), sehingga nilai
    // hasil edit manual pemain DIABAIKAN.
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
    if (isDeveloperBuild) {
      setStatusLine(launchMessage, "URL Discord belum diatur. Atur di menu Pengaturan (ikon roda gigi).", "");
      activateView("settings");
      discordUrlInput.focus();
    } else {
      setStatusLine(
        launchMessage,
        "Tautan Discord belum tersedia. Tutup & buka ulang Launcher untuk mengambil konfigurasi terbaru dari server.",
        ""
      );
    }
    return;
  }
  if (!invoke) {
    setStatusLine(launchMessage, `Mode pratinjau HTML: URL Discord tersimpan (${url}).`, "");
    return;
  }
  try {
    await invoke("open_url", { url });
    setStatusLine(launchMessage, "Membuka tautan Discord Kota Impian di browser...", "is-ok");
  } catch (err) {
    setStatusLine(launchMessage, `Gagal membuka URL Discord: ${err}`, "is-err");
  }
});

$("openFolderBtn").addEventListener("click", async () => {
  const p = gtaPathInput.value.trim();
  if (!p) {
    updateMessage.textContent = "Folder GTA:SA belum dipilih.";
    return;
  }
  if (!invoke) {
    updateMessage.textContent = `Mode pratinjau HTML: folder GTA:SA aktif (${p}).`;
    return;
  }
  try {
    await invoke("open_folder", { path: p });
    updateMessage.textContent = "Membuka folder GTA:SA di Windows Explorer.";
  } catch (err) {
    updateMessage.textContent = `Gagal membuka folder: ${err}`;
  }
});

// ==========================================================================
// 2b. Buka Folder Log (Bantu QA / Bug Hunting)
//     Membuka folder log SA-MP (instalasi GTA:SA) + folder log CEF
//     (Documents\GTA San Andreas User Files\cef) di Windows Explorer.
//     Pesan error selalu berbahasa Indonesia agar mudah dilaporkan.
// ==========================================================================
const openLogsButtons = [$("openLogsBtn"), $("openLogsBtnSettings")].filter(Boolean);

async function handleOpenLogFolders(btn) {
  if (!invoke) {
    setStatusLine(launchMessage, "Mode pratinjau HTML: tombol ini hanya berfungsi di aplikasi Launcher.", "");
    return;
  }
  openLogsButtons.forEach((b) => { b.disabled = true; });
  setStatusLine(launchMessage, "Membuka folder log SA-MP & CEF di Windows Explorer...", "");
  try {
    const res = await invoke("open_log_folders");
    const bagian = [];
    if (res?.samp) bagian.push(`Log SA-MP: ${res.samp}`);
    if (res?.cef) bagian.push(`Log CEF: ${res.cef}`);
    setStatusLine(
      launchMessage,
      `Folder log dibuka di Windows Explorer.\n${bagian.join("\n")}\nSilakan kirim file log (.log / .txt) ke developer bila menemukan bug.`,
      "is-ok"
    );
  } catch (err) {
    setStatusLine(launchMessage, `Gagal membuka folder log: ${err}`, "is-err");
  } finally {
    openLogsButtons.forEach((b) => { b.disabled = false; });
  }
}

openLogsButtons.forEach((btn) => {
  btn.addEventListener("click", () => handleOpenLogFolders(btn));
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
let plStatus = "idle"; // "idle" | "ok" | "limited" | "offline" | "error"
let plMessage = "";
let plTotalOnline = null;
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
  if (plStatus === "limited") {
    plCount.textContent =
      typeof plTotalOnline === "number" ? `${plTotalOnline} online (dibatasi)` : "Dibatasi server";
  } else if (plStatus === "offline") {
    plCount.textContent = "Offline";
  } else if (!plLoaded || plStatus === "error" || plStatus === "idle") {
    plCount.textContent = "- pemain";
  } else if (plQuery.trim()) {
    plCount.textContent = `${plFiltered.length} / ${plRaw.length} pemain`;
  } else {
    plCount.textContent = `${plRaw.length} pemain`;
  }
  plUpdated.textContent = plUpdatedAt ? `Diperbarui ${fmtClock(plUpdatedAt)}` : "Belum diperbarui";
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
  if (plFetching) {
    plTable.hidden = true;
    plEmpty.hidden = true;
    plError.hidden = true;
    plSkeleton.hidden = false;
    return;
  }
  if (plStatus === "error") {
    plTable.hidden = true;
    plSkeleton.hidden = true;
    plEmpty.hidden = true;
    plErrorMsg.textContent = plMessage || "Gagal memuat daftar pemain dari server.";
    plError.hidden = false;
    return;
  }
  if (plStatus === "offline") {
    plTable.hidden = true;
    plSkeleton.hidden = true;
    plError.hidden = true;
    plEmptyTitle.textContent = "Server sedang offline";
    plEmptySub.textContent =
      plMessage || "Server tidak merespons query UDP SA-MP saat ini. Tidak ada data pemain palsu yang ditampilkan.";
    plEmpty.hidden = false;
    return;
  }
  if (plStatus === "limited") {
    plTable.hidden = true;
    plSkeleton.hidden = true;
    plError.hidden = true;
    plEmptyTitle.textContent = "Daftar pemain dibatasi server";
    plEmptySub.textContent =
      plMessage ||
      "Protokol SA-MP opcode 'd' dibatasi oleh server (mis. >100 pemain online). Tidak ada data pemain palsu yang ditampilkan.";
    plEmpty.hidden = false;
    return;
  }
  if (!plLoaded) {
    plTable.hidden = true;
    plSkeleton.hidden = true;
    plError.hidden = true;
    plEmptyTitle.textContent = "Daftar pemain online belum dimuat";
    plEmptySub.textContent = "Tekan Refresh untuk memuat daftar pemain online dari server SA-MP.";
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
      : plMessage || "Belum ada pemain yang sedang online di server.";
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
    plStatus = "offline";
    plMessage = "Mode pratinjau HTML (jalankan melalui aplikasi Tauri untuk query UDP SA-MP).";
    plTotalOnline = null;
    plRaw = [];
    plLoaded = false;
    updatePlayersHeader();
    renderPlayersState();
    return;
  }

  plFetching = true;
  syncRefreshBtn();
  renderPlayersState();

  try {
    const cfg = getCurrentConfigFromForm();
    const res = await invoke("query_online_players", {
      host: cfg.server_host,
      port: cfg.server_port,
    });
    const status = res && typeof res.status === "string" ? res.status : "error";
    plStatus = status;
    plMessage = res && typeof res.message === "string" ? res.message : "";
    plTotalOnline = typeof res?.total_online === "number" ? res.total_online : null;
    plUpdatedAt = Date.now();

    if (status === "ok") {
      plRaw = Array.isArray(res.players) ? res.players : [];
      plLoaded = true;
      applyPlayersFilterAndSort(false);
    } else {
      plRaw = [];
      plFiltered = [];
      plLoaded = true;
      updatePlayersHeader();
      renderPlayersState();
    }
  } catch (err) {
    plStatus = "error";
    plMessage = String(err || "Tidak dapat menghubungi server.");
    plTotalOnline = null;
    plRaw = [];
    plFiltered = [];
    plLoaded = false;
    updatePlayersHeader();
    renderPlayersState();
  } finally {
    plFetching = false;
    if (manual) startCooldown();
    else syncRefreshBtn();
    renderPlayersState();
  }
}

function syncPlayersTab() {
  updateSortIndicators();
  updatePlayersHeader();
  renderPlayersState();
  if (invoke && !plLoaded && !plFetching) {
    fetchPlayersList(false);
  }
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
      if (plLoaded && plStatus === "ok") renderPlayersVirtualRows(false);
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
async function attachSyncProgressListener() {
  if (!listen) return;
  try {
    await listen("sync:progress", (event) => {
      const p = event?.payload;
      if (!p || typeof p !== "object") return;
      if (typeof p.percent === "number") {
        setProgress(p.percent);
      }
      if (typeof p.total === "number" && p.total > 0) {
        syncTotalVal.textContent = String(p.total);
      }
      if (typeof p.message === "string" && p.message) {
        updateMessage.textContent = p.message;
        if (syncRunningFromPlay) {
          setStatusLine(launchMessage, p.message, p.phase === "done" ? "is-ok" : "");
        }
      }
    });
  } catch {
    // Abaikan bila event listener belum tersedia di mode pratinjau
  }
}

// Event progres Mode B (unduhan paket GTA dasar).
async function attachBaseGameProgressListener() {
  if (!listen) return;
  try {
    await listen("basegame:progress", (event) => {
      const p = event?.payload;
      if (!p || typeof p !== "object") return;

      if (typeof p.percent === "number") {
        setBaseGameProgress(p.percent);
      }
      if (typeof p.stage === "string" && p.stage) {
        if (baseGameStageBadge) {
          const labels = {
            resolving: "menghubungi",
            downloading: "mengunduh",
            verifying: "verifikasi",
            extracting: "ekstrak",
            installing: "pasang",
            done: "selesai",
            error: "gagal",
          };
          baseGameStageBadge.textContent = labels[p.stage] || p.stage;
          baseGameStageBadge.className =
            p.stage === "error" ? "ki-badge ki-badge--danger" : "ki-badge ki-badge--gold";
        }
      }
      if (typeof p.speed_mbps === "number" && baseGameSpeedVal) {
        baseGameSpeedVal.textContent = `${p.speed_mbps.toFixed(2)} MB/s`;
      }
      if (typeof p.current_file === "string" && baseGameFileVal && p.current_file) {
        baseGameFileVal.textContent = p.current_file;
        baseGameFileVal.title = p.current_file;
      }
      if (typeof p.bytes_done === "number" && baseGameBytesVal) {
        baseGameBytesVal.textContent = formatBytes(p.bytes_done);
      }
      if (typeof p.message === "string" && p.message) {
        baseGameMessage.textContent = p.message;
      }
      if (p.stage === "error") {
        setStatusLine(
          baseGameMsg,
          `${p.message || "Gagal mengunduh GTA dasar."} Bila MediaFire menampilkan captcha, gunakan tombol 'Buka di Browser' lalu 'Pilih File .zip Hasil Unduhan'.`,
          "is-err"
        );
      }
    });
  } catch {
    // Abaikan bila event listener belum tersedia di mode pratinjau
  }
}

// Event progres self-update Launcher.
async function attachLauncherUpdateProgressListener() {
  if (!listen) return;
  try {
    await listen("launcher:update-progress", (event) => {
      const p = event?.payload;
      if (!p || typeof p !== "object") return;

      if (typeof p.percent === "number") {
        setLauncherUpdateProgress(p.percent);
      }
      if (typeof p.message === "string" && p.message) {
        if (launcherUpdateMessage) launcherUpdateMessage.textContent = p.message;
        if (launcherUpdateStatusText) launcherUpdateStatusText.textContent = p.message;
      }
      if (typeof p.speed_mbps === "number" && p.speed_mbps > 0 && launcherUpdateMessage) {
        launcherUpdateMessage.textContent = `${p.message} (${p.speed_mbps.toFixed(2)} MB/s)`;
      }
      if (p.stage === "error") {
        setStatusLine(launcherUpdateMsg, p.message || "Pembaruan Launcher gagal.", "is-err");
        if (launcherUpdateProgress) launcherUpdateProgress.hidden = true;
      }
      if (p.stage === "done") {
        setStatusLine(
          launcherUpdateMsg,
          "Installer baru dijalankan. Menutup Launcher agar installer dapat menimpa berkas lama.",
          "is-ok"
        );
      }
    });
  } catch {
    // Abaikan bila event listener belum tersedia di mode pratinjau
  }
}

async function bootstrap() {
  discordUrlInput.value = loadLocalDiscordUrl();
  if (!invoke) {
    nicknameInput.value = "Warga_Baru";
    hostInput.value = DEFAULT_SERVER_HOST;
    portInput.value = String(DEFAULT_SERVER_PORT);
    gtaInstallDirInput.value = DEFAULT_INSTALL_DIR;
    applyBuildMode();
    applyGtaSourceMode();
    syncSummaryReadouts();
    setStatusLine(launchMessage, "Mode pratinjau HTML (jalankan melalui aplikasi Tauri untuk fitur penuh).", "");
    syncPlayersTab();
    return;
  }

  await attachSyncProgressListener();
  await attachBaseGameProgressListener();
  await attachLauncherUpdateProgressListener();

  // Deteksi varian build: Player (tanpa dev-tools) vs Developer (dev-tools).
  try {
    isDeveloperBuild = Boolean(await invoke("is_developer_build"));
  } catch {
    isDeveloperBuild = false;
  }
  applyBuildMode();

  // Konfigurasi Infrastruktur Jarak Jauh:
  // setiap Launcher dibuka -> ambil `launcher-update.json`, timpa cache lokal
  // keenam nilai bila valid. Bila offline -> pakai cache terakhir, lalu
  // fallback ke konstanta bawaan tertanam di biner.
  let cfg = await invoke("load_config");
  try {
    const syncResult = await invoke("sync_remote_config");
    if (syncResult?.config) {
      cfg = syncResult.config;
      activeConfig = syncResult.config;
    }
  } catch {
    // Offline / endpoint bermasalah -> pakai cache lokal yang sudah dimuat.
    activeConfig = cfg;
  }
  if (!activeConfig) activeConfig = cfg;

  gtaPathInput.value = cfg.gta_path || "";
  nicknameInput.value = cfg.nickname || "Warga_Baru";
  hostInput.value = cfg.server_host || DEFAULT_SERVER_HOST;
  portInput.value = String(cfg.server_port || DEFAULT_SERVER_PORT);
  manifestUrlInput.value = cfg.manifest_url || "";
  newsUrlInput.value = cfg.news_url || "";
  if (launcherUpdateUrlInput) launcherUpdateUrlInput.value = cfg.launcher_update_url || "";
  // URL Discord: pada build Player nilai jarak jauh (remote) yang BERKUASA
  // supaya perubahan Developer langsung berlaku; cache localStorage hanya
  // dipakai sebagai cadangan bila endpoint tidak memuat blok remote_config.
  if (discordUrlInput) {
    const remoteDiscord = (cfg.discord_url || "").trim();
    discordUrlInput.value = remoteDiscord || loadLocalDiscordUrl();
  }

  // Mode sumber GTA (Mode A "local" / Mode B "server").
  const savedMode = cfg.gta_source_mode === GTA_MODE_SERVER ? GTA_MODE_SERVER : GTA_MODE_LOCAL;
  if (savedMode === GTA_MODE_SERVER && gtaModeServer) gtaModeServer.checked = true;
  if (savedMode === GTA_MODE_LOCAL && gtaModeLocal) gtaModeLocal.checked = true;
  gtaInstallDirInput.value = cfg.gta_install_dir || DEFAULT_INSTALL_DIR;

  // Konfigurasi paket GTA dasar (Mode B) — nilai bawaan tertanam di biner.
  const bg = cfg.base_game || {};
  baseGameUrlInput.value = bg.url || DEFAULT_BASE_GAME.url;
  baseGameShaInput.value = bg.sha256 || DEFAULT_BASE_GAME.sha256;
  baseGameSizeInput.value = String(bg.size_bytes || DEFAULT_BASE_GAME.size_bytes);
  baseGameConfigHint.textContent =
    "Paket GTA dasar sudah terisi otomatis (1,16 GB). Cukup tekan 'Download GTA Dasar' di Beranda.";
  baseGameConfigHint.className = "ki-hint ok";

  applyBuildMode();
  applyGtaSourceMode();
  syncSummaryReadouts();
  if (cfg.gta_path && savedMode === GTA_MODE_LOCAL) {
    await validatePath(cfg.gta_path);
  }
  await refreshHomeDownloadCard();
  await Promise.all([refreshServerStatus(), loadNews()]);
  updateSortIndicators();
  updatePlayersHeader();
  renderPlayersState();
}

bootstrap();
