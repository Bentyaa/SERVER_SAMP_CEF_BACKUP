// Run from launcher/. Only take runtime binaries from the explicitly selected distribution.
import { readFileSync, writeFileSync, copyFileSync, existsSync } from "node:fs";
import { join } from "node:path";
import { createHash } from "node:crypto";
import assert from "node:assert/strict";
const [mode, version, source] = process.argv.slice(2);
const read = p => JSON.parse(readFileSync(p, "utf8"));
const write = (p, data, indent = 2) => writeFileSync(p, JSON.stringify(data, null, indent) + "\n");
const digest = bytes => createHash("sha256").update(bytes).digest("hex");
const cdn = "sample-cdn/";
const manifest = read(cdn+"manifest.json");
const info = read(cdn+"launcher-update.json");
const setup = "EVOSTATE-Voice-1.8.0-Launcher-"+version+"-setup.exe";
assert.match(version,/^\d+\.\d+\.\d+$/);
if (mode === "bump") {
  const guard = "src-tauri/src/modpack_guard.rs";
  let rust = readFileSync(guard,"utf8");
  for (const f of manifest.files) {
    assert.match(f.path, /^(?:cef\/)?[\w.-]+$/);
    let path = join(source,f.path);
    if (!existsSync(path) && f.path === "dinput8.dll") path = join(source,"_kirp_backup/disabled_mods/dinput8.dll");
    const bytes = readFileSync(path);
    assert.ok(bytes.length);
    const hash = digest(bytes);
    if (["cef.asi","cef/client.dll","cef/renderer.exe"].includes(f.path)) {
      const old = f.sha256.toUpperCase();
      assert.ok(rust.includes(old), "Pin tidak cocok: "+f.path);
      rust = rust.replace(old, hash.toUpperCase());
    }
    Object.assign(f,{size:bytes.length,sha256:hash});
  }
  writeFileSync(guard,rust);
  manifest.generated_at = new Date().toISOString();
  write(cdn+"manifest.json",manifest);
  for (const p of ["package.json","package-lock.json","src-tauri/tauri.conf.json"]) {
    const data = read(p);
    data.version = version;
    if (data.packages) data.packages[""].version = version;
    write(p,data,p.startsWith("package")?4:2);
  }
  const cargo = "src-tauri/Cargo.toml";
  writeFileSync(cargo,readFileSync(cargo,"utf8").replace(/^version = "[^"]+"/m,'version = "'+version+'"'));
} else {
  assert.equal(mode,"package");
  assert.equal(read("src-tauri/tauri.conf.json").version,version);
  const file = "src-tauri/target/release/bundle/nsis/EVOSTATE Roleplay Launcher_"+version+"_x64-setup.exe";
  for (const ext of ["",".sig"]) copyFileSync(file+ext,"release/"+setup+ext);
  const bytes = readFileSync(file);
  info.launcher_update = manifest.launcher_update = {version,url:"https://launcher-update.bentyaa.workers.dev/download/"+setup,size_bytes:bytes.length,sha256:digest(bytes)};
  for (const p of ["launcher-update.json","launcher_cdn/launcher-update.json"]) write(cdn+p,info);
  write(cdn+"manifest.json",manifest);
}
