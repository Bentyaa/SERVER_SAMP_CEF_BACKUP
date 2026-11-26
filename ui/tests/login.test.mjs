import test from "node:test";
import assert from "node:assert/strict";
import { resolvePlayerHintAfterResult } from "../src/pages/login/login.js";

test("resolvePlayerHintAfterResult mengganti 'Akun ditemukan' saat database belum aktif", () => {
  const prevHint = "Akun Budi_Santoso ditemukan. Silakan masukkan kata sandi Anda.";
  const next = resolvePlayerHintAfterResult(
    false,
    "Database MySQL belum aktif. Jalankan MySQL dan konfigurasi server/scriptfiles/db.ini.",
    prevHint
  );
  assert.equal(next, "Koneksi database server belum aktif.");
  assert.equal(/ditemukan/i.test(next), false);
});

test("resolvePlayerHintAfterResult mempertahankan hint akun pada error sandi dan memperbarui saat sukses", () => {
  const prevHint = "Akun Budi_Santoso ditemukan. Silakan masukkan kata sandi Anda.";
  assert.equal(resolvePlayerHintAfterResult(false, "Kata sandi salah.", prevHint), prevHint);
  assert.equal(
    resolvePlayerHintAfterResult(true, "Berhasil masuk!", prevHint),
    "Autentikasi berhasil. Memuat daftar karakter..."
  );
});
