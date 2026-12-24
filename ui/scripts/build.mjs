import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const defaultUiRoot = path.resolve(__dirname, "..");

export const CODE_EXTS = new Set([".html", ".css", ".js"]);
export const PAGE_ASSET_EXTS = new Set([
  ".png",
  ".jpg",
  ".jpeg",
  ".gif",
  ".svg",
  ".ico",
  ".webp",
  ".woff",
  ".woff2",
  ".ttf",
  ".otf",
  ".mp3",
  ".ogg",
  ".wav",
]);
export const ALL_REF_EXTS = new Set([...CODE_EXTS, ...PAGE_ASSET_EXTS]);
export const BRAND_CEF_EXTS = new Set([".png", ".jpg", ".jpeg", ".svg"]);
export const FONT_CEF_EXTS = new Set([".woff", ".woff2"]);

function toPosix(p) {
  return p.replace(/\\/g, "/");
}

function walkFiles(dir, out = []) {
  if (!fs.existsSync(dir)) return out;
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
 * Menghapus komentar dengan tetap mempertahankan jumlah baris agar nomor baris peringatan akurat.
 */
function stripCommentsPreserveLines(text, ext) {
  const blankLines = (m) => m.replace(/[^\n]/g, " ");
  if (ext === ".html") {
    return text.replace(/<!--[\s\S]*?-->/g, blankLines);
  }
  if (ext === ".css") {
    return text.replace(/\/\*[\s\S]*?\*\//g, blankLines);
  }
  if (ext === ".js") {
    // Hapus block comment dan line comment tanpa merusak literal string (mis. "https://...")
    let out = "";
    let i = 0;
    let quote = null;
    while (i < text.length) {
      const ch = text[i];
      const next = text[i + 1];
      if (quote) {
        out += ch;
        if (ch === "\\" && i + 1 < text.length) {
          out += next;
          i += 2;
          continue;
        }
        if (ch === quote) quote = null;
        i += 1;
        continue;
      }
      if (ch === "'" || ch === '"' || ch === "`") {
        quote = ch;
        out += ch;
        i += 1;
        continue;
      }
      if (ch === "/" && next === "*") {
        const end = text.indexOf("*/", i + 2);
        const stop = end === -1 ? text.length : end + 2;
        out += blankLines(text.slice(i, stop));
        i = stop;
        continue;
      }
      if (ch === "/" && next === "/") {
        const nl = text.indexOf("\n", i + 2);
        const stop = nl === -1 ? text.length : nl;
        out += " ".repeat(stop - i);
        i = stop;
        continue;
      }
      out += ch;
      i += 1;
    }
    return out;
  }
  return text;
}

function normalizeRelativeRef(fromRel, rawRef, resolveFromPageRoot = false) {
  if (!rawRef) return null;
  const trimmed = rawRef.trim();
  if (!trimmed || /^(?:https?:|data:|mailto:|javascript:|#|blob:)/i.test(trimmed)) return null;
  if (trimmed.includes("${")) return null;
  const cleanRef = trimmed.split(/[?#]/)[0].trim();
  if (!cleanRef || cleanRef.startsWith("/")) return null;

  const ext = path.extname(cleanRef).toLowerCase();
  if (!ALL_REF_EXTS.has(ext)) return null;

  let baseDir = path.posix.dirname(fromRel);
  if (resolveFromPageRoot && !cleanRef.startsWith(".")) {
    const pageMatch = fromRel.match(/^(pages\/[^/]+)\//);
    if (pageMatch) {
      baseDir = pageMatch[1];
    }
  }
  const resolved = path.posix.normalize(path.posix.join(baseDir, cleanRef));
  if (resolved.startsWith("..")) return null;
  return resolved;
}

/**
 * Memindai satu file HTML/CSS/JS untuk mengumpulkan referensi wajib dan grup fallback @font-face.
 */
function scanFileReferences(rel, rawText) {
  const ext = path.extname(rel).toLowerCase();
  const cleanText = stripCommentsPreserveLines(rawText, ext);
  const required = [];
  const fallbackGroups = [];

  if (ext === ".html") {
    const attrRegex = /\b(?:src|href)\s*=\s*["']([^"']+)["']/gi;
    let m;
    while ((m = attrRegex.exec(cleanText)) !== null) {
      const resolved = normalizeRelativeRef(rel, m[1]);
      if (resolved) required.push(resolved);
    }
    const srcsetRegex = /\bsrcset\s*=\s*["']([^"']+)["']/gi;
    while ((m = srcsetRegex.exec(cleanText)) !== null) {
      for (const candidate of m[1].split(",")) {
        const urlPart = candidate.trim().split(/\s+/)[0];
        const resolved = normalizeRelativeRef(rel, urlPart);
        if (resolved) required.push(resolved);
      }
    }
    const inlineUrlRegex = /url\(\s*["']?([^"')]+?)["']?\s*\)/gi;
    while ((m = inlineUrlRegex.exec(cleanText)) !== null) {
      const resolved = normalizeRelativeRef(rel, m[1]);
      if (resolved) required.push(resolved);
    }
  } else if (ext === ".css") {
    // Pisahkan blok @font-face agar daftar fallback src: url(a.woff2), url(a.ttf) divalidasi sebagai OR-group
    const nonFontFaceCss = cleanText.replace(/@font-face\s*\{([^}]*)\}/gi, (_, body) => {
      const srcDeclRegex = /\bsrc\s*:([^;]+)/gi;
      let sm;
      while ((sm = srcDeclRegex.exec(body)) !== null) {
        const group = [];
        const uRegex = /url\(\s*["']?([^"')]+?)["']?\s*\)/gi;
        let um;
        while ((um = uRegex.exec(sm[1])) !== null) {
          const resolved = normalizeRelativeRef(rel, um[1]);
          if (resolved) group.push(resolved);
        }
        if (group.length > 0) fallbackGroups.push(group);
      }
      return "";
    });

    const urlRegex = /url\(\s*["']?([^"')]+?)["']?\s*\)/gi;
    let m;
    while ((m = urlRegex.exec(nonFontFaceCss)) !== null) {
      const resolved = normalizeRelativeRef(rel, m[1]);
      if (resolved) required.push(resolved);
    }
    const importRegex = /@import\s+(?:url\(\s*)?["']([^"']+)["']\s*\)?/gi;
    while ((m = importRegex.exec(nonFontFaceCss)) !== null) {
      const resolved = normalizeRelativeRef(rel, m[1]);
      if (resolved) required.push(resolved);
    }
  } else if (ext === ".js") {
    const importRegex = /\b(?:import|export)\s+(?:[^'"]*?\s+from\s+)?["']([^"']+)["']/gi;
    let m;
    while ((m = importRegex.exec(cleanText)) !== null) {
      const resolved = normalizeRelativeRef(rel, m[1]);
      if (resolved) required.push(resolved);
    }
    const strAssetRegex =
      /["']((?:\.\.?\/|[\w-]+\/)*[\w.-]+\.(?:png|jpe?g|gif|svg|ico|webp|woff2?|ttf|otf|mp3|ogg|wav)(?:[?#][^"']*)?)["']/gi;
    while ((m = strAssetRegex.exec(cleanText)) !== null) {
      const resolved = normalizeRelativeRef(rel, m[1], true);
      if (resolved) required.push(resolved);
    }
  }

  return { required, fallbackGroups };
}

/**
 * Mendeteksi referensi aset dinamis di file JS (template string `${...}` atau penggabungan string `+`)
 * agar build menampilkan peringatan eksplisit, bukan diam-diam melewatkannya.
 */
export function detectDynamicAssetRefs(rel, rawText) {
  const warnings = [];
  if (path.extname(rel).toLowerCase() !== ".js") return warnings;

  const cleanText = stripCommentsPreserveLines(rawText, ".js");
  const assetHintRegex =
    /(?:\.(?:png|jpe?g|gif|svg|ico|webp|woff2?|ttf|otf|mp3|ogg|wav)\b|(?:^|[/"'`(\s])(?:images|img|assets|fonts)\/)/i;

  const lineAt = (idx) => cleanText.slice(0, idx).split("\n").length;

  // 1. Template literal dengan interpolasi ${...} yang memuat folder/ekstensi aset
  const tplRegex = /`([^`]*\$\{[^`]+)`/g;
  let m;
  while ((m = tplRegex.exec(cleanText)) !== null) {
    const body = m[1];
    if (assetHintRegex.test(body)) {
      warnings.push({
        file: rel,
        line: lineAt(m.index),
        kind: "template-literal",
        snippet: `\`${body.trim().slice(0, 80)}\``,
      });
    }
  }

  // 2. Penggabungan string (+) dengan folder/ekstensi aset
  const concatLeftRegex =
    /["']([^"'\n]*(?:(?:images|img|assets|fonts)\/|\.(?:png|jpe?g|gif|svg|ico|webp|woff2?|ttf|otf|mp3|ogg|wav)))["']\s*\+/gi;
  while ((m = concatLeftRegex.exec(cleanText)) !== null) {
    warnings.push({
      file: rel,
      line: lineAt(m.index),
      kind: "string-concat",
      snippet: m[0].trim().slice(0, 80),
    });
  }

  const concatRightRegex =
    /\+\s*["']([^"'\n]*\.(?:png|jpe?g|gif|svg|ico|webp|woff2?|ttf|otf|mp3|ogg|wav))["']/gi;
  while ((m = concatRightRegex.exec(cleanText)) !== null) {
    warnings.push({
      file: rel,
      line: lineAt(m.index),
      kind: "string-concat",
      snippet: m[0].trim().slice(0, 80),
    });
  }

  return warnings;
}

export function loadKeepConfig(keepListPath) {
  if (!keepListPath || !fs.existsSync(keepListPath)) {
    return { keep: new Set(), ignoreMissingVendorRefs: new Set() };
  }
  const parsed = JSON.parse(fs.readFileSync(keepListPath, "utf8"));
  const keep = new Set((parsed.keep || []).map((p) => path.posix.normalize(toPosix(String(p)))));
  const ignoreMissingVendorRefs = new Set(
    (parsed.ignoreMissingVendorRefs || []).map((p) => path.posix.normalize(toPosix(String(p))))
  );
  return { keep, ignoreMissingVendorRefs };
}

export function collectProjectReferences(srcDir, allFiles) {
  const referencedAssets = new Set();
  const perFileRefs = [];
  const dynamicWarnings = [];

  for (const fullPath of allFiles) {
    const rel = toPosix(path.relative(srcDir, fullPath));
    if (rel === "assets/source" || rel.startsWith("assets/source/")) continue;
    if (rel === "styleguide.html" || rel.endsWith("/styleguide.html")) continue;

    const ext = path.extname(rel).toLowerCase();
    if (!CODE_EXTS.has(ext)) continue;

    const rawText = fs.readFileSync(fullPath, "utf8");
    const { required, fallbackGroups } = scanFileReferences(rel, rawText);
    perFileRefs.push({ rel, required, fallbackGroups });

    for (const r of required) {
      if (PAGE_ASSET_EXTS.has(path.extname(r).toLowerCase())) {
        referencedAssets.add(r);
      }
    }
    for (const grp of fallbackGroups) {
      for (const r of grp) {
        if (PAGE_ASSET_EXTS.has(path.extname(r).toLowerCase())) {
          referencedAssets.add(r);
        }
      }
    }

    if (ext === ".js") {
      dynamicWarnings.push(...detectDynamicAssetRefs(rel, rawText));
    }
  }

  return { referencedAssets, perFileRefs, dynamicWarnings };
}

export function shouldIncludeForCef(rel, referencedAssets, keepSet) {
  if (rel === "assets/source" || rel.startsWith("assets/source/")) return false;
  if (rel === "styleguide.html" || rel.endsWith("/styleguide.html")) return false;

  const ext = path.extname(rel).toLowerCase();
  // WebP hanya untuk launcher & styleguide; omp-cef v1.4.1 tidak mengemas .webp ke .pak
  if (ext === ".webp" || ext === ".md" || ext === ".txt") return false;

  if (keepSet.has(rel)) return true;
  if (CODE_EXTS.has(ext)) return true;
  if (rel.startsWith("assets/fonts/")) return FONT_CEF_EXTS.has(ext);
  if (rel.startsWith("assets/brand/")) return BRAND_CEF_EXTS.has(ext);

  if (rel.startsWith("pages/") && PAGE_ASSET_EXTS.has(ext)) {
    return referencedAssets.has(rel);
  }

  return false;
}

/**
 * Pemeriksaan sebaliknya: setiap path yang dirujuk HTML/CSS/JS serta daftar keep
 * wajib benar-benar ada di direktori hasil build; jika ada yang hilang, build GAGAL.
 */
export function verifyBuildOutputs(outDir, perFileRefs, keepSet, ignoreMissingVendorRefs = new Set()) {
  const missing = [];

  for (const keepRel of keepSet) {
    if (!fs.existsSync(path.join(outDir, keepRel))) {
      missing.push({
        source: "ui/assets-keep.json",
        target: keepRel,
        reason: "Entri keep tidak ditemukan di hasil build",
      });
    }
  }

  for (const { rel, required, fallbackGroups } of perFileRefs) {
    for (const target of required) {
      if (ignoreMissingVendorRefs.has(target)) continue;
      if (!fs.existsSync(path.join(outDir, target))) {
        missing.push({
          source: rel,
          target,
          reason: "Path dirujuk tetapi tidak ada di hasil build",
        });
      }
    }

    for (const grp of fallbackGroups) {
      const anyPresent = grp.some((target) => fs.existsSync(path.join(outDir, target)));
      const allIgnored = grp.every((target) => ignoreMissingVendorRefs.has(target));
      if (!anyPresent && !allIgnored) {
        missing.push({
          source: rel,
          target: grp.join(" | "),
          reason: "Seluruh fallback @font-face tidak ditemukan di hasil build",
        });
      }
    }
  }

  return missing;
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

export function buildUi({
  srcDir = path.join(defaultUiRoot, "src"),
  distDir = path.join(defaultUiRoot, "dist"),
  serverCefRoot = path.resolve(defaultUiRoot, "..", "server", "scriptfiles", "cef"),
  serverResourceDir = path.join(serverCefRoot, "rp_ui"),
  keepListPath = path.join(defaultUiRoot, "assets-keep.json"),
  cleanPakCache = true,
  silent = false,
} = {}) {
  const { keep, ignoreMissingVendorRefs } = loadKeepConfig(keepListPath);
  const allSrcFiles = walkFiles(srcDir);
  const srcRelSet = new Set(allSrcFiles.map((f) => toPosix(path.relative(srcDir, f))));

  // Pastikan setiap entri assets-keep.json benar-benar ada di srcDir
  const missingKeepInSrc = [...keep].filter((rel) => !srcRelSet.has(rel));
  if (missingKeepInSrc.length > 0) {
    throw new Error(
      `[UI BUILD] GAGAL: Entri ui/assets-keep.json tidak ditemukan di sumber:\n  - ${missingKeepInSrc.join("\n  - ")}`
    );
  }

  const { referencedAssets, perFileRefs, dynamicWarnings } = collectProjectReferences(srcDir, allSrcFiles);

  if (!silent && dynamicWarnings.length > 0) {
    for (const w of dynamicWarnings) {
      console.warn(
        `[UI BUILD][WARN] Referensi aset dinamis (${w.kind}) di ${w.file}:${w.line} -> ${w.snippet} (pastikan aset tercakup di ui/assets-keep.json)`
      );
    }
  }

  const selected = [];
  let skippedCount = 0;

  for (const fullPath of allSrcFiles) {
    const rel = toPosix(path.relative(srcDir, fullPath));
    if (shouldIncludeForCef(rel, referencedAssets, keep)) {
      selected.push({ fullPath, rel });
    } else {
      skippedCount += 1;
    }
  }

  // The installed omp-cef packer only includes approved extensions. Embed
  // VP9 bytes in lazy ES modules so media never blocks initial UI readiness.
  const videos = fs.existsSync(keepListPath || "")
    ? JSON.parse(fs.readFileSync(keepListPath, "utf8")).loadingVideo || [] : [];
  const modules = videos.map(name => {
    if (!/^[a-z0-9]+$/.test(name)) throw new Error("Invalid video name");
    const rel = "pages/loading/assets/" + name + ".webm";
    const bytes = fs.readFileSync(path.join(srcDir, rel));
    if (bytes.readUInt32BE() !== 0x1a45dfa3 || !bytes.includes("V_VP9")) {
      throw new Error("Expected VP9 WebM: " + rel);
    }
    if (Math.ceil(bytes.length / 3) * 4 + 32 > 20 * 1024 * 1024) {
      throw new Error("Video module exceeds omp-cef 20 MiB limit: " + rel);
    }
    return [rel + ".js", 'export default "' + bytes.toString("base64") + '";\n'];
  });
  const targetDirs = [distDir, serverResourceDir].filter(Boolean);
  for (const dir of targetDirs) {
    copyFilteredClean(selected, dir);
    for (const [rel, data] of modules) {
      const target = path.join(dir, rel);
      fs.mkdirSync(path.dirname(target), { recursive: true });
      fs.writeFileSync(target, data);
    }
    const missing = verifyBuildOutputs(dir, perFileRefs, keep, ignoreMissingVendorRefs);
    if (missing.length > 0) {
      const details = missing.map((m) => `  - ${m.source} -> ${m.target} (${m.reason})`).join("\n");
      throw new Error(`[UI BUILD] GAGAL verifikasi referensi di ${dir}:\n${details}`);
    }
  }

  if (cleanPakCache && serverCefRoot) {
    for (const cacheFile of ["rp_ui.pak", "rp_ui.pak.manifest"]) {
      fs.rmSync(path.join(serverCefRoot, cacheFile), { force: true });
    }
  }

  if (!silent) {
    console.log(
      `[UI BUILD] Menyalin ${selected.length + modules.length} file terpakai (${skippedCount} file sumber/tak terpakai/WebP dilewati, ${keep.size} keep eksplisit) ke:`
    );
    for (const dir of targetDirs) {
      console.log(`  - ${dir}`);
    }
    console.log(`[UI BUILD] Verifikasi referensi balik: LULUS (0 path hilang, ${dynamicWarnings.length} peringatan dinamis).`);
    if (cleanPakCache && serverCefRoot) {
      console.log(`[UI BUILD] Cache lama rp_ui.pak & rp_ui.pak.manifest dibersihkan (akan di-pack ulang saat server start).`);
    }
  }

  return {
    selectedCount: selected.length + modules.length,
    selectedFiles: selected.map((s) => s.rel).concat(modules.map(([rel]) => rel)),
    skippedCount,
    warnings: dynamicWarnings,
  };
}

// Jalankan langsung bila dipanggil lewat CLI (`node ui/scripts/build.mjs`)
const isCliEntry =
  process.argv[1] && path.resolve(process.argv[1]) === path.resolve(fileURLToPath(import.meta.url));
if (isCliEntry) {
  try {
    buildUi();
  } catch (err) {
    console.error(err.message || err);
    process.exit(1);
  }
}
