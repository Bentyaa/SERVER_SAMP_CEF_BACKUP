// Skrip sinkronisasi tema satu arah: ui/src/{shared,assets} -> launcher/frontend/{shared,assets}
// Menjaga design tokens, komponen, font lokal OFL, dan aset brand agar launcher tidak menduplikasi manual.
// Jalankan pada Langkah 5: node ui/scripts/sync-tokens.mjs
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(__dirname, "..", "..");
const uiSrc = path.join(repoRoot, "ui", "src");
const launcherFe = path.join(repoRoot, "launcher", "frontend");

const GENERATED_CSS_HEADER =
  "/* GENERATED FILE — JANGAN EDIT MANUAL.\n" +
  " * Sumber tunggal: ui/src/shared/\n" +
  " * Sinkronkan via: node ui/scripts/sync-tokens.mjs\n" +
  " */\n\n";

function copyTextWithHeader(srcFile, dstFile, header) {
  if (!fs.existsSync(srcFile)) return false;
  fs.mkdirSync(path.dirname(dstFile), { recursive: true });
  fs.writeFileSync(dstFile, header + fs.readFileSync(srcFile, "utf8"), "utf8");
  return true;
}

function copyFileDirect(srcFile, dstFile) {
  if (!fs.existsSync(srcFile)) return false;
  fs.mkdirSync(path.dirname(dstFile), { recursive: true });
  fs.copyFileSync(srcFile, dstFile);
  return true;
}

function copyDirClean(srcDir, dstDir) {
  if (!fs.existsSync(srcDir)) return 0;
  fs.rmSync(dstDir, { recursive: true, force: true });
  fs.mkdirSync(dstDir, { recursive: true });
  let count = 0;
  for (const entry of fs.readdirSync(srcDir, { withFileTypes: true })) {
    if (entry.isFile()) {
      fs.copyFileSync(path.join(srcDir, entry.name), path.join(dstDir, entry.name));
      count += 1;
    }
  }
  return count;
}

const synced = [];

// 1. Shared CSS & helper JS (menjaga struktur relatif ../assets/ tetap identik!)
for (const cssFile of ["theme.css", "components.css"]) {
  if (copyTextWithHeader(
    path.join(uiSrc, "shared", cssFile),
    path.join(launcherFe, "shared", cssFile),
    GENERATED_CSS_HEADER
  )) {
    synced.push(`shared/${cssFile}`);
  }
}
if (copyFileDirect(
  path.join(uiSrc, "shared", "glass-tilt.js"),
  path.join(launcherFe, "shared", "glass-tilt.js")
)) {
  synced.push("shared/glass-tilt.js");
}

// 2. Font lokal OFL (ui/src/assets/fonts/ -> launcher/frontend/assets/fonts/)
const fontCount = copyDirClean(
  path.join(uiSrc, "assets", "fonts"),
  path.join(launcherFe, "assets", "fonts")
);
synced.push(`assets/fonts/ (${fontCount} file)`);

// 3. Aset brand teroptimasi (ui/src/assets/brand/ -> launcher/frontend/assets/brand/, TANPA assets/source/)
const brandCount = copyDirClean(
  path.join(uiSrc, "assets", "brand"),
  path.join(launcherFe, "assets", "brand")
);
synced.push(`assets/brand/ (${brandCount} file)`);

console.log(`[THEME SYNC] Sinkronisasi satu arah selesai ke ${launcherFe}:`);
for (const item of synced) {
  console.log(`  - ${item}`);
}
