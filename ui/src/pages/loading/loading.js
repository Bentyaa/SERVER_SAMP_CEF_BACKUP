/**
 * Loading Screen Controller — Kota Impian Roleplay (Adaptasi Tuff Loading Pack)
 * 100% aset lokal, 0 link eksternal, 0 innerHTML, audio berhenti bersih saat masuk game.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

const NEWS_ITEMS = Object.freeze([
  {
    badge: "PEMBARUAN UI",
    title: "Antarmuka Kota Impian Diperbarui",
    desc: "Nikmati tampilan Loading Screen, Pause Menu dengan Peta Kota interaktif, serta HUD modern yang ringan dan responsif.",
    meta: "Pembaruan Sistem CEF",
    image: "../../assets/brand/bg-splash.jpg",
  },
  {
    badge: "FITUR KOTA",
    title: "Otot Mata (ALT) & Kartu Identitas Fisik",
    desc: "Gunakan ALT untuk berinteraksi dengan kendaraan, ATM, toko, dan warga. Simpan KTP, SIM, BPJS, serta lisensi di dalam tas (F2).",
    meta: "Panduan Warga Baru",
    image: "../phone_default/assets/images/maps/atlas.jpg",
  },
]);

const EVENT_ITEMS = Object.freeze([
  {
    badge: "RUTIN MINGGUAN",
    title: "Konvoi Malam & Kumpul Komunitas",
    desc: "Berkumpul di Balai Kota Commerce dan berkeliling Los Santos bersama warga serta armada Trans Kota.",
    meta: "Setiap Sabtu · 20:00 WIB",
    image: "../../assets/brand/bg-ambient.jpg",
  },
  {
    badge: "EKONOMI KOTA",
    title: "Pasar Rakyat & Disnaker Terpadu",
    desc: "Daftar pekerjaan Penambang, Penebang, Supir Bus, atau Pembersih Jalan di Balai Kota dan jual hasil kerjamu di Pasar Kota.",
    meta: "Aktif Setiap Hari",
    image: "../phone_default/assets/images/maps/roadmap.jpg",
  },
]);

const GALLERY_ITEMS = Object.freeze([
  {
    title: "Cakrawala Kota Impian",
    image: "../../assets/brand/bg-splash.jpg",
  },
  {
    title: "Suasana Malam Los Santos",
    image: "../../assets/brand/bg-ambient.jpg",
  },
  {
    title: "Peta Atlas San Andreas",
    image: "../phone_default/assets/images/maps/atlas.jpg",
  },
  {
    title: "Citra Satelit Kota",
    image: "../phone_default/assets/images/maps/satellite.jpg",
  },
]);

const KEYBIND_ITEMS = Object.freeze([
  { key: "T", label: "Buka Chatlog & Perintah" },
  { key: "ESC", label: "Buka Pause Menu & Peta" },
  { key: "F1", label: "Radial Menu Kota" },
  { key: "F2", label: "Tas / Inventory" },
  { key: "F3", label: "Emote & Animasi RP" },
  { key: "TAB", label: "Hotbar Cepat 1–5" },
  { key: "M", label: "Buka Smartphone" },
  { key: "K", label: "Wardrobe & Aksesoris" },
  { key: "L", label: "Kunci / Buka Kendaraan" },
  { key: "CTRL", label: "Nyalakan / Matikan Mesin" },
  { key: "ALT", label: "Otot Mata / ID Sekitar" },
  { key: "E", label: "Interaksi Cepat Lokasi" },
]);

const PLAYLIST = Object.freeze([
  {
    title: "Astaga Bercanda",
    artist: "Kota Impian Roleplay",
    src: "./assets/astaga_bercanda.mp3",
    cover: "../../assets/brand/logo-128.png",
  },
]);

const PHRASES = Object.freeze([
  "Mulai petualangan baru Anda di Kota Impian Roleplay.",
  "Tekan F2 untuk membuka Tas dan /hudsettings untuk memilih HUD Default atau GTA VI.",
  "Tekan ESC saat bermain untuk membuka Pause Menu, Peta Kota, dan Pengaturan.",
  "Hormati sesama warga dan jaga kualitas Roleplay di seluruh wilayah kota.",
]);

const PHASE_STEPS = Object.freeze([
  { pct: 0, label: "MENGHUBUNGKAN" },
  { pct: 28, label: "MEMUAT ASET UI" },
  { pct: 62, label: "MEMUAT DATA KOTA" },
  { pct: 90, label: "MENYIAPKAN LOGIN" },
  { pct: 100, label: "SIAP MASUK KOTA" },
]);

function formatDuration(sec) {
  if (!Number.isFinite(sec) || sec < 0) return "0:00";
  const m = Math.floor(sec / 60);
  const s = Math.floor(sec % 60);
  return `${m}:${String(s).padStart(2, "0")}`;
}

export function initLoadingScreen({ doc = document, win = window, bridge = null } = {}) {
  const api = bridge || { emitCef, isCefRuntime, onCef, simulateServerEvent };

  const playerNameEl = doc.getElementById("playerName");
  const serverAddrEl = doc.getElementById("serverAddrBadge");
  const playersCountEl = doc.getElementById("playersCount");
  const pingValueEl = doc.getElementById("pingValue");
  const welcomePhraseEl = doc.getElementById("welcomePhrase");
  const statusTextEl = doc.getElementById("statusText");
  const progressTimeLabelEl = doc.getElementById("progressTimeLabel");
  const progressPctEl = doc.getElementById("progressPct");
  const progressFillEl = doc.getElementById("progressFill");
  const progressBarEl = doc.getElementById("progressBar");
  const mockBannerEl = doc.getElementById("mockBanner");
  const copyToastEl = doc.getElementById("copyToast");
  const loadingShellEl = doc.getElementById("loadingShell");
  const tabBodyEl = doc.getElementById("tabBody");

  const toggleUiBtn = doc.getElementById("toggleUiBtn");
  const restoreUiBtn = doc.getElementById("restoreUiBtn");
  const btnSkipLoading = doc.getElementById("btnSkipLoading");
  const btnInfoRules = doc.getElementById("btnInfoRules");
  const btnCopyDiscord = doc.getElementById("btnCopyDiscord");

  const galleryLightbox = doc.getElementById("galleryLightbox");
  const lightboxImg = doc.getElementById("lightboxImg");
  const lightboxCaption = doc.getElementById("lightboxCaption");
  const lightboxClose = doc.getElementById("lightboxClose");

  const audioEl = doc.getElementById("bgAudio");
  const btnMusicPlay = doc.getElementById("btnMusicPlay");
  const iconPlay = doc.getElementById("iconPlay");
  const iconPause = doc.getElementById("iconPause");
  const btnMusicMute = doc.getElementById("btnMusicMute");
  const iconVolOn = doc.getElementById("iconVolOn");
  const iconVolOff = doc.getElementById("iconVolOff");
  const musicSeek = doc.getElementById("musicSeek");
  const musicVolume = doc.getElementById("musicVolume");
  const musicTimeCur = doc.getElementById("musicTimeCur");
  const musicTimeDur = doc.getElementById("musicTimeDur");
  const musicTitle = doc.getElementById("musicTitle");
  const musicArtist = doc.getElementById("musicArtist");
  const musicCover = doc.getElementById("musicCover");
  const btnPlaylistToggle = doc.getElementById("btnPlaylistToggle");
  const playlistDrawer = doc.getElementById("playlistDrawer");
  const playlistList = doc.getElementById("playlistList");
  const playlistCount = doc.getElementById("playlistCount");

  let activeTab = "news";
  let currentTrackIndex = 0;
  let progressTimer = null;
  let audioSyncTimer = null;
  let phraseTimer = null;
  let toastTimer = null;
  let audioStopped = false;
  let finishEmitted = false;
  let phraseIdx = Math.floor(Math.random() * PHRASES.length);

  function showToast(text) {
    if (!copyToastEl) return;
    copyToastEl.textContent = String(text || "");
    copyToastEl.classList.add("is-visible");
    if (toastTimer) clearTimeout(toastTimer);
    toastTimer = setTimeout(() => {
      copyToastEl.classList.remove("is-visible");
    }, 2600);
  }

  function resolvePhaseLabel(pct) {
    let label = PHASE_STEPS[0].label;
    for (const step of PHASE_STEPS) {
      if (pct >= step.pct) label = step.label;
    }
    return label;
  }

  function setProgress(pct) {
    const clamped = Math.max(0, Math.min(100, Math.round(Number(pct) || 0)));
    if (progressFillEl) progressFillEl.style.width = `${clamped}%`;
    if (progressPctEl) progressPctEl.textContent = `${clamped}%`;
    if (progressBarEl) progressBarEl.setAttribute("aria-valuenow", String(clamped));
    if (statusTextEl) statusTextEl.textContent = resolvePhaseLabel(clamped);
  }

  function stopAudioCleanly() {
    audioStopped = true;
    if (progressTimer) {
      clearInterval(progressTimer);
      progressTimer = null;
    }
    if (audioSyncTimer) {
      clearInterval(audioSyncTimer);
      audioSyncTimer = null;
    }
    if (phraseTimer) {
      clearInterval(phraseTimer);
      phraseTimer = null;
    }
    if (!audioEl) return;
    try {
      audioEl.pause();
      audioEl.currentTime = 0;
      audioEl.muted = true;
      audioEl.removeAttribute("src");
      if (typeof audioEl.load === "function") audioEl.load();
    } catch {
      // Abaikan jika browser sudah dilepas
    }
    syncPlayIcon(false);
  }

  function finishLoading(reason = "ended") {
    if (finishEmitted) return;
    finishEmitted = true;
    setProgress(100);
    if (statusTextEl) {
      statusTextEl.textContent = reason === "skip" ? "MASUK KE LAYAR LOGIN..." : "SIAP — MEMBUKA LAYAR LOGIN";
    }
    stopAudioCleanly();
    api.emitCef("loadingscreen:finished");
  }

  function syncAudioProgress() {
    if (audioStopped || !audioEl) return;
    const dur = Number(audioEl.duration);
    const cur = Number(audioEl.currentTime) || 0;
    if (Number.isFinite(dur) && dur > 0) {
      const pct = Math.min(100, (cur / dur) * 100);
      setProgress(pct);
      if (musicTimeCur) musicTimeCur.textContent = formatDuration(cur);
      if (musicTimeDur) musicTimeDur.textContent = formatDuration(dur);
      if (progressTimeLabelEl) progressTimeLabelEl.textContent = `${formatDuration(cur)} / ${formatDuration(dur)}`;
      if (musicSeek) musicSeek.value = String(Math.round(pct));
    }
  }

  function runDuration(durationMs) {
    const total = Math.max(300, Number(durationMs) || 3500);
    const startedAt = Date.now();
    if (progressTimer) clearInterval(progressTimer);
    setProgress(0);

    progressTimer = setInterval(() => {
      const elapsed = Date.now() - startedAt;
      const pct = Math.min(100, (elapsed / total) * 100);
      setProgress(pct);
      if (elapsed >= total) {
        clearInterval(progressTimer);
        progressTimer = null;
        finishLoading("fallback");
      }
    }, 50);
  }

  function openLightbox(item) {
    if (!galleryLightbox || !lightboxImg || !lightboxCaption) return;
    lightboxImg.src = item.image;
    lightboxImg.alt = item.title;
    lightboxCaption.textContent = item.title;
    galleryLightbox.classList.remove("hidden");
  }

  function closeLightbox() {
    if (!galleryLightbox) return;
    galleryLightbox.classList.add("hidden");
  }

  function renderCards(items) {
    if (!tabBodyEl) return;
    tabBodyEl.textContent = "";
    for (const item of items) {
      const card = doc.createElement("article");
      card.className = "tuff-card";

      const media = doc.createElement("div");
      media.className = "tuff-card-media";
      const img = doc.createElement("img");
      img.src = item.image;
      img.alt = item.title;
      media.appendChild(img);

      const badge = doc.createElement("span");
      badge.className = "tuff-card-badge";
      badge.textContent = item.badge;
      media.appendChild(badge);

      const body = doc.createElement("div");
      body.className = "tuff-card-content";
      const title = doc.createElement("h2");
      title.className = "tuff-card-title";
      title.textContent = item.title;
      const desc = doc.createElement("p");
      desc.className = "tuff-card-desc";
      desc.textContent = item.desc;
      const meta = doc.createElement("span");
      meta.className = "tuff-card-meta";
      meta.textContent = item.meta;

      body.append(title, desc, meta);
      card.append(media, body);
      tabBodyEl.appendChild(card);
    }
  }

  function renderGallery() {
    if (!tabBodyEl) return;
    tabBodyEl.textContent = "";
    const grid = doc.createElement("div");
    grid.className = "tuff-gallery-grid";

    for (const item of GALLERY_ITEMS) {
      const btn = doc.createElement("button");
      btn.type = "button";
      btn.className = "tuff-gallery-item";
      const img = doc.createElement("img");
      img.src = item.image;
      img.alt = item.title;
      const lbl = doc.createElement("span");
      lbl.className = "tuff-gallery-label";
      lbl.textContent = item.title;
      btn.append(img, lbl);
      btn.addEventListener("click", () => openLightbox(item));
      grid.appendChild(btn);
    }
    tabBodyEl.appendChild(grid);
  }

  function renderKeybinds() {
    if (!tabBodyEl) return;
    tabBodyEl.textContent = "";
    const grid = doc.createElement("div");
    grid.className = "tuff-keybinds-grid";

    for (const item of KEYBIND_ITEMS) {
      const row = doc.createElement("div");
      row.className = "tuff-keybind-row";
      const key = doc.createElement("kbd");
      key.className = "tuff-keycap";
      key.textContent = item.key;
      const lbl = doc.createElement("span");
      lbl.className = "tuff-keybind-label";
      lbl.textContent = item.label;
      row.append(key, lbl);
      grid.appendChild(row);
    }
    tabBodyEl.appendChild(grid);
  }

  function renderActiveTab(tabName) {
    activeTab = tabName;
    if (typeof doc.querySelectorAll === "function") {
      doc.querySelectorAll(".tuff-tab-btn").forEach((btn) => {
        const isAct = btn.getAttribute("data-tab") === activeTab;
        btn.classList.toggle("is-active", isAct);
        btn.setAttribute("aria-selected", isAct ? "true" : "false");
      });
    }
    if (activeTab === "events") renderCards(EVENT_ITEMS);
    else if (activeTab === "gallery") renderGallery();
    else if (activeTab === "keybinds") renderKeybinds();
    else renderCards(NEWS_ITEMS);
  }

  function syncPlayIcon(playing) {
    if (iconPlay) iconPlay.classList.toggle("hidden", playing);
    if (iconPause) iconPause.classList.toggle("hidden", !playing);
  }

  function syncMuteIcon(muted) {
    if (iconVolOn) iconVolOn.classList.toggle("hidden", muted);
    if (iconVolOff) iconVolOff.classList.toggle("hidden", !muted);
  }

  function renderPlaylist() {
    if (!playlistList) return;
    playlistList.textContent = "";
    if (playlistCount) playlistCount.textContent = `${PLAYLIST.length} Lagu`;

    PLAYLIST.forEach((track, idx) => {
      const btn = doc.createElement("button");
      btn.type = "button";
      btn.className = `tuff-playlist-item${idx === currentTrackIndex ? " is-active" : ""}`;
      const name = doc.createElement("span");
      name.textContent = `${track.title} — ${track.artist}`;
      const tag = doc.createElement("span");
      tag.textContent = idx === currentTrackIndex ? "Aktif" : "Putar";
      btn.append(name, tag);
      btn.addEventListener("click", () => {
        selectTrack(idx, true);
      });
      playlistList.appendChild(btn);
    });
  }

  function selectTrack(idx, autoplay) {
    if (audioStopped) return;
    const safeIdx = Math.max(0, Math.min(PLAYLIST.length - 1, idx));
    currentTrackIndex = safeIdx;
    const track = PLAYLIST[safeIdx];
    if (musicTitle) musicTitle.textContent = track.title;
    if (musicArtist) musicArtist.textContent = track.artist;
    if (musicCover) musicCover.src = track.cover;
    if (audioEl) {
      if (audioEl.getAttribute("src") !== track.src) {
        audioEl.src = track.src;
      }
      if (autoplay) {
        const p = audioEl.play();
        if (p && typeof p.then === "function") {
          p.then(() => syncPlayIcon(true)).catch(() => syncPlayIcon(false));
        }
      }
    }
    renderPlaylist();
  }

  function setUiHidden(hidden) {
    if (loadingShellEl) loadingShellEl.classList.toggle("is-hidden-ui", hidden);
    if (restoreUiBtn) restoreUiBtn.classList.toggle("hidden", !hidden);
  }

  // Event UI
  if (typeof doc.querySelectorAll === "function") {
    doc.querySelectorAll(".tuff-tab-btn").forEach((btn) => {
      btn.addEventListener("click", () => {
        const t = btn.getAttribute("data-tab");
        if (t) renderActiveTab(t);
      });
    });
  }

  if (toggleUiBtn) {
    toggleUiBtn.addEventListener("click", () => setUiHidden(true));
  }
  if (restoreUiBtn) {
    restoreUiBtn.addEventListener("click", () => setUiHidden(false));
  }
  if (btnSkipLoading) {
    btnSkipLoading.addEventListener("click", () => finishLoading("skip"));
  }
  if (btnInfoRules) {
    btnInfoRules.addEventListener("click", () => {
      renderActiveTab("keybinds");
      showToast("Panduan tombol cepat Kota Impian ditampilkan.");
    });
  }
  if (btnCopyDiscord) {
    btnCopyDiscord.addEventListener("click", () => {
      showToast("Kota Impian Roleplay — Gunakan /help di dalam kota untuk panduan lengkap.");
    });
  }
  if (lightboxClose) {
    lightboxClose.addEventListener("click", closeLightbox);
  }
  if (galleryLightbox) {
    galleryLightbox.addEventListener("click", (ev) => {
      if (ev.target === galleryLightbox) closeLightbox();
    });
  }

  // Kontrol Audio Lokal (durasi loading mengikuti lagu penuh + auto-finish saat ended)
  if (audioEl) {
    audioEl.loop = false;
    audioEl.volume = 0.22;
    if (musicVolume) musicVolume.value = "22";
    audioEl.addEventListener("loadedmetadata", () => {
      syncAudioProgress();
    });
    audioEl.addEventListener("timeupdate", () => {
      syncAudioProgress();
    });
    audioEl.addEventListener("ended", () => {
      finishLoading("ended");
    });
    audioEl.addEventListener("error", () => {
      if (!finishEmitted && !progressTimer) {
        runDuration(4000);
      }
    });
    audioEl.addEventListener("play", () => syncPlayIcon(true));
    audioEl.addEventListener("pause", () => syncPlayIcon(false));

    // Sinkronisasi bar halus 100ms mengikuti progres lagu
    audioSyncTimer = setInterval(syncAudioProgress, 100);

    // Jika Chromium menahan autoplay sebelum interaksi pertama, mulai otomatis pada klik pertama
    if (typeof win.addEventListener === "function") {
      win.addEventListener("pointerdown", () => {
        if (!audioStopped && audioEl.paused && !finishEmitted) {
          const p = audioEl.play();
          if (p && typeof p.catch === "function") p.catch(() => {});
        }
      }, { once: true });
    }
  }

  if (btnMusicPlay && audioEl) {
    btnMusicPlay.addEventListener("click", () => {
      if (audioStopped) return;
      if (audioEl.paused) {
        const p = audioEl.play();
        if (p && typeof p.catch === "function") p.catch(() => syncPlayIcon(false));
      } else {
        audioEl.pause();
      }
    });
  }

  if (btnMusicMute && audioEl) {
    btnMusicMute.addEventListener("click", () => {
      audioEl.muted = !audioEl.muted;
      syncMuteIcon(audioEl.muted);
    });
  }

  if (musicVolume && audioEl) {
    musicVolume.addEventListener("input", () => {
      const vol = Math.max(0, Math.min(1, Number(musicVolume.value) / 100));
      audioEl.volume = vol;
      if (vol > 0 && audioEl.muted) {
        audioEl.muted = false;
        syncMuteIcon(false);
      } else if (vol === 0) {
        syncMuteIcon(true);
      }
    });
  }

  if (musicSeek && audioEl) {
    musicSeek.addEventListener("input", () => {
      if (!audioEl.duration) return;
      audioEl.currentTime = (Number(musicSeek.value) / 100) * audioEl.duration;
    });
  }

  if (btnPlaylistToggle && playlistDrawer) {
    btnPlaylistToggle.addEventListener("click", () => {
      playlistDrawer.classList.toggle("hidden");
    });
  }

  if (typeof win.addEventListener === "function") {
    win.addEventListener("keydown", (ev) => {
      if (ev.key === "Escape") closeLightbox();
    });
    win.addEventListener("pagehide", stopAudioCleanly);
    win.addEventListener("beforeunload", stopAudioCleanly);
  }

  // Render awal
  renderActiveTab("news");
  renderPlaylist();
  if (welcomePhraseEl) welcomePhraseEl.textContent = PHRASES[phraseIdx];

  phraseTimer = setInterval(() => {
    if (progressPctEl && progressPctEl.textContent === "100%") return;
    phraseIdx = (phraseIdx + 1) % PHRASES.length;
    if (welcomePhraseEl) welcomePhraseEl.textContent = PHRASES[phraseIdx];
  }, 2400);

  // Mulai musik lembut secara lokal (aman bila autoplay diblokir)
  selectTrack(0, true);

  // Listener event Pawn -> JS
  api.onCef("loadingscreen:init", (name, serverAddress, onlineCount, maxPlayers, pingMs) => {
    if (name && playerNameEl) playerNameEl.textContent = String(name);
    if (serverAddress && serverAddrEl) {
      serverAddrEl.textContent = `Kota Impian Roleplay · ${String(serverAddress)}`;
    }
    if (playersCountEl && typeof onlineCount !== "undefined") {
      const online = Math.max(0, parseInt(onlineCount, 10) || 0);
      const maxP = Math.max(1, parseInt(maxPlayers, 10) || 100);
      playersCountEl.textContent = `${online} / ${maxP}`;
    }
    if (pingValueEl && typeof pingMs !== "undefined") {
      const ping = Math.max(0, parseInt(pingMs, 10) || 0);
      pingValueEl.textContent = `${ping} ms`;
    }
  });

  api.onCef("loadingscreen:progress", (pct) => {
    if (progressTimer) {
      clearInterval(progressTimer);
      progressTimer = null;
    }
    setProgress(pct);
  });

  api.onCef("loadingscreen:duration", (ms) => {
    runDuration(ms);
  });

  api.onCef("loadingscreen:stop", () => {
    stopAudioCleanly();
  });

  if (!api.isCefRuntime()) {
    if (mockBannerEl) mockBannerEl.classList.remove("hidden");
    api.simulateServerEvent("loadingscreen:init", "Budi_Santoso", "127.0.0.1:7777", 42, 100, 28);
  } else {
    api.emitCef("loadingscreen:ui_ready");
  }

  return {
    setProgress,
    stopAudioCleanly,
    finishLoading,
    renderActiveTab,
  };
}

if (typeof document !== "undefined" && document.getElementById("loadingRoot")) {
  initLoadingScreen();
}
