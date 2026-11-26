import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

export const DB_OFFLINE_HINT = "Koneksi database server belum aktif.";

/**
 * Menentukan teks footer #playerHint setelah menerima auth:result agar tidak pernah
 * menampilkan pesan kontradiktif (mis. "Database MySQL belum aktif" bersamaan dengan "Akun ditemukan"),
 * sekaligus membersihkan pesan DB mati bila server kembali merespons normal.
 */
export function resolvePlayerHintAfterResult(ok, message, currentHint = "", fallbackHint = "") {
  const msg = String(message || "");
  if (ok) {
    return "Autentikasi berhasil. Memuat daftar karakter...";
  }
  if (/database/i.test(msg)) {
    return DB_OFFLINE_HINT;
  }
  const cur = String(currentHint || "");
  if (cur === DB_OFFLINE_HINT) {
    return String(fallbackHint || "");
  }
  return cur;
}

export function initLoginApp(deps = {}) {
  const doc = deps.doc || document;
  const bridge = deps.bridge || { emitCef, isCefRuntime, onCef, simulateServerEvent };

  const tabLogin = doc.getElementById("tabLogin");
  const tabRegister = doc.getElementById("tabRegister");
  const authForm = doc.getElementById("authForm");
  const usernameInput = doc.getElementById("usernameInput");
  const passwordInput = doc.getElementById("passwordInput");
  const confirmField = doc.getElementById("confirmField");
  const confirmInput = doc.getElementById("confirmInput");
  const submitBtn = doc.getElementById("submitBtn");
  const statusBox = doc.getElementById("statusBox");
  const playerHint = doc.getElementById("playerHint");
  const serverTitle = doc.getElementById("serverTitle");
  const mockBanner = doc.getElementById("mockBanner");

  let currentMode = "login";
  let isSubmitting = false;
  let lastInitHint = "";

  function setStatus(type, message) {
    statusBox.className = `status-box ${type}`;
    statusBox.textContent = message;
    statusBox.classList.remove("hidden");
  }

  function clearStatus() {
    statusBox.classList.add("hidden");
    statusBox.textContent = "";
  }

  function setMode(mode) {
    currentMode = mode;
    clearStatus();
    const isRegister = mode === "register";
    tabLogin.classList.toggle("active", !isRegister);
    tabRegister.classList.toggle("active", isRegister);
    tabLogin.setAttribute("aria-selected", String(!isRegister));
    tabRegister.setAttribute("aria-selected", String(isRegister));
    confirmField.classList.toggle("hidden", !isRegister);
    confirmInput.required = isRegister;
    submitBtn.textContent = isRegister ? "Buat Akun Baru" : "Masuk ke Kota";
  }

  tabLogin.addEventListener("click", () => setMode("login"));
  tabRegister.addEventListener("click", () => setMode("register"));

  // Bersihkan status lama saat pengguna mulai mengubah isian form
  for (const inputEl of [usernameInput, passwordInput, confirmInput]) {
    inputEl.addEventListener("input", () => {
      if (!isSubmitting && !statusBox.classList.contains("hidden")) {
        clearStatus();
      }
    });
  }

  authForm.addEventListener("submit", (event) => {
    event.preventDefault();
    if (isSubmitting) return;

    const username = usernameInput.value.trim();
    const password = passwordInput.value;

    if (username.length < 3 || username.length > 24) {
      setStatus("error", "Nama pengguna harus antara 3 hingga 24 karakter.");
      return;
    }
    if (password.length < 6) {
      setStatus("error", "Kata sandi minimal 6 karakter.");
      return;
    }
    if (currentMode === "register" && password !== confirmInput.value) {
      setStatus("error", "Konfirmasi kata sandi tidak cocok.");
      return;
    }

    isSubmitting = true;
    submitBtn.disabled = true;
    setStatus("info", currentMode === "register" ? "Mendaftarkan akun..." : "Memverifikasi kredensial...");

    if (currentMode === "register") {
      bridge.emitCef("auth:register", username, password);
    } else {
      bridge.emitCef("auth:login", username, password);
    }

    // Simulasi respons server otomatis saat berjalan di browser lokal (Mock Mode)
    if (!bridge.isCefRuntime()) {
      setTimeout(() => {
        if (password === "salah123") {
          bridge.simulateServerEvent("auth:result", false, "Kata sandi salah (simulasi mock).");
        } else {
          bridge.simulateServerEvent("auth:result", true, `Selamat datang kembali, ${username}! (simulasi mock)`);
        }
      }, 350);
    }
  });

  // Event dari Pawn -> JS
  bridge.onCef("auth:init", (playerName, accountExists, title) => {
    isSubmitting = false;
    submitBtn.disabled = false;
    if (title) serverTitle.textContent = String(title);
    if (playerName) {
      usernameInput.value = String(playerName);
    }
    const exists = Boolean(accountExists);
    setMode(exists ? "login" : "register");
    lastInitHint = exists
      ? `Akun ${playerName} ditemukan. Silakan masukkan kata sandi Anda.`
      : `Akun ${playerName} belum terdaftar. Silakan buat kata sandi baru.`;
    playerHint.textContent = lastInitHint;
  });

  bridge.onCef("auth:result", (ok, message) => {
    isSubmitting = false;
    submitBtn.disabled = false;
    const msg = String(message || (ok ? "Berhasil!" : "Terjadi kesalahan."));
    setStatus(ok ? "success" : "error", msg);
    playerHint.textContent = resolvePlayerHintAfterResult(
      Boolean(ok),
      msg,
      playerHint.textContent,
      lastInitHint
    );
    if (ok) {
      passwordInput.value = "";
      confirmInput.value = "";
    }
  });

  // Beri tahu server bahwa halaman Login sudah siap menerima data awal
  if (!bridge.isCefRuntime()) {
    mockBanner.classList.remove("hidden");
    bridge.simulateServerEvent("auth:init", "Budi_Santoso", true, "Kota Impian Roleplay");
  } else {
    bridge.emitCef("auth:ui_ready");
  }
}

if (typeof document !== "undefined" && document.getElementById("authForm")) {
  initLoginApp();
}
