import { emitCef, onCef } from "../../bridge/cef-bridge.js";

const COMMAND_HINTS = [
  { cmd: "/me", desc: "Aksi karakter di sekitar" },
  { cmd: "/do", desc: "Deskripsi lingkungan/kondisi RP" },
  { cmd: "/oocl", desc: "Chat OOC lokal sekitar" },
  { cmd: "/o", desc: "Chat OOC global kota" },
  { cmd: "/r", desc: "Radio internal faksi" },
  { cmd: "/bank", desc: "Buka Teller Kantor Bank" },
  { cmd: "/atm", desc: "Buka Mesin ATM (Tarik Tunai)" },
  { cmd: "/payday", desc: "Buka Loket Klaim Payday" },
  { cmd: "/billing", desc: "Buka Tablet Tagihan" },
  { cmd: "/docs", desc: "Buka Dokumen Karakter" },
  { cmd: "/vehmenu", desc: "Panel Kelola Kendaraan" },
  { cmd: "/garasi", desc: "Buka Garasi Umum" }
];

if (typeof document !== "undefined") {
  const MAX_MESSAGES = 45;
  const messages = [];
  let activeChannel = "all";
  let autoFadeEnabled = true;
  let isFocused = false;
  let fadeTimer = null;

  const wrapper = document.getElementById("chatNui");
  const feedEl = document.getElementById("chatFeed");
  const inputEl = document.getElementById("chatInput");
  const sugBox = document.getElementById("suggestionsBox");

  function nowClock() {
    const d = new Date();
    const hh = String(d.getHours()).padStart(2, "0");
    const mm = String(d.getMinutes()).padStart(2, "0");
    return `${hh}:${mm}`;
  }

  function resetFadeTimer() {
    clearTimeout(fadeTimer);
    wrapper.classList.remove("faded");
    if (autoFadeEnabled && !isFocused) {
      fadeTimer = setTimeout(() => {
        if (!isFocused) wrapper.classList.add("faded");
      }, 14000);
    }
  }

  let justOpenedAt = 0;

  function setFocusMode(focused) {
    isFocused = Boolean(focused);
    wrapper.classList.toggle("passive", !isFocused);
    if (isFocused) {
      justOpenedAt = Date.now();
      wrapper.classList.remove("faded");
      clearTimeout(fadeTimer);
      if (inputEl) {
        inputEl.value = "";
        requestAnimationFrame(() => {
          inputEl.focus();
          setTimeout(() => {
            if (isFocused && inputEl) {
              inputEl.focus();
              if (inputEl.value.toLowerCase() === "t" && Date.now() - justOpenedAt < 180) {
                inputEl.value = "";
              }
            }
          }, 45);
        });
      }
    } else {
      sugBox.classList.remove("open");
      if (inputEl) inputEl.blur();
      resetFadeTimer();
    }
  }

  function renderFeed() {
    feedEl.textContent = "";
    const filtered = activeChannel === "all"
      ? messages
      : messages.filter((m) => m.channel === activeChannel);

    for (const m of filtered) {
      const card = document.createElement("div");
      card.className = `chat-card${m.theme && m.theme !== "default" ? ` theme-${m.theme}` : ""}`;

      const top = document.createElement("div");
      top.className = "card-top";

      const grp = document.createElement("div");
      grp.className = "sender-group";

      const sender = document.createElement("span");
      sender.className = "sender-name";
      sender.textContent = m.sender || "Sistem";
      grp.appendChild(sender);

      if (m.badge) {
        const badge = document.createElement("span");
        badge.className = "job-badge";
        badge.textContent = m.badge;
        grp.appendChild(badge);
      }

      const time = document.createElement("span");
      time.className = "msg-time";
      time.textContent = m.time || "";

      top.append(grp, time);

      const txt = document.createElement("div");
      txt.className = "msg-text";
      txt.textContent = m.text || "";

      card.append(top, txt);
      feedEl.appendChild(card);
    }
    feedEl.scrollTop = feedEl.scrollHeight;
  }

  function pushMessage(channel, theme, sender, badge, text) {
    messages.push({
      channel: String(channel || "local").toLowerCase(),
      theme: String(theme || "default").toLowerCase(),
      sender: String(sender || "Sistem"),
      badge: String(badge || ""),
      text: String(text || ""),
      time: nowClock()
    });
    if (messages.length > MAX_MESSAGES) {
      messages.splice(0, messages.length - MAX_MESSAGES);
    }
    renderFeed();
    resetFadeTimer();
  }

  function updateSuggestions() {
    const val = String(inputEl.value || "").trim().toLowerCase();
    if (!val.startsWith("/")) {
      sugBox.classList.remove("open");
      return;
    }
    const matches = COMMAND_HINTS.filter((c) => c.cmd.startsWith(val)).slice(0, 5);
    sugBox.textContent = "";
    if (!matches.length) {
      sugBox.classList.remove("open");
      return;
    }
    for (const item of matches) {
      const row = document.createElement("div");
      row.className = "suggestion-item";
      const c = document.createElement("span");
      c.className = "sug-cmd";
      c.textContent = item.cmd;
      const d = document.createElement("span");
      d.className = "sug-desc";
      d.textContent = item.desc;
      row.append(c, d);
      row.addEventListener("click", () => {
        inputEl.value = `${item.cmd} `;
        inputEl.focus();
        sugBox.classList.remove("open");
      });
      sugBox.appendChild(row);
    }
    sugBox.classList.add("open");
  }

  function submitChat() {
    const val = String(inputEl.value || "").trim();
    inputEl.value = "";
    sugBox.classList.remove("open");
    if (val) {
      emitCef("chat:submit", val);
    }
    emitCef("chat:blur");
    setFocusMode(false);
  }

  document.querySelectorAll(".channel-tab").forEach((tab) => {
    tab.addEventListener("click", () => {
      document.querySelectorAll(".channel-tab").forEach((t) => t.classList.remove("active"));
      tab.classList.add("active");
      activeChannel = tab.dataset.channel || "all";
      renderFeed();
    });
  });

  document.getElementById("btnClearFeed").addEventListener("click", () => {
    messages.length = 0;
    renderFeed();
  });

  document.getElementById("btnToggleFade").addEventListener("click", () => {
    autoFadeEnabled = !autoFadeEnabled;
    if (!autoFadeEnabled) {
      clearTimeout(fadeTimer);
      wrapper.classList.remove("faded");
    } else {
      resetFadeTimer();
    }
  });

  document.getElementById("btnSendMsg").addEventListener("click", submitChat);
  inputEl.addEventListener("input", updateSuggestions);
  inputEl.addEventListener("keydown", (e) => {
    if (e.key === "Enter") {
      e.preventDefault();
      submitChat();
    } else if (e.key === "Escape") {
      e.preventDefault();
      emitCef("chat:blur");
      setFocusMode(false);
    }
  });

  onCef("chat:push", (channel, theme, sender, badge, text) => {
    pushMessage(channel, theme, sender, badge, text);
  });

  onCef("chat:focus", (focused) => {
    setFocusMode(focused === true || focused === 1 || focused === "1" || focused === "true");
  });

  onCef("chat:clear", () => {
    messages.length = 0;
    renderFeed();
  });

  onCef("cef:escape_menu", (visible) => {
    if (visible === true || visible === 1 || visible === "1") {
      emitCef("chat:blur");
      setFocusMode(false);
    }
  });

  emitCef("chat:ui_ready");
}
