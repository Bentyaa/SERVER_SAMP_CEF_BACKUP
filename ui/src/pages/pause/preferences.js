export const defaults = [77,113,67,66,78,82,18,162,76,74,112,114,84,27];
const labels = ["HP", "Inventory / Glovebox", "Jongkok", "Bicara / PTT", "PTT radio", "Radio HT",
  "ox_target", "Engine", "Lock", "Seatbelt", "Radial", "Emote", "Chat", "Pause"];
const reserved = [65,68,69,70,75,83,87,88,90,115,117];

export function validateKeys(keys) {
  if (keys.length !== defaults.length) return "Profil tombol tidak lengkap.";
  for (const [index, key] of keys.entries()) {
    const letter = key >= 65 && key <= 90;
    if (!Number.isInteger(key) || reserved.includes(key) || (index === 2 && !letter)
        || (!letter && !(key >= 112 && key <= 123) && key !== defaults[index])) {
      return index === 2 ? "Gunakan huruf bebas untuk jongkok." : "Tombol dilindungi atau tidak tersedia.";
    }
    if (keys.indexOf(key) !== index) return labels[index] + " bentrok dengan " + labels[keys.indexOf(key)] + ".";
  }
  return "";
}

function name(key) {
  return ({18:"ALT",162:"Ctrl kiri",27:"Esc"})[key] || (key >= 112 ? "F" + (key - 111) : String.fromCharCode(key));
}

