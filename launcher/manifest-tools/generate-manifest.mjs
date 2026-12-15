import crypto from "node:crypto";
import fs from "node:fs";
import path from "node:path";

const ALLOWED_ROOT_FILES = new Set(["dinput8.dll", "cef.asi"]);
const ALLOWED_PREFIXES = ["cef/"];
const FORBIDDEN_NAMES = new Set(["gta_sa.exe", "samp.exe", "samp.dll", "vorbisfile.dll", "eax.dll"]);

export function isAllowedClientPath(relPath) {
  if (!relPath || typeof relPath !== "string") return false;
  const normalized = relPath.replace(/\\/g, "/");
  if (normalized.startsWith("/") || normalized.includes(":")) return false;
  const parts = normalized.split("/");
  for (const part of parts) {
    if (!part || part === "." || part === "..") return false;
    if (/[<>:"|?*\x00-\x1f]/.test(part)) return false;
  }
  const lower = normalized.toLowerCase();
  if (FORBIDDEN_NAMES.has(path.posix.basename(lower))) return false;
  if (ALLOWED_ROOT_FILES.has(lower)) return true;
  return ALLOWED_PREFIXES.some((prefix) => lower.startsWith(prefix));
}

export function sha256File(filePath) {
  const hash = crypto.createHash("sha256");
  hash.update(fs.readFileSync(filePath));
  return hash.digest("hex");
}

function walkFiles(dir, baseDir = dir, acc = []) {
  for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) {
      walkFiles(full, baseDir, acc);
    } else if (entry.isFile()) {
      const rel = path.relative(baseDir, full).replace(/\\/g, "/");
      acc.push({ full, rel });
    }
  }
  return acc;
}

/**
 * Metadata paket GTA dasar (Mode B) — nilai bawaan yang tertanam di biner Launcher.
 * Bisa ditimpa lewat argumen `--base-game-url`, `--base-game-size`, `--base-game-sha256`.
 */
export const DEFAULT_BASE_GAME = {
  filename: "KotaImpian_GTA_Base.zip",
  url: "https://www.mediafire.com/file/ztf8atb7sammadm/KotaImpian_GTA_Base.zip/file",
  size_bytes: 1241969325,
  sha256: "e6aa2f03095316d4bb49e971ac0af6bb97e3f1b7e532747b00568825b6e69f61",
};

/**
 * Metadata pembaruan Launcher (self-update) — blok `launcher_update`.
 *
 * Sengaja TIDAK bergantung pada akun GitHub `Bent009` yang sedang ditinjau:
 * sumber installer memakai halaman MediaFire dan dapat ditimpa penuh lewat
 * argumen `--launcher-update-url` / `--launcher-update-version`.
 */
export const DEFAULT_LAUNCHER_UPDATE = {
  version: "0.1.0",
  url: "https://www.mediafire.com/file/ID_INSTALLER/Kota_Impian_RP_Launcher_setup.exe/file",
  size_bytes: 0,
  sha256: "",
};

export function generateManifest({
  inputDir,
  baseUrl,
  version = "1.0.0",
  clientTarget = "0.3.DL-R1",
  baseGame = DEFAULT_BASE_GAME,
  launcherUpdate = DEFAULT_LAUNCHER_UPDATE,
}) {
  const cleanBase = baseUrl.replace(/\/+$/, "");
  const allFiles = walkFiles(inputDir).sort((a, b) => a.rel.localeCompare(b.rel));
  const files = [];

  for (const item of allFiles) {
    if (!isAllowedClientPath(item.rel)) {
      throw new Error(`File tidak diizinkan dalam manifest klien (pelanggaran whitelist/hak cipta): ${item.rel}`);
    }
    const stat = fs.statSync(item.full);
    if (stat.size <= 0) {
      throw new Error(`File kosong tidak diizinkan dalam manifest: ${item.rel}`);
    }
    files.push({
      path: item.rel,
      url: `${cleanBase}/${item.rel}`,
      size: stat.size,
      sha256: sha256File(item.full),
    });
  }

  return {
    schema_version: 1,
    version,
    client_target: clientTarget,
    generated_at: new Date().toISOString(),
    base_game: { ...baseGame },
    launcher_update: { ...launcherUpdate },
    files,
  };
}

// CLI entrypoint
if (import.meta.url === `file://${process.argv[1]?.replace(/\\/g, "/")}` || process.argv[1]?.endsWith("generate-manifest.mjs")) {
  const args = process.argv.slice(2);
  const getArg = (flag, fallback) => {
    const idx = args.indexOf(flag);
    return idx >= 0 && args[idx + 1] ? args[idx + 1] : fallback;
  };

  const inputDir = getArg("--input", "");
  const outFile = getArg("--output", "manifest.json");
  const baseUrl = getArg("--base-url", "http://127.0.0.1:8080/files");
  const version = getArg("--version", "1.0.0");

  const baseGame = {
    ...DEFAULT_BASE_GAME,
    filename: getArg("--base-game-filename", DEFAULT_BASE_GAME.filename),
    url: getArg("--base-game-url", DEFAULT_BASE_GAME.url),
    size_bytes: Number(getArg("--base-game-size", String(DEFAULT_BASE_GAME.size_bytes))) || 0,
    sha256: getArg("--base-game-sha256", DEFAULT_BASE_GAME.sha256),
  };

  const launcherUpdate = {
    ...DEFAULT_LAUNCHER_UPDATE,
    version: getArg("--launcher-update-version", DEFAULT_LAUNCHER_UPDATE.version),
    url: getArg("--launcher-update-url", DEFAULT_LAUNCHER_UPDATE.url),
    size_bytes: Number(getArg("--launcher-update-size", "0")) || 0,
    sha256: getArg("--launcher-update-sha256", ""),
  };

  if (!inputDir) {
    console.error("Penggunaan: node generate-manifest.mjs --input <folder_staging_klien> --output <manifest.json> --base-url <http://.../files> [--version 1.0.0] [--launcher-update-url <url>]");
    process.exit(1);
  }

  const manifest = generateManifest({ inputDir, baseUrl, version, baseGame, launcherUpdate });
  fs.mkdirSync(path.dirname(path.resolve(outFile)), { recursive: true });
  fs.writeFileSync(outFile, JSON.stringify(manifest, null, 2) + "\n", "utf8");
  console.log(`[MANIFEST] Berhasil membuat ${outFile} (${manifest.files.length} file, versi ${manifest.version}).`);
}
