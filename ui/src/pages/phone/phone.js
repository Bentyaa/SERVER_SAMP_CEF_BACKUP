/**
 * Smartphone CEF Controller — Kota Impian Roleplay (BROWSER_ID_PHONE = 1013)
 * - 100% Vanilla ES Modules, 0 innerHTML, 0 <select> native.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const PHONE_GPS_DESTINATIONS = Object.freeze([
  { code: 1, label: "Bandara Internasional LS", sub: "Titik kedatangan utama & Rental" },
  { code: 2, label: "Balai Kota & Disnaker", sub: "Pekerjaan, KTP & Izin Berburu" },
  { code: 3, label: "Showroom Kendaraan Kota", sub: "Beli kendaraan & ATM" },
  { code: 4, label: "Kantor Polda SAPD", sub: "Kepolisian & SIM resmi" },
  { code: 5, label: "Rumah Sakit EMS", sub: "IGD, BPJS & Dokter Lokal" },
  { code: 6, label: "Bengkel Kota", sub: "Servis mesin & Repaint bodi" },
  { code: 7, label: "Toko Baju Bandara LS", sub: "Skin 0.3.DL & Aksesoris" },
  { code: 8, label: "Toko Baju Commerce Kota", sub: "Wardrobe & Fashion pusat kota" },
]);

export function formatUsd(amount) {
  const num = Math.trunc(Number(amount) || 0);
  const abs = Math.abs(num);
  return `${num < 0 ? "-" : ""}$${abs.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ".")}`;
}

export function validatePhonePost(content) {
  const clean = String(content ?? "").replace(/[\u0000-\u001F\u007F]/g, " ").replace(/\s+/g, " ").trim();
  if (clean.length < 5) return { ok: false, clean, error: "Isi kiriman minimal 5 karakter." };
  if (clean.length > 140) return { ok: false, clean: clean.slice(0, 140), error: "Isi kiriman maksimal 140 karakter." };
  return { ok: true, clean, error: "" };
}

export function parsePhoneState(rawJson) {
  if (typeof rawJson !== "string" || !rawJson.trim()) return null;
  try {
    const p = JSON.parse(rawJson);
    if (!p || typeof p !== "object") return null;
    return {
      name: String(p.name || "Warga"),
      phone: String(p.phone || "555-0000"),
      cash: Number(p.cash) || 0,
      bank: Number(p.bank) || 0,
      bankAcc: String(p.bankAcc || "-"),
      ktp: Boolean(p.ktp),
      sim: Boolean(p.sim),
      bpjs: Boolean(p.bpjs),
      hunt: Boolean(p.hunt),
      factionTag: String(p.factionTag || "Warga"),
      callState: Number(p.callState) || 0,
      callPeerNum: String(p.callPeerNum || ""),
      callPeerName: String(p.callPeerName || ""),
      adPrice: Number(p.adPrice) || 100,
      contacts: Array.isArray(p.contacts) ? p.contacts : [],
    };
  } catch {
    return null;
  }
}

export function renderPhonePostCard(doc, post, onReply) {
  const card = doc.createElement("div");
  card.className = "p-card";
  card.setAttribute("role", "listitem");

  const top = doc.createElement("div");
  top.className = "p-card-top";
  const author = doc.createElement("span");
  author.className = "p-card-title";
  author.textContent = `${post.author || "Warga"} (${post.number || "-"})`;
  const ts = doc.createElement("span");
  ts.className = "mini-meta";
  ts.textContent = String(post.ts || "");
  top.append(author, ts);

  const body = doc.createElement("div");
  body.className = "p-card-body";
  body.textContent = String(post.content || "");
  card.append(top, body);

  if (onReply && post.number) {
    const acts = doc.createElement("div");
    acts.className = "p-card-actions";
    const btn = doc.createElement("button");
    btn.type = "button";
    btn.className = "mini-btn";
    btn.textContent = `SMS ${post.number}`;
    btn.addEventListener("click", () => onReply(post.number));
    acts.appendChild(btn);
    card.appendChild(acts);
  }
  return card;
}

function initPhoneApp() {
  const els = {
    clock: document.getElementById("phoneClock"),
    numBadge: document.getElementById("phoneNumberBadge"),
    closeBtn: document.getElementById("closeBtn"),
    callBanner: document.getElementById("callBanner"),
    callStatusLabel: document.getElementById("callStatusLabel"),
    callPeerLabel: document.getElementById("callPeerLabel"),
    answerCallBtn: document.getElementById("answerCallBtn"),
    hangupCallBtn: document.getElementById("hangupCallBtn"),
    feedback: document.getElementById("feedbackBar"),
    homeCharName: document.getElementById("homeCharName"),
    homeSubMeta: document.getElementById("homeSubMeta"),
    homeCash: document.getElementById("homeCash"),
    homeBank: document.getElementById("homeBank"),
    homeBankAcc: document.getElementById("homeBankAcc"),
    homeDocsRow: document.getElementById("homeDocsRow"),
    homeRefreshBtn: document.getElementById("homeRefreshBtn"),
    smsHeadTitle: document.getElementById("smsHeadTitle"),
    smsInboxBtn: document.getElementById("smsInboxBtn"),
    smsList: document.getElementById("smsList"),
    smsTargetInput: document.getElementById("smsTargetInput"),
    smsBodyInput: document.getElementById("smsBodyInput"),
    smsSendBtn: document.getElementById("smsSendBtn"),
    contactsCount: document.getElementById("contactsCount"),
    contactNameInput: document.getElementById("contactNameInput"),
    contactNumInput: document.getElementById("contactNumInput"),
    contactAddBtn: document.getElementById("contactAddBtn"),
    contactsList: document.getElementById("contactsList"),
    dialNumInput: document.getElementById("dialNumInput"),
    dialBtn: document.getElementById("dialBtn"),
    svcNoteInput: document.getElementById("svcNoteInput"),
    feedTabTwit: document.getElementById("feedTabTwit"),
    feedTabAd: document.getElementById("feedTabAd"),
    feedContentInput: document.getElementById("feedContentInput"),
    feedPublishBtn: document.getElementById("feedPublishBtn"),
    feedList: document.getElementById("feedList"),
    gpsList: document.getElementById("gpsList"),
  };

  let state = null;
  let activeApp = "home";
  let feedType = "twit";
  let messages = [];
  let posts = [];
  let fbTimer = null;

  function updateClock() {
    const d = new Date();
    els.clock.textContent = `${String(d.getHours()).padStart(2, "0")}:${String(d.getMinutes()).padStart(2, "0")}`;
  }
  updateClock();
  setInterval(updateClock, 15000);

  function showFeedback(ok, text) {
    if (fbTimer) clearTimeout(fbTimer);
    const msg = String(text || "").trim();
    els.feedback.textContent = msg;
    els.feedback.classList.remove("is-ok", "is-err");
    if (!msg) {
      els.feedback.classList.add("hidden");
      return;
    }
    els.feedback.classList.add(ok ? "is-ok" : "is-err");
    els.feedback.classList.remove("hidden");
    fbTimer = setTimeout(() => els.feedback.classList.add("hidden"), 4200);
  }

  function openApp(appKey) {
    activeApp = appKey;
    document.querySelectorAll(".app-view").forEach((v) => v.classList.toggle("is-active", v.id === `app-${appKey}`));
    document.querySelectorAll(".dock-btn").forEach((b) => b.classList.toggle("is-active", b.dataset.app === appKey));
    if (appKey === "sms") emitCef("phone:req_messages", els.smsTargetInput.value.trim());
    if (appKey === "feed") emitCef("phone:req_posts", feedType);
  }

  function openSmsWith(num) {
    els.smsTargetInput.value = num;
    els.smsHeadTitle.textContent = `Obrolan · ${num}`;
    openApp("sms");
  }

  function renderState() {
    if (!state) return;
    els.numBadge.textContent = state.phone;
    els.homeCharName.textContent = state.name;
    els.homeSubMeta.textContent = `HP: ${state.phone} · Faksi: ${state.factionTag}`;
    els.homeCash.textContent = formatUsd(state.cash);
    els.homeBank.textContent = formatUsd(state.bank);
    els.homeBankAcc.textContent = state.bankAcc || "-";

    els.homeDocsRow.replaceChildren();
    const docs = [
      ["KTP", state.ktp],
      ["SIM", state.sim],
      ["BPJS", state.bpjs],
      ["Izin Buru", state.hunt],
    ];
    for (const [lbl, owned] of docs) {
      const p = document.createElement("span");
      p.className = owned ? "doc-pill is-owned" : "doc-pill";
      p.textContent = `${lbl}: ${owned ? "Aktif" : "Belum"}`;
      els.homeDocsRow.appendChild(p);
    }

    // Call banner
    if (state.callState > 0) {
      els.callBanner.classList.remove("hidden");
      els.callStatusLabel.textContent = state.callState === 1 ? "Memanggil..." : state.callState === 2 ? "Panggilan Masuk!" : "Tersambung (/p pesan)";
      els.callPeerLabel.textContent = `${state.callPeerName || "Warga"} (${state.callPeerNum || "-"})`;
      els.answerCallBtn.classList.toggle("hidden", state.callState !== 2);
    } else {
      els.callBanner.classList.add("hidden");
    }

    // Contacts
    els.contactsCount.textContent = `${state.contacts.length} kontak`;
    els.contactsList.replaceChildren();
    if (!state.contacts.length) {
      const emp = document.createElement("div");
      emp.className = "empty-state";
      emp.textContent = "Belum ada kontak tersimpan.";
      els.contactsList.appendChild(emp);
    } else {
      for (const c of state.contacts) {
        const card = document.createElement("div");
        card.className = "p-card";
        card.setAttribute("role", "listitem");
        const top = document.createElement("div");
        top.className = "p-card-top";
        const nm = document.createElement("span");
        nm.className = "p-card-title";
        nm.textContent = `${c.name} (${c.number})`;
        const on = document.createElement("span");
        on.className = "mini-meta";
        on.textContent = c.online ? "ONLINE" : "OFFLINE";
        top.append(nm, on);
        const acts = document.createElement("div");
        acts.className = "p-card-actions";
        const smsB = document.createElement("button");
        smsB.type = "button";
        smsB.className = "mini-btn";
        smsB.textContent = "SMS";
        smsB.addEventListener("click", () => openSmsWith(c.number));
        const callB = document.createElement("button");
        callB.type = "button";
        callB.className = "mini-btn is-ok";
        callB.textContent = "Telepon";
        callB.addEventListener("click", () => emitCef("phone:dial", c.number));
        acts.append(smsB, callB);
        card.append(top, acts);
        els.contactsList.appendChild(card);
      }
    }
  }

  function renderMessages() {
    els.smsList.replaceChildren();
    if (!messages.length) {
      const emp = document.createElement("div");
      emp.className = "empty-state";
      emp.textContent = "Belum ada riwayat SMS. Masukkan nomor tujuan di bawah untuk mengirim pesan.";
      els.smsList.appendChild(emp);
      return;
    }
    for (const m of messages) {
      const card = document.createElement("div");
      card.className = "p-card";
      card.setAttribute("role", "listitem");
      const top = document.createElement("div");
      top.className = "p-card-top";
      const who = document.createElement("span");
      who.className = "p-card-title";
      const isMe = state && m.from === state.phone;
      who.textContent = isMe ? `Ke ${m.to}` : `${m.fromName || m.from} (${m.from})`;
      const ts = document.createElement("span");
      ts.className = "mini-meta";
      ts.textContent = m.ts || "";
      top.append(who, ts);
      const body = document.createElement("div");
      body.className = "p-card-body";
      body.textContent = m.body || "";
      card.append(top, body);
      if (!isMe && m.from) {
        card.addEventListener("click", () => openSmsWith(m.from));
      }
      els.smsList.appendChild(card);
    }
  }

  function renderPosts() {
    els.feedTabTwit.classList.toggle("is-active", feedType === "twit");
    els.feedTabAd.classList.toggle("is-active", feedType === "ad");
    els.feedPublishBtn.textContent = feedType === "ad" ? "Iklan ($100)" : "Kicau";
    els.feedList.replaceChildren();
    if (!posts.length) {
      const emp = document.createElement("div");
      emp.className = "empty-state";
      emp.textContent = feedType === "ad" ? "Belum ada iklan baris kota." : "Belum ada kicauan kota.";
      els.feedList.appendChild(emp);
      return;
    }
    for (const p of posts) {
      els.feedList.appendChild(renderPhonePostCard(document, p, (num) => openSmsWith(num)));
    }
  }

  // Render static GPS list
  for (const dest of PHONE_GPS_DESTINATIONS) {
    const card = document.createElement("div");
    card.className = "p-card";
    const top = document.createElement("div");
    top.className = "p-card-top";
    const title = document.createElement("span");
    title.className = "p-card-title";
    title.textContent = dest.label;
    const go = document.createElement("button");
    go.type = "button";
    go.className = "mini-btn is-ok";
    go.textContent = "Arahkan GPS";
    go.addEventListener("click", () => emitCef("phone:gps", dest.code));
    top.append(title, go);
    const sub = document.createElement("div");
    sub.className = "mini-meta";
    sub.textContent = dest.sub;
    card.append(top, sub);
    els.gpsList.appendChild(card);
  }

  // Events
  const closePhone = () => emitCef("phone:close");
  els.closeBtn.addEventListener("click", closePhone);
  els.homeRefreshBtn.addEventListener("click", () => emitCef("phone:ui_ready"));
  document.querySelectorAll("[data-open-app]").forEach((b) => b.addEventListener("click", () => openApp(b.dataset.openApp)));
  document.querySelectorAll(".dock-btn").forEach((b) => b.addEventListener("click", () => openApp(b.dataset.app)));

  els.smsInboxBtn.addEventListener("click", () => {
    els.smsTargetInput.value = "";
    els.smsHeadTitle.textContent = "Pesan & Kotak Masuk";
    emitCef("phone:req_messages", "");
  });
  els.smsSendBtn.addEventListener("click", () => {
    const num = els.smsTargetInput.value.trim();
    const body = els.smsBodyInput.value.trim();
    if (!num || !body) return showFeedback(false, "Isi nomor tujuan dan pesan SMS.");
    emitCef("phone:send_sms", num, body);
    els.smsBodyInput.value = "";
  });

  els.contactAddBtn.addEventListener("click", () => {
    const nm = els.contactNameInput.value.trim();
    const num = els.contactNumInput.value.trim();
    if (nm.length < 2 || num.length < 4) return showFeedback(false, "Nama (min 2) & Nomor HP (min 4) wajib diisi.");
    emitCef("phone:add_contact", nm, num);
    els.contactNameInput.value = "";
    els.contactNumInput.value = "";
  });

  els.dialBtn.addEventListener("click", () => {
    const num = els.dialNumInput.value.trim();
    if (num.length < 4) return showFeedback(false, "Masukkan nomor tujuan valid.");
    emitCef("phone:dial", num);
  });
  els.answerCallBtn.addEventListener("click", () => emitCef("phone:call_action", "answer"));
  els.hangupCallBtn.addEventListener("click", () => emitCef("phone:call_action", "hangup"));

  document.querySelectorAll("[data-service]").forEach((btn) => {
    btn.addEventListener("click", () => {
      emitCef("phone:service_call", btn.dataset.service, els.svcNoteInput.value.trim());
      els.svcNoteInput.value = "";
    });
  });

  els.feedTabTwit.addEventListener("click", () => {
    feedType = "twit";
    renderPosts();
    emitCef("phone:req_posts", "twit");
  });
  els.feedTabAd.addEventListener("click", () => {
    feedType = "ad";
    renderPosts();
    emitCef("phone:req_posts", "ad");
  });
  els.feedPublishBtn.addEventListener("click", () => {
    const chk = validatePhonePost(els.feedContentInput.value);
    if (!chk.ok) return showFeedback(false, chk.error);
    emitCef("phone:create_post", feedType, chk.clean);
    els.feedContentInput.value = "";
  });

  onCef("phone:state", (raw) => {
    const p = parsePhoneState(raw);
    if (!p) return;
    state = p;
    renderState();
  });
  onCef("phone:messages", (raw) => {
    try {
      const d = JSON.parse(raw);
      messages = Array.isArray(d?.messages) ? d.messages : [];
      renderMessages();
    } catch {}
  });
  onCef("phone:posts", (raw) => {
    try {
      const d = JSON.parse(raw);
      if (d?.postType) feedType = d.postType;
      posts = Array.isArray(d?.posts) ? d.posts : [];
      renderPosts();
    } catch {}
  });
  onCef("phone:feedback", (ok, msg) => showFeedback(Boolean(ok), String(msg || "")));
  onCef("cef:escape_menu", closePhone);
  window.addEventListener("keydown", (ev) => {
    if (ev.key === "Escape") {
      ev.preventDefault();
      closePhone();
    }
  });

  emitCef("phone:ui_ready");

  if (!isCefRuntime()) {
    simulateServerEvent("phone:state", JSON.stringify({
      name: "Bent Cassano", phone: "555-1001", cash: 6500, bank: 28000, bankAcc: "10000001",
      ktp: true, sim: true, bpjs: false, hunt: true, factionTag: "SAPD", callState: 0, adPrice: 100,
      contacts: [{ name: "Raka Pratama", number: "555-1002", online: true }],
    }));
  }
}

if (typeof document !== "undefined") {
  initPhoneApp();
}
