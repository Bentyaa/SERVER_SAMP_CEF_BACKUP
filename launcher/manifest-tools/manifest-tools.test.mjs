import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import {
  DEFAULT_BASE_GAME,
  DEFAULT_LAUNCHER_UPDATE,
  generateManifest,
  isAllowedClientPath,
  sha256File,
} from "./generate-manifest.mjs";

test("isAllowedClientPath menerapkan whitelist ketat dan memblokir file GTA:SA / traversal", () => {
  assert.equal(isAllowedClientPath("dinput8.dll"), true);
  assert.equal(isAllowedClientPath("cef.asi"), true);
  assert.equal(isAllowedClientPath("cef/client.dll"), true);
  assert.equal(isAllowedClientPath("cef/locales/en-US.pak"), true);

  assert.equal(isAllowedClientPath("gta_sa.exe"), false);
  assert.equal(isAllowedClientPath("samp.exe"), false);
  assert.equal(isAllowedClientPath("models/gta3.img"), false);
  assert.equal(isAllowedClientPath("../evil.dll"), false);
  assert.equal(isAllowedClientPath("cef/../../windows/system32/a.dll"), false);
  assert.equal(isAllowedClientPath("C:/cef.asi"), false);
});

test("generateManifest menghitung SHA-256 benar dan menolak gta_sa.exe", () => {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "manifest-test-"));
  try {
    fs.mkdirSync(path.join(tmp, "cef"), { recursive: true });
    fs.writeFileSync(path.join(tmp, "cef.asi"), "dummy-asi-payload");
    fs.writeFileSync(path.join(tmp, "cef", "client.dll"), "dummy-client-dll");

    const m = generateManifest({
      inputDir: tmp,
      baseUrl: "http://127.0.0.1:8080/files",
      version: "1.4.1",
    });

    assert.equal(m.schema_version, 1);
    assert.equal(m.version, "1.4.1");
    assert.equal(m.files.length, 2);
    assert.equal(m.files[0].path, "cef.asi");
    assert.equal(m.files[0].sha256, sha256File(path.join(tmp, "cef.asi")));

    // Tambahkan file terlarang -> harus gagal
    fs.writeFileSync(path.join(tmp, "gta_sa.exe"), "forbidden");
    assert.throws(() => generateManifest({ inputDir: tmp, baseUrl: "http://127.0.0.1:8080/files" }), /tidak diizinkan/i);
  } finally {
    fs.rmSync(tmp, { recursive: true, force: true });
  }
});

test("generateManifest menyertakan blok base_game dan launcher_update", () => {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "manifest-update-test-"));
  try {
    fs.mkdirSync(path.join(tmp, "cef"), { recursive: true });
    fs.writeFileSync(path.join(tmp, "cef.asi"), "dummy-asi-payload");

    const m = generateManifest({
      inputDir: tmp,
      baseUrl: "http://127.0.0.1:8080/files",
      version: "1.4.1",
    });

    // Paket GTA dasar (Mode B) tertanam di manifest.
    assert.equal(m.base_game.filename, "KotaImpian_GTA_Base.zip");
    assert.equal(m.base_game.size_bytes, 1241969325);
    assert.equal(
      m.base_game.sha256,
      "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61",
    );
    assert.equal(m.base_game.url, DEFAULT_BASE_GAME.url);

    // Metadata self-update Launcher.
    assert.equal(m.launcher_update.version, DEFAULT_LAUNCHER_UPDATE.version);
    assert.equal(m.launcher_update.url, DEFAULT_LAUNCHER_UPDATE.url);
    assert.equal(m.launcher_update.size_bytes, 7551994);
    assert.equal(m.launcher_update.sha256, "56e81a9900a1e467f3cd8cf61dcf2e6c0ae6a0c00218f8c7053b11e025301e59");
  } finally {
    fs.rmSync(tmp, { recursive: true, force: true });
  }
});

test("blok launcher_update dapat dikustomisasi (endpoint R2 / Pages / MediaFire)", () => {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "manifest-update-custom-"));
  try {
    fs.mkdirSync(path.join(tmp, "cef"), { recursive: true });
    fs.writeFileSync(path.join(tmp, "cef.asi"), "dummy-asi-payload");

    const m = generateManifest({
      inputDir: tmp,
      baseUrl: "http://127.0.0.1:8080/files",
      version: "1.4.1",
      launcherUpdate: {
        version: "0.2.0",
        url: "https://cdn.example.net/launcher/Kota_Impian_RP_Launcher_setup.exe",
        size_bytes: 12345678,
        sha256: "b".repeat(64),
      },
    });

    assert.equal(m.launcher_update.version, "0.2.0");
    assert.equal(m.launcher_update.url, "https://cdn.example.net/launcher/Kota_Impian_RP_Launcher_setup.exe");
    assert.equal(m.launcher_update.size_bytes, 12345678);
    assert.equal(m.launcher_update.sha256, "b".repeat(64));
  } finally {
    fs.rmSync(tmp, { recursive: true, force: true });
  }
});
