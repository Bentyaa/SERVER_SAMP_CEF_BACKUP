import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const uiRoot = path.resolve(__dirname, "..");
const srcDir = path.join(uiRoot, "src");
const distDir = path.join(uiRoot, "dist");
const serverCefRoot = path.resolve(uiRoot, "..", "server", "scriptfiles", "cef");
const serverResourceDir = path.join(serverCefRoot, "rp_ui");

const CODE_EXTS = new Set([".html", ".css", ".js"]);
const PAGE_ASSET_EXTS = new Set([
  ".png",
  ".jpg",
  ".jpeg",
  ".gif",
  ".svg",
  ".ico",
  ".woff",
  ".woff2",
  ".ttf",
  ".otf",
]);
const BRAND_CEF_EXTS = new Set([".png", ".jpg", ".jpeg", ".svg"]);
const FONT_CEF_EXTS = new Set([".woff", ".woff2"]);

function walkFiles(dir, out = []) {
  for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) {
      walkFiles(full, out);
    } else if (entry.isFile()) {
      out.push(full);
    }
  }
  return out;
}

/**
 * Memindai seluruh HTML/CSS/JS di ui/src/ untuk mengumpulkan aset halaman yang
 * benar-benar dirujuk, sehingga aset berlebih di ui/src/ tidak ikut membebani rp_ui.pak
 * tanpa perlu menghapus file sumber dari repositori.
 */
function collectReferencedAssets(allFiles) {
  const referenced = new Set();
  const assetRefRegex =
    /(?:url\(\s*["']?([^"')]+?)["']?\s*\)|(?:src|href)\s*=\s*["']([^"']+)["']|["']((?:\.\.?\/|[\w-]+\/)*[\w.-]+\.(?:png|jpe?g|gif|svg|ico|woff2?|ttf|otf))["'])/gi;

  for (const fullPath of allFiles) {
    const rel = path.relative(srcDir, fullPath).replace(/\\/g, "/");
    if (rel.startsWith("assets/source/")) continue;
    if (rel === "styleguide.html" || rel.endsWith("/styleguide.html")) continue;

    const ext = path.extname(rel).toLowerCase();
    if (!CODE_EXTS.has(ext)) continue;

    const text = fs.readFileSync(fullPath, "utf8");
    const fileDir = path.posix.dirname(rel);
    assetRefRegex.lastIndex = 0;

    let match;
    while ((match = assetRefRegex.exec(text)) !== null) {
      const rawRef = (match[1] || match[2] || match[3] || "").trim();
      if (!rawRef || /^(?:https?:|data:|mailto:|#)/i.test(rawRef)) continue;
      const cleanRef = rawRef.split(/[?#]/)[0];
      const refExt = path.extname(cleanRef).toLowerCase();
      if (!PAGE_ASSET_EXTS.has(refExt)) continue;

      const resolved = path.posix.normalize(path.posix.join(fileDir, cleanRef));
      if (!resolved.startsWith("..")) {
        referenced.add(resolved);
      }
    }
  }
  return referenced;
}

function shouldIncludeForCef(rel, referencedAssets) {
  if (rel === "assets/source" || rel.startsWith("assets/source/")) return false;
  if (rel === "styleguide.html" || rel.endsWith("/styleguide.html")) return false;

  const ext = path.extname(rel).toLowerCase();
  // WebP hanya dipakai oleh launcher & styleguide; omp-cef v1.4.1 tidak mengemas .webp ke .pak
  if (ext === ".webp" || ext === ".md" || ext === ".txt") return false;

  // Kode runtime (HTML/CSS/JS) selalu disertakan
  if (CODE_EXTS.has(ext)) return true;

  // Font & aset brand siap-CEF selalu disertakan untuk rp_ui.pak
  if (rel.startsWith("assets/fonts/")) return FONT_CEF_EXTS.has(ext);
  if (rel.startsWith("assets/brand/")) return BRAND_CEF_EXTS.has(ext);

  // Aset media di bawah pages/ hanya disertakan jika benar-benar dirujuk oleh HTML/CSS/JS
  if (rel.startsWith("pages/") && PAGE_ASSET_EXTS.has(ext)) {
    return referencedAssets.has(rel);
  }

  return false;
}

function copyFilteredClean(selectedFiles, toDir) {
  fs.rmSync(toDir, { recursive: true, force: true });
  fs.mkdirSync(toDir, { recursive: true });
  for (const { fullPath, rel } of selectedFiles) {
    const dst = path.join(toDir, rel);
    fs.mkdirSync(path.dirname(dst), { recursive: true });
    fs.copyFileSync(fullPath, dst);
  }
}

const allSrcFiles = walkFiles(srcDir);
const referencedAssets = collectReferencedAssets(allSrcFiles);
const selected = [];
let skippedCount = 0;

for (const fullPath of allSrcFiles) {
  const rel = path.relative(srcDir, fullPath).replace(/\\/g, "/");
  if (shouldIncludeForCef(rel, referencedAssets)) {
    selected.push({ fullPath, rel });
  } else {
    skippedCount += 1;
  }
}

copyFilteredClean(selected, distDir);
copyFilteredClean(selected, serverResourceDir);

// Hapus cache .pak lama agar omp-cef selalu mengenkripsi ulang memakai master_resource_key aktif
for (const cacheFile of ["rp_ui.pak", "rp_ui.pak.manifest"]) {
  fs.rmSync(path.join(serverCefRoot, cacheFile), { force: true });
}

console.log(
  `[UI BUILD] Menyalin ${selected.length} file terpakai (${skippedCount} file sumber/tak terpakai/WebP dilewati) ke:`
);
console.log(`  - ${distDir}`);
console.log(`  - ${serverResourceDir}`);
console.log(`[UI BUILD] Cache lama rp_ui.pak & rp_ui.pak.manifest dibersihkan (akan di-pack ulang saat server start).`);
