/**
 * Kota Impian Documents — 0 innerHTML, 100% XSS-safe
 */
import { emitCef, onCef } from "../../bridge/cef-bridge.js";
const createCefBridge = () => ({ emit: emitCef, on: onCef });

if (typeof document !== "undefined") {
  const cef = createCefBridge();
  const state = {
    player: { firstname: "-", lastname: "-", dob: "-", job: "CIVILIAN" },
    myDocuments: [],
    myCopies: [],
    isSigned: false
  };

  function fullName() {
    const fn = state.player.firstname && state.player.firstname !== "-" ? state.player.firstname : "";
    const ln = state.player.lastname && state.player.lastname !== "-" ? state.player.lastname : "";
    return `${fn} ${ln}`.trim() || "Warga Kota Impian";
  }

  function renderProfile() {
    document.getElementById("issuerFirstname").textContent = state.player.firstname || "-";
    document.getElementById("issuerLastname").textContent = state.player.lastname || "-";
    document.getElementById("issuerDob").textContent = state.player.dob || "-";
    document.getElementById("issuerJob").textContent = state.player.job || "CIVILIAN";
    const role = String(state.player.job || "CIVILIAN").toUpperCase();
    document.getElementById("folderRoleLabel").textContent = `FOLDER · ${role}`;
    document.getElementById("templatesHeading").textContent = `Templates · ${role}`;
  }

  function formatDocTypeLabel(docType) {
    const t = String(docType || "custom").toLowerCase();
    const map = {
      skck: "SKCK",
      sks: "SKS",
      gunlic: "LISENSI SENJATA",
      kta: "KTA",
      ktp: "KTP",
      sim: "SIM",
      bpjs: "BPJS",
      copy: "SALINAN",
    };
    return map[t] || "WARGA";
  }

  function openPreview(doc) {
    const typeTag = formatDocTypeLabel(doc.docType);
    const statusTxt = String(doc.status || "active") === "revoked" ? "DICABUT" : "AKTIF";
    const expTxt = doc.expiresAt ? ` · Berlaku s/d: ${doc.expiresAt}` : "";
    document.getElementById("modalDocTitle").textContent = doc.title || "DOCUMENT";
    document.getElementById("modalDocMeta").textContent =
      `[${typeTag} · ${statusTxt}] Issuer: ${doc.issuer || "Warga"} · Job: ${doc.job || "-"} · Date: ${doc.date || "-"}${expTxt}`;
    document.getElementById("modalDocBody").textContent = doc.body || "(Tidak ada deskripsi)";
    const wrap = document.getElementById("modalDocFields");
    wrap.textContent = "";
    (Array.isArray(doc.fields) ? doc.fields : []).forEach((f) => {
      const card = document.createElement("div");
      card.className = "modal-field-card";
      const k = document.createElement("div");
      k.className = "modal-field-k";
      k.textContent = f.name || "FIELD";
      const v = document.createElement("div");
      v.className = "modal-field-v";
      v.textContent = f.value || "-";
      card.appendChild(k);
      card.appendChild(v);
      wrap.appendChild(card);
    });
    document.getElementById("modalDocSig").textContent = doc.signature ? `Signed: ${doc.signature}` : "Unsigned";
    document.getElementById("docModalBackdrop").classList.add("open");
  }

  function renderTable(items, query, tableId, emptyId, bodyId, isCopy) {
    const q = String(query || "").trim().toLowerCase();
    const list = items.filter((d) => !q || String(d.title || "").toLowerCase().includes(q));
    const tableEl = document.getElementById(tableId);
    const emptyEl = document.getElementById(emptyId);
    const bodyEl = document.getElementById(bodyId);
    bodyEl.textContent = "";

    if (list.length === 0) {
      tableEl.classList.add("is-hidden");
      emptyEl.classList.remove("is-hidden");
      return;
    }
    tableEl.classList.remove("is-hidden");
    emptyEl.classList.add("is-hidden");

    list.forEach((doc) => {
      const row = document.createElement("div");
      row.className = "doc-row";

      const cName = document.createElement("div");
      cName.className = "doc-name";
      const tagEl = document.createElement("span");
      const isRevoked = String(doc.status || "active") === "revoked";
      tagEl.className = isRevoked ? "doc-tag is-revoked" : "doc-tag";
      tagEl.textContent = isRevoked ? `${formatDocTypeLabel(doc.docType)} · DICABUT` : formatDocTypeLabel(doc.docType);
      const titleSpan = document.createElement("span");
      titleSpan.textContent = doc.title || "-";
      cName.appendChild(tagEl);
      cName.appendChild(titleSpan);
      if (doc.expiresAt) {
        const expEl = document.createElement("span");
        expEl.className = "doc-exp-sub";
        expEl.textContent = `Berlaku s/d: ${doc.expiresAt}`;
        cName.appendChild(expEl);
      }

      const cJob = document.createElement("div");
      cJob.className = "doc-job";
      cJob.textContent = doc.job || "-";

      const cDate = document.createElement("div");
      cDate.className = "doc-date";
      cDate.textContent = doc.date || "-";

      const cAct = document.createElement("div");
      cAct.className = "doc-actions";

      const btnView = document.createElement("button");
      btnView.type = "button";
      btnView.className = "btn-row view";
      btnView.textContent = "View";
      btnView.addEventListener("click", () => openPreview(doc));
      cAct.appendChild(btnView);

      if (!isCopy) {
        const btnCopy = document.createElement("button");
        btnCopy.type = "button";
        btnCopy.className = "btn-row copy";
        btnCopy.textContent = "Copy";
        btnCopy.addEventListener("click", () => cef.emit("docs:give_copy", Number(doc.id)));
        cAct.appendChild(btnCopy);
      }

      const btnDel = document.createElement("button");
      btnDel.type = "button";
      btnDel.className = "btn-row delete";
      btnDel.textContent = "Delete";
      btnDel.addEventListener("click", () => {
        if (isCopy) {
          state.myCopies = state.myCopies.filter((d) => d.id !== doc.id);
          renderAllTables();
          cef.emit("docs:delete_copy", Number(doc.id));
        } else {
          state.myDocuments = state.myDocuments.filter((d) => d.id !== doc.id);
          renderAllTables();
          cef.emit("docs:delete", Number(doc.id));
        }
      });
      cAct.appendChild(btnDel);

      row.appendChild(cName);
      row.appendChild(cJob);
      row.appendChild(cDate);
      row.appendChild(cAct);
      bodyEl.appendChild(row);
    });
  }

  function renderAllTables() {
    renderTable(state.myDocuments, document.getElementById("searchMyDocs").value, "myDocsTable", "myDocsEmpty", "myDocsBody", false);
    renderTable(state.myCopies, document.getElementById("searchMyCopies").value, "myCopiesTable", "myCopiesEmpty", "myCopiesBody", true);
  }

  function addCustomFieldRow(nameVal = "FIELD NAME", valText = "") {
    const list = document.getElementById("customFieldsList");
    const item = document.createElement("div");
    item.className = "custom-field-item";

    const nameInput = document.createElement("input");
    nameInput.type = "text";
    nameInput.className = "custom-field-name";
    nameInput.value = nameVal;

    const row = document.createElement("div");
    row.className = "custom-field-row";

    const valInput = document.createElement("input");
    valInput.type = "text";
    valInput.className = "custom-field-val";
    valInput.placeholder = "Isi nilai kolom...";
    valInput.value = valText;

    const rmBtn = document.createElement("button");
    rmBtn.type = "button";
    rmBtn.className = "btn-remove-field";
    rmBtn.textContent = "×";
    rmBtn.addEventListener("click", () => item.remove());

    row.appendChild(valInput);
    row.appendChild(rmBtn);
    item.appendChild(nameInput);
    item.appendChild(row);
    list.appendChild(item);
  }

  function renderSignArea() {
    const area = document.getElementById("signatureArea");
    area.textContent = "";
    if (state.isSigned) {
      const sig = document.createElement("div");
      sig.className = "signature-display";
      sig.textContent = fullName();
      area.appendChild(sig);
      document.getElementById("authorDateText").textContent = "Tertanda secara digital";
    } else {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "btn-sign";
      btn.textContent = "✎ Klik untuk tanda tangan";
      btn.addEventListener("click", () => {
        state.isSigned = true;
        renderSignArea();
      });
      area.appendChild(btn);
      document.getElementById("authorDateText").textContent = "Date: (otomatis saat simpan)";
    }
  }

  function resetForm() {
    document.getElementById("citizenTitleInput").value = "";
    document.getElementById("paperLiveTitle").textContent = "UNTITLED DOCUMENT";
    document.getElementById("citizenBodyInput").value = "";
    document.getElementById("customFieldsList").textContent = "";
    addCustomFieldRow("FIELD NAME", "");
    state.isSigned = false;
    renderSignArea();
  }

  document.querySelectorAll(".nav-tab").forEach((tabBtn) => {
    tabBtn.addEventListener("click", () => {
      document.querySelectorAll(".nav-tab").forEach((t) => t.classList.remove("active"));
      document.querySelectorAll(".view-section").forEach((s) => s.classList.remove("active"));
      tabBtn.classList.add("active");
      const target = document.getElementById(`tab-${tabBtn.dataset.tab}`);
      if (target) target.classList.add("active");
    });
  });

  document.getElementById("citizenTitleInput").addEventListener("input", (e) => {
    const v = e.target.value.trim();
    document.getElementById("paperLiveTitle").textContent = v ? v.toUpperCase() : "UNTITLED DOCUMENT";
  });
  document.getElementById("btnAddField").addEventListener("click", () => addCustomFieldRow("FIELD NAME", ""));
  document.getElementById("btnResetForm").addEventListener("click", resetForm);
  document.getElementById("searchMyDocs").addEventListener("input", renderAllTables);
  document.getElementById("searchMyCopies").addEventListener("input", renderAllTables);
  document.getElementById("btnCloseDocModal").addEventListener("click", () => {
    document.getElementById("docModalBackdrop").classList.remove("open");
  });
  document.getElementById("btnCloseDocs").addEventListener("click", () => cef.emit("docs:close"));

  document.getElementById("btnIssueDoc").addEventListener("click", () => {
    const title = document.getElementById("citizenTitleInput").value.trim();
    const body = document.getElementById("citizenBodyInput").value.trim();
    if (!title) return;
    const fields = [];
    document.querySelectorAll(".custom-field-item").forEach((el) => {
      const fn = el.querySelector(".custom-field-name").value.trim();
      const fv = el.querySelector(".custom-field-val").value.trim();
      if (fn || fv) fields.push({ name: fn || "FIELD", value: fv || "-" });
    });
    const sig = state.isSigned ? fullName() : "";
    cef.emit("docs:issue", title, body, JSON.stringify(fields), sig);
    resetForm();
    const tabBtn = document.querySelector('.nav-tab[data-tab="my-docs"]');
    if (tabBtn) tabBtn.click();
  });

  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") {
      const modal = document.getElementById("docModalBackdrop");
      if (modal.classList.contains("open")) modal.classList.remove("open");
      else cef.emit("docs:close");
    }
  });

  cef.on("docs:profile", (raw) => {
    try {
      const p = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (p && typeof p === "object") {
        state.player = Object.assign({}, state.player, p);
        renderProfile();
      }
    } catch (_err) {}
  });
  cef.on("docs:own", (raw) => {
    try {
      const arr = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (Array.isArray(arr)) {
        state.myDocuments = arr;
        renderAllTables();
      }
    } catch (_err) {}
  });
  cef.on("docs:copies", (raw) => {
    try {
      const arr = typeof raw === "string" ? JSON.parse(raw) : raw;
      if (Array.isArray(arr)) {
        state.myCopies = arr;
        renderAllTables();
      }
    } catch (_err) {}
  });

  resetForm();
  renderProfile();
  renderAllTables();
  cef.emit("docs:ui_ready");
}
