// Skrip sinkronisasi token tema satu arah: ui/src/shared/theme.css -> launcher/frontend/theme.css
// Dipanggil saat Langkah 5 (penerapan tema ke launcher) agar launcher tidak menduplikasi token secara manual.
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(__dirname, "..", "..");
const srcTheme = path.join(repoRoot, "ui", "src", "shared", "theme.css");
const dstLauncherTheme = path.join(repoRoot, "launcher", "frontend", "theme.css");

const header =
  "/* GENERATED FILE — JANGAN EDIT MANUAL.\n" +
  " * Sumber tunggal: ui/src/shared/theme.css\n" +
  " * Sinkronkan via: node ui/scripts/sync-tokens.mjs\n" +
  " */\n\n";

const content = fs.readFileSync(srcTheme, "utf8");
fs.writeFileSync(dstLauncherTheme, header + content, "utf8");
console.log(`[TOKENS SYNC] Tersinkronisasi: ${srcTheme} -> ${dstLauncherTheme}`);
