import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const uiRoot = path.resolve(__dirname, "..");
const srcDir = path.join(uiRoot, "src");
const distDir = path.join(uiRoot, "dist");
const serverCefRoot = path.resolve(uiRoot, "..", "server", "scriptfiles", "cef");
const serverResourceDir = path.join(serverCefRoot, "rp_ui");

// Kecualikan aset mentah source & halaman referensi styleguide dari bundle produksi (rp_ui.pak)
function shouldInclude(srcPath) {
  const rel = path.relative(srcDir, srcPath).replace(/\\/g, "/");
  if (!rel) return true;
  if (rel === "assets/source" || rel.startsWith("assets/source/")) return false;
  if (rel === "styleguide.html" || rel.endsWith("/styleguide.html")) return false;
  return true;
}

function copyDirClean(from, to) {
  fs.rmSync(to, { recursive: true, force: true });
  fs.mkdirSync(to, { recursive: true });
  fs.cpSync(from, to, { recursive: true, filter: shouldInclude });
}

copyDirClean(srcDir, distDir);
copyDirClean(srcDir, serverResourceDir);

// Hapus cache .pak lama agar omp-cef selalu mengenkripsi ulang memakai master_resource_key aktif
for (const cacheFile of ["rp_ui.pak", "rp_ui.pak.manifest"]) {
  fs.rmSync(path.join(serverCefRoot, cacheFile), { force: true });
}

console.log(`[UI BUILD] Selesai menyalin Vanilla ES Modules (mengecualikan assets/source/ & styleguide.html) ke:`);
console.log(`  - ${distDir}`);
console.log(`  - ${serverResourceDir}`);
console.log(`[UI BUILD] Cache lama rp_ui.pak & rp_ui.pak.manifest dibersihkan (akan di-pack ulang saat server start).`);
