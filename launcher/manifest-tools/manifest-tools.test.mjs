import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import { generateManifest, isAllowedClientPath, sha256File } from "./generate-manifest.mjs";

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
