// =============================================================================
// Generator manifest auto-updater untuk runtime CEF (omp-cef custom).
// Menghasilkan manifest JSON berisi path, url, size, dan SHA-256 terverifikasi.
// =============================================================================
import crypto from "node:crypto";
import fs from "node:fs";
import path from "node:path";

const GTA_ROOT = "D:\\gta\\GTA SAMP ORI";
const OUT_FILE = "D:\\SERVER_SAMP_CEF\\launcher\\sample-cdn\\manifest.json";

// Base URL repo Bent009/gta-clean-cef (branch main).
// NOTE: repo ini PRIVATE -> raw.githubusercontent.com hanya bisa diakses bila
// repo dibuat public atau memakai token/CDN. Ganti bila perlu.
const BASE_URL = "https://raw.githubusercontent.com/Bent009/gta-clean-cef/main";

/**
 * File runtime minimum yang wajib ada agar CEF (omp-cef) berfungsi.
 * `libcef.dll` (247 MB) sengaja TIDAK dimasukkan: terlalu besar untuk
 * unduhan tiap update, dan biasanya sudah ada dari paket GTA SA + CEF awal.
 */
const RUNTIME_FILES = [
    "cef.asi",
    "dinput8.dll",
    "cef/client.dll",
    "cef/renderer.exe",
    "cef/chrome_elf.dll",
    "cef/d3dcompiler_47.dll",
    "cef/icudtl.dat",
    "cef/resources.pak",
    "cef/v8_context_snapshot.bin",
    "cef/vk_swiftshader.dll",
    "cef/vk_swiftshader_icd.json",
    "cef/vulkan-1.dll",
    "cef/chrome_100_percent.pak",
    "cef/chrome_200_percent.pak",
];

function sha256File(filePath) {
    const hash = crypto.createHash("sha256");
    hash.update(fs.readFileSync(filePath));
    return hash.digest("hex");
}

const files = [];
const missing = [];

for (const rel of RUNTIME_FILES) {
    const full = path.join(GTA_ROOT, rel.replace(/\//g, "\\"));
    if (!fs.existsSync(full)) {
        missing.push(rel);
        continue;
    }
    const stat = fs.statSync(full);
    if (!stat.isFile() || stat.size <= 0) {
        missing.push(`${rel} (bukan file / kosong)`);
        continue;
    }
    files.push({
        path: rel,
        url: `${BASE_URL}/${rel}`,
        size: stat.size,
        sha256: sha256File(full),
    });
}

const manifest = {
    schema_version: 1,
    version: "1.4.1-kotaimpian",
    client_target: "0.3.DL-R1",
    generated_at: new Date().toISOString(),
    files,
};

fs.mkdirSync(path.dirname(OUT_FILE), { recursive: true });
fs.writeFileSync(OUT_FILE, JSON.stringify(manifest, null, 2) + "\n", "utf8");

console.log(`[MANIFEST] Ditulis: ${OUT_FILE}`);
console.log(`[MANIFEST] ${files.length} file, ${missing.length} hilang.`);
for (const f of files) {
    console.log(`  ${f.path.padEnd(34)} ${String(f.size).padStart(10)} B  ${f.sha256}`);
}
if (missing.length) {
    console.log("\n[MANIFEST] TIDAK DITEMUKAN (dilewati):");
    for (const m of missing) console.log("  - " + m);
}

// Verifikasi hash yang diminta user.
const EXPECTED = {
    "cef/client.dll": "EEBEEC4D3180AC63D2691763C2E31B638D9BDA469E82D171E9684677D9B7F7E5",
    "cef/renderer.exe": "A23769438413951C11B693FE07BA166F8B1FF6C14B5F11386609556A5DA2F778",
};
console.log("\n[MANIFEST] Verifikasi hash wajib:");
let ok = true;
for (const [p, exp] of Object.entries(EXPECTED)) {
    const entry = files.find((f) => f.path === p);
    // Perbandingan case-insensitive: SHA-256 hex di bawah ini dicetak lowercase,
    // sedangkan hash yang diberikan user ditulis uppercase.
    const match = Boolean(entry) && entry.sha256.toLowerCase() === exp.toLowerCase();
    if (!match) ok = false;
    console.log(`  ${p.padEnd(20)} ${match ? "MATCH" : "MISMATCH"}  ${entry ? entry.sha256 : "(tidak ada)"}`);
}
console.log(ok ? "\n[MANIFEST] SEMUA HASH WAJIB COCOK." : "\n[MANIFEST] ADA HASH YANG TIDAK COCOK!");
process.exit(ok ? 0 : 1);