export function initPreferences(doc, win, api) {
  const get = id => doc.getElementById(id);
  if (!get("bindRows")) return;
  let keys = [...defaults], saved = [...defaults], editing = -1, account = 0;
  function draft() {
    if (!account) return;
    try {
      win.localStorage.setItem("evo.draft." + account, JSON.stringify({ base: saved.join(), keys }));
    } catch {}
  }
  const note = text => { get("bindNote").textContent = text; };
  const rows = labels.map((label, i) => {
    const line = doc.createElement("div");
    line.textContent = label;
    const btn = doc.createElement("button");
    btn.addEventListener("click", () => {
      editing = i;
      render();
      note(i === 6 ? "Pilih tombol tahan. Klik kanan selalu untuk fokus. Reset untuk ALT." : "Tekan huruf atau F1–F12.");
    });
    line.appendChild(btn);
    get("bindRows").appendChild(line);
    return btn;
  });
  function render() {
    rows.forEach((button, i) => { button.textContent = i === editing ? "…" : name(keys[i]) + (i === 6 ? " + RMB" : ""); });
    get("saveKeys").disabled = !account || editing !== -1 || keys.join() === saved.join();
  }
  function assign(key) {
    const next = [...keys];
    next[editing] = key;
    const reason = validateKeys(next);
    if (!reason) { keys = next; draft(); }
    note(reason || "Perubahan belum disimpan.");
    editing = -1;
    render();
  }
  win.addEventListener("keydown", event => {
    if (editing < 0 || event.repeat) return;
    if (get("settingsPanel")?.classList.contains?.("hidden")) { editing = -1; return; }
    event.preventDefault();
    event.stopImmediatePropagation();
    assign(event.code === "ControlLeft" ? 162 : event.code === "AltLeft" ? 18 : event.keyCode);
  }, true);
  win.addEventListener("contextmenu", event => {
    if (editing < 0) return;
    event.preventDefault();
    if (editing === 6) assign(18);
  });
  get("resetKeys").onclick = () => {
    keys = [...defaults];
    draft();
    editing = -1;
    render();
    note("Default dipilih. Tekan Simpan untuk menerapkan.");
  };
  get("saveKeys").onclick = () => {
    if (get("saveKeys").disabled) return;
    get("saveKeys").disabled = true;
    note("Menyimpan…");
    api.emitCef("pause:saveKeys", keys.join(","));
  };
  api.onCef("pause:keys", (uid, csv, ok) => {
    const next = csv.split(",").map(Number);
    if (validateKeys(next)) return;
    const first = account !== uid;
    account = uid;
    saved = next;
    keys = [...next];
    editing = -1;
    try {
      win.localStorage.setItem("evo.keys." + uid, csv);
      const local = JSON.parse(win.localStorage.getItem("evo.draft." + uid) || "null");
      if (first && local?.base === csv && Array.isArray(local.keys) && !validateKeys(local.keys)) keys = local.keys;
      else draft();
    } catch {}
    get("pttHint").textContent = "Bicara " + name(keys[3]) + " / Z · Radio " + name(keys[4]) + " · Mute berlaku untuk keduanya.";
    note(ok ? "Tersimpan di akun. Hindari tombol gerakan dan kontrol GTA." : "Penyimpanan gagal. Profil lama dipulihkan.");
    render();
  });
  const fields = ["brightness", "distance", "sfx", "music", "aa", "resolution"];
  let modes = [], initialized = false, pending = false, timer;
  let accepted = false;
  function failDevice(reason) {
    win.clearTimeout?.(timer);
    pending = false;
    get("deviceNote").textContent = reason;
    get("retryDevice").hidden = false;
    get("applyDevice").disabled = true;
  }
  api.onCef("evo:pending", () => {
    if (!pending) return;
    accepted = true;
    get("deviceNote").textContent = "client.dll aktif · Menunggu pengaturan GTA…";
  });
  function requestDevice(payload = "{}") {
    if (pending) return;
    pending = true;
    accepted = false;
    get("retryDevice").hidden = true;
    get("applyDevice").disabled = true;
    get("deviceNote").textContent = initialized ? "Menerapkan…" : "Memeriksa koneksi ke client.dll…";
    timer = win.setTimeout?.(() => {
      failDevice(accepted
        ? "client.dll menerima permintaan, tetapi GTA belum mengirim evo:device. Periksa client.log."
        : "Tidak ada balasan IPC dari client.dll. Periksa versi cef/client.dll setelah Launcher berjalan.");
    }, 3500);
    try {
      if (api.emitCef("evo:preferences", payload) === false)
        failDevice("Bridge renderer CEF tidak tersedia di halaman Pause.");
    } catch {
      failDevice("Renderer CEF gagal mengirim evo:preferences.");
    }
  }
  get("retryDevice").onclick = () => requestDevice();
  function update() {
    for (const id of fields) {
      const value = Number(get(id).value);
      get(id + "Value").textContent = id === "resolution" ? modes[value]?.[1] || "Saat ini"
        : id === "distance" ? (value / 10).toFixed(1) + "×"
        : id === "aa" ? ["", "Nonaktif", "2×", "3×", "4×"][value]
        : Math.round(100 * value / (id === "brightness" ? 384 : 64)) + "%";
    }
  }
  for (const id of fields) get(id).oninput = update;
  api.onCef("evo:device", raw => {
    let device;
    try { device = JSON.parse(raw); } catch { return failDevice("Respons evo:device bukan JSON valid."); }
    if (!device || (!device.error && !Array.isArray(device.modes))) return failDevice("Format evo:device tidak lengkap.");
    win.clearTimeout?.(timer);
    pending = false;
    get("retryDevice").hidden = true;
    if (device.error) {
      get("deviceNote").textContent = device.error;
      get("applyDevice").disabled = !initialized;
      get("retryDevice").hidden = initialized;
      return;
    }
    get("aa").max = device.maxAA || 4;
    modes = device.modes.map(([index,w,h]) => [index,w + " × " + h]);
    if (!modes.some(([index]) => index === device.resolution)) modes.unshift([device.resolution,"Mode saat ini"]);
    get("resolution").max = modes.length - 1;
    for (const id of fields) {
      get(id).value = id === "resolution" ? modes.findIndex(([index]) => index === device.resolution) : device[id];
      get(id).disabled = false;
    }
    get("applyDevice").disabled = false;
    get("deviceNote").textContent = device.applied ? "Pengaturan diterapkan. Perubahan mode video menunggu restart." : "client.dll aktif · Pengaturan tersimpan di perangkat ini.";
    initialized = true;
    update();
  });
  get("applyDevice").onclick = () => {
    if (!initialized) return;
    const settings = Object.fromEntries(fields.map(id => [id, Number(get(id).value)]));
    settings.resolution = modes[settings.resolution][0];
    requestDevice(JSON.stringify(settings));
  };
  render();
  return function change(tab) {
    editing = -1;
    if (keys.join() !== saved.join()) note("Draf lokal belum disimpan ke akun.");
    render();
    const device = tab === "display" || tab === "audio";
    get("deviceFooter").classList.toggle("hidden", !device);
    if (device && !initialized) requestDevice();
  };
}
