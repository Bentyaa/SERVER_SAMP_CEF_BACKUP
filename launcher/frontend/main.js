const invoke = window.__TAURI__?.core?.invoke;

const statusDot = document.getElementById("statusDot");
const statusText = document.getElementById("statusText");
const playersText = document.getElementById("playersText");
const pingText = document.getElementById("pingText");
const hostnameText = document.getElementById("hostnameText");
const nicknameInput = document.getElementById("nicknameInput");
const hostInput = document.getElementById("hostInput");
const portInput = document.getElementById("portInput");
const gtaPathInput = document.getElementById("gtaPathInput");
const gtaValidationText = document.getElementById("gtaValidationText");
const manifestUrlInput = document.getElementById("manifestUrlInput");
const newsList = document.getElementById("newsList");
const updateMessage = document.getElementById("updateMessage");
const progressFill = document.getElementById("progressFill");
const verifyBtn = document.getElementById("verifyBtn");
const playBtn = document.getElementById("playBtn");

function setGtaHint(ok, text) {
  gtaValidationText.textContent = text;
  gtaValidationText.className = `hint ${ok ? "ok" : "err"}`;
}

function getCurrentConfigFromForm() {
  return {
    gta_path: gtaPathInput.value.trim(),
    nickname: nicknameInput.value.trim(),
    server_host: hostInput.value.trim() || "127.0.0.1",
    server_port: Number(portInput.value) || 7777,
    manifest_url: manifestUrlInput.value.trim(),
    news_url: "",
  };
}

async function validatePath(pathStr) {
  if (!invoke || !pathStr) return;
  try {
    const res = await invoke("validate_gta_folder", { path: pathStr });
    setGtaHint(res.valid, res.message);
  } catch (err) {
    setGtaHint(false, String(err));
  }
}

async function refreshServerStatus() {
  if (!invoke) return;
  const host = hostInput.value.trim() || "127.0.0.1";
  const port = Number(portInput.value) || 7777;
  statusText.textContent = "Menghubungi server...";
  try {
    const res = await invoke("query_server_status", { host, port });
    statusDot.className = `dot ${res.online ? "online" : "offline"}`;
    statusText.textContent = res.online ? "Server Online" : "Server Offline";
    playersText.textContent = res.online ? `${res.players} / ${res.max_players}` : "- / -";
    pingText.textContent = res.online ? `${res.ping_ms} ms` : "- ms";
    hostnameText.textContent = res.online ? `${res.hostname} (${host}:${port})` : `${host}:${port} tidak merespons`;
  } catch (err) {
    statusDot.className = "dot offline";
    statusText.textContent = "Gagal query server";
    hostnameText.textContent = String(err);
  }
}

async function loadNews() {
  if (!invoke) return;
  try {
    const news = await invoke("fetch_news", { newsUrl: "" });
    newsList.innerHTML = "";
    if (!news.items || news.items.length === 0) {
      newsList.innerHTML = '<div class="news-empty">Belum ada berita.</div>';
      return;
    }
    for (const item of news.items) {
      const card = document.createElement("article");
      card.className = "news-item";
      card.innerHTML = `
        <div class="news-item-meta"><span class="news-tag"></span><span class="news-date"></span></div>
        <h4></h4>
        <p></p>
      `;
      card.querySelector(".news-tag").textContent = item.tag || "INFO";
      card.querySelector(".news-date").textContent = item.date || "";
      card.querySelector("h4").textContent = item.title || "";
      card.querySelector("p").textContent = item.summary || "";
      newsList.appendChild(card);
    }
  } catch (err) {
    newsList.textContent = `Gagal memuat berita: ${err}`;
  }
}

document.getElementById("detectGtaBtn").addEventListener("click", async () => {
  if (!invoke) return;
  try {
    const detected = await invoke("detect_gta_folder");
    if (detected) {
      gtaPathInput.value = detected;
      await validatePath(detected);
    } else {
      setGtaHint(false, "Folder GTA:SA tidak terdeteksi otomatis. Silakan pilih manual.");
    }
  } catch (err) {
    setGtaHint(false, String(err));
  }
});

