import { createHash } from "node:crypto";
import { readFileSync, mkdirSync, writeFileSync, readdirSync, existsSync } from "node:fs";
import { join, dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import assert from "node:assert/strict";

const root = dirname(fileURLToPath(import.meta.url));
const cdn = join(root, "../sample-cdn");
const origin = "https://launcher-update.bentyaa.workers.dev";
const target = join(root, "public");
const game = resolve(process.argv[2] || ".");
const read = name => JSON.parse(readFileSync(join(cdn, name), "utf8"));
const info = read("launcher-update.json");
const manifest = read("manifest.json");
assert.deepEqual(info, read("launcher_cdn/launcher-update.json"));
assert.deepEqual(info.launcher_update, manifest.launcher_update);
assert.deepEqual(info.runtime, manifest.runtime);
assert.equal(info.remote_config.manifest_url, origin + "/manifest.json");
assert.deepEqual(info.remote_config.server, {host:"play.novastate.my.id",port:7022});
assert.deepEqual(info.remote_config.fallback_server, {host:"70.153.25.19",port:7022});
assert.equal(manifest.version, "1.4.1.0");
assert.equal(info.runtime.sampvoice.version, "1.8.0");
const version = info.launcher_update.version;
assert.match(version,/^\d+\.\d+\.\d+$/);
const assets = new Map();
function verify(bytes, meta) {
  assert.equal(bytes.length, meta.size ?? meta.size_bytes);
  assert.equal(createHash("sha256").update(bytes).digest("hex"), meta.sha256);
}
const voice = readFileSync(join(root, "../src-tauri/voice/sampvoice.asi"));
verify(voice, info.runtime.sampvoice);
const setup = "EVOSTATE-Voice-1.8.0-Launcher-" + version + "-setup.exe";
const exe = readFileSync(join(root, "../release", setup));
verify(exe, info.launcher_update);
const player = readFileSync(join(root, "../src-tauri/target/release/kota-impian-rp-launcher.exe"));
assert.ok(player.includes(voice));
assert.ok(player.includes("https://auth.novastate.my.id"));
assert.ok(player.includes(manifest.files.find(f => f.path === "cef/client.dll").sha256.toUpperCase()));
assert.equal(info.launcher_update.url, origin + "/download/" + setup);
assets.set("download/" + setup, exe);
for (const name of ["launcher-update.json","manifest.json"]) {
  assets.set(name, readFileSync(join(cdn,name)));
}
const expected = new Set(["cef.asi","dinput8.dll", ...[
  "client.dll","renderer.exe","chrome_elf.dll","d3dcompiler_47.dll","icudtl.dat",
  "resources.pak","v8_context_snapshot.bin","vk_swiftshader.dll","vk_swiftshader_icd.json",
  "vulkan-1.dll","chrome_100_percent.pak","chrome_200_percent.pak"
].map(n => "cef/" + n)]);
for (const file of manifest.files) {
  assert.ok(expected.delete(file.path), file.path);
  const path = "runtime/" + manifest.version + "/" + file.path;
  assert.equal(file.url, origin + "/" + path);
  let source = join(game,file.path);
  if (file.path === "dinput8.dll" && !existsSync(source)) {
    source = join(game,"_kirp_backup/disabled_mods/dinput8.dll");
  }
  const bytes = readFileSync(source);
  verify(bytes,file);
  assets.set(path,bytes);
}
assert.equal(expected.size,0);
const signature = readFileSync(join(root,"../release",setup+".sig"),"utf8").trim();
assets.set("download/"+setup+".sig",Buffer.from(signature));
const voicePath = "runtime/"+manifest.version+"/sampvoice.asi";
assets.set(voicePath,voice);
const files = [...manifest.files, {path:"sampvoice.asi",url:origin+"/"+voicePath,size:voice.length,sha256:info.runtime.sampvoice.sha256}];
assets.set("release.json",Buffer.from(JSON.stringify({...info.launcher_update,signature,runtime:{...manifest,files}})));
const legacy = "EVOSTATE-Voice-1.8.0-Launcher-0.1.2-setup.exe";
const old = readFileSync(join(root,"../release",legacy));
verify(old,{size:7551994,sha256:"56e81a9900a1e467f3cd8cf61dcf2e6c0ae6a0c00218f8c7053b11e025301e59"});
assets.set("download/"+legacy,old);
assets.set("_headers", Buffer.from("/*.sig\n  Cache-Control: no-cache, must-revalidate\n/*.json\n  Cache-Control: no-cache, must-revalidate\n/download/*\n  Content-Disposition: attachment\n  Cache-Control: no-cache\n"));
function checkDirectory(dir, prefix="") {
  for (const entry of readdirSync(dir,{withFileTypes:true})) {
    const key = prefix + entry.name;
    if (entry.isDirectory()) checkDirectory(join(dir, entry.name),key + "/");
    else assert.ok(entry.isFile() && (assets.has(key) || key==="release.json.sig" || /^download\/EVOSTATE-Voice-1\.8\.0-Launcher-\d+\.\d+\.\d+-setup\.exe(?:\.sig)?$/.test(key)), "Unexpected file: " + key);
  }
}
if (existsSync(target)) checkDirectory(target);
for (const [key,bytes] of assets) {
  assert.ok(bytes.length <= 25*1024*1024, key);
  const dest = join(target,key);
  mkdirSync(dirname(dest),{recursive:true});
  writeFileSync(dest,bytes);
}
console.log("Verified", assets.size - 1, "public files");
