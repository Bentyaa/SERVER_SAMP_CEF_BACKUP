import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";

/**
 * Menentukan teks footer #playerHint setelah menerima auth:result agar tidak pernah
 * menampilkan pesan kontradiktif (mis. "Database MySQL belum aktif" bersamaan dengan "Akun ditemukan").
 */
export function resolvePlayerHintAfterResult(ok, message, currentHint = "") {
  const msg = String(message || "");
  if (ok) {
    return "Autentikasi berhasil. Memuat daftar karakter...";
  }
  if (/database/i.test(msg)) {
    return "Koneksi database server belum aktif.";
  }
  return String(currentHint || "");
}

function initLoginApp() {
  const tabLogin = document.getElementById("tabLogin");
  const tabRegister = document.getElementById("tabRegister");
  const authForm = document.getElementById("authForm");
  const usernameInput = document.getElementById("usernameInput");
  const passwordInput = document.getElementById("passwordInput");
  const confirmField = document.getElementById("confirmField");
  const confirmInput = document.getElementById("confirmInput");
  const submitBtn = document.getElementById("submitBtn");
  const statusBox = document.getElementById("statusBox");
  const playerHint = document.getElementById("playerHint");
  const serverTitle = document.getElementById("serverTitle");
  const mockBanner = document.getElementById("mockBanner");

  let currentMode = "login";
  let isSubmitting = false;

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
      emitCef("auth:register", username, password);
    } else {
      emitCef("auth:login", username, password);
    }

    // Simulasi respons server otomatis saat berjalan di browser lokal (Mock Mode)
    if (!isCefRuntime()) {
      setTimeout(() => {
        if (password === "salah123") {
          simulateServerEvent("auth:result", false, "Kata sandi salah (simulasi mock).");
        } else {
          simulateServerEvent("auth:result", true, `Selamat datang kembali, ${username}! (simulasi mock)`);
        }
      }, 350);
    }
  });

  // Event dari Pawn -> JS
  onCef("auth:init", (playerName, accountExists, title) => {
    isSubmitting = false;
    submitBtn.disabled = false;
    if (title) serverTitle.textContent = String(title);
    if (playerName) {
      usernameInput.value = String(playerName);
    }
    const exists = Boolean(accountExists);
    setMode(exists ? "login" : "register");
    playerHint.textContent = exists
      ? `Akun ${playerName} ditemukan. Silakan masukkan kata sandi Anda.`
      : `Akun ${playerName} belum terdaftar. Silakan buat kata sandi baru.`;
  });

  onCef("auth:result", (ok, message) => {
    isSubmitting = false;
    submitBtn.disabled = false;
    const msg = String(message || (ok ? "Berhasil!" : "Terjadi kesalahan."));
    setStatus(ok ? "success" : "error", msg);
    playerHint.textContent = resolvePlayerHintAfterResult(Boolean(ok), msg, playerHint.textContent);
    if (ok) {
      passwordInput.value = "";
      confirmInput.value = "";
    }
  });

  // Beri tahu server bahwa halaman Login sudah siap menerima data awal
  if (!isCefRuntime()) {
    mockBanner.classList.remove("hidden");
    simulateServerEvent("auth:init", "Budi_Santoso", true, "Kota Impian Roleplay");
  } else {
    emitCef("auth:ui_ready");
  }
}

if (typeof document !== "undefined" && document.getElementById("authForm")) {
  initLoginApp();
}