document.getElementById("browseGtaBtn").addEventListener("click", async () => {
  if (!invoke) return;
  try {
    const picked = await invoke("pick_gta_folder");
    if (picked) {
      gtaPathInput.value = picked;
      await validatePath(picked);
    }
  } catch (err) {
    setGtaHint(false, String(err));
  }
});

document.getElementById("saveConfigBtn").addEventListener("click", async () => {
  if (!invoke) return;
  try {
    await invoke("save_config", { config: getCurrentConfigFromForm() });
    updateMessage.textContent = "Konfigurasi launcher tersimpan.";
  } catch (err) {
    updateMessage.textContent = `Gagal menyimpan konfigurasi: ${err}`;
  }
});

document.getElementById("refreshStatusBtn").addEventListener("click", refreshServerStatus);
document.getElementById("refreshNewsBtn").addEventListener("click", loadNews);

verifyBtn.addEventListener("click", async () => {
  if (!invoke) return;
  const cfg = getCurrentConfigFromForm();
  if (!cfg.gta_path) {
    updateMessage.textContent = "Pilih folder GTA:SA terlebih dahulu.";
    return;
  }
  if (!cfg.manifest_url) {
    updateMessage.textContent = "Isi Manifest URL untuk menjalankan verifikasi & auto-update.";
    return;
  }
  verifyBtn.disabled = true;
  playBtn.disabled = true;
  progressFill.style.width = "20%";
  updateMessage.textContent = "Memeriksa manifest & hash SHA-256...";
  try {
    const report = await invoke("sync_client_files", {
      gtaPath: cfg.gta_path,
      manifestUrl: cfg.manifest_url,
    });
    progressFill.style.width = "100%";
    updateMessage.textContent = `Sinkronisasi selesai (v${report.version}): ${report.downloaded} diunduh, ${report.verified_existing} sudah cocok.`;
  } catch (err) {
    progressFill.style.width = "0%";
    updateMessage.textContent = `Verifikasi gagal: ${err}`;
  } finally {
    verifyBtn.disabled = false;
    playBtn.disabled = false;
  }
});

playBtn.addEventListener("click", async () => {
  if (!invoke) return;
  const cfg = getCurrentConfigFromForm();
  playBtn.disabled = true;
  try {
    await invoke("save_config", { config: cfg });
    if (cfg.manifest_url) {
      updateMessage.textContent = "Memverifikasi integritas file klien sebelum masuk game...";
      await invoke("sync_client_files", {
        gtaPath: cfg.gta_path,
        manifestUrl: cfg.manifest_url,
      });
    }
    const res = await invoke("launch_game", {
      gtaPath: cfg.gta_path,
      host: cfg.server_host,
      port: cfg.server_port,
      nickname: cfg.nickname,
    });
    updateMessage.textContent = res;
    progressFill.style.width = "100%";
  } catch (err) {
    updateMessage.textContent = `Gagal meluncurkan game: ${err}`;
  } finally {
    playBtn.disabled = false;
  }
});

async function bootstrap() {
  if (!invoke) {
    updateMessage.textContent = "Mode pratinjau HTML (jalankan melalui aplikasi Tauri untuk fitur penuh).";
    return;
  }
  const cfg = await invoke("load_config");
  gtaPathInput.value = cfg.gta_path || "";
  nicknameInput.value = cfg.nickname || "Warga_Baru";
  hostInput.value = cfg.server_host || "127.0.0.1";
  portInput.value = String(cfg.server_port || 7777);
  manifestUrlInput.value = cfg.manifest_url || "";

  if (cfg.gta_path) {
    await validatePath(cfg.gta_path);
  }
  await Promise.all([refreshServerStatus(), loadNews()]);
}

bootstrap();
