import test from "node:test";
import assert from "node:assert/strict";
import { createHash, verify } from "node:crypto";
import { readFileSync, readdirSync, lstatSync } from "node:fs";

const read = name => readFileSync(new URL("./public/"+name, import.meta.url));
const json = path => JSON.parse(read(path));
const conf = json("../../src-tauri/tauri.conf.json");
const decode = s => Buffer.from(s.toString().trim(),"base64");
const lines = s => decode(s).toString().split(/\r?\n/);
const pub = decode(lines(conf.plugins.updater.pubkey)[1]);
const key = {format:"der", type:"spki", key:Buffer.concat([
  Buffer.from("302a300506032b6570032100","hex"), pub.subarray(10)
])};
function authenticate(bytes, raw, version = conf.version) {
  const [,packet,comment,global] = lines(raw);
  const data = decode(packet);
  assert.deepEqual(data.subarray(2,10),pub.subarray(2,10));
  const sig = data.subarray(10);
  const payload = data.toString("ascii",0,2)==="ED" ? createHash("blake2b512").update(bytes).digest() : bytes;
  assert.ok(verify(null,payload,key,sig));
  assert.ok(verify(null,Buffer.concat([sig,Buffer.from(comment.slice("trusted comment: ".length))]),key,decode(global)));
  assert.ok(comment.split("\t").includes("version:"+version));
}
const r = json("release.json");
const file = asset => {
  const u = new URL(asset.url);
  assert.equal(u.origin,"https://launcher-update.bentyaa.workers.dev");
  const bytes = read(u.pathname.slice(1));
  assert.equal(bytes.length,asset.size ?? asset.size_bytes);
  assert.equal(createHash("sha256").update(bytes).digest("hex"),asset.sha256);
  return bytes;
};
test("Signed manifest and version-bound NSIS installer",()=>{
  assert.equal(r.version,conf.version);
  authenticate(read("release.json"),read("release.json.sig"));
  authenticate(file(r),r.signature);
  assert.equal(read(new URL(r.url).pathname.slice(1)+".sig").toString().trim(),r.signature);
});
test("Corrupt manifest, signature and installer hash fail closed",()=>{
  assert.throws(()=>authenticate(Buffer.from("{}"),read("release.json.sig")));
  assert.throws(()=>authenticate(file(r),read("release.json.sig")));
  assert.throws(()=>file({...r,sha256:"0".repeat(64)}));
});
test("Legacy JSON, runtime and SampVoice",()=>{
  const legacy = json("manifest.json");
  const {signature,runtime,...metadata} = r;
  assert.deepEqual(metadata,legacy.launcher_update);
  assert.deepEqual(metadata,json("launcher-update.json").launcher_update);
  assert.deepEqual(runtime.files.slice(0,-1),legacy.files);
  assert.equal(runtime.files.at(-1).path,"sampvoice.asi");
  assert.equal(runtime.files.at(-1).sha256,legacy.runtime.sampvoice.sha256);
  assert.equal(new Set(runtime.files.map(f=>f.path)).size,15);
  runtime.files.forEach(file);
});

test("Publish only compiled assets and authenticated previous installers",()=>{
  const root = new URL("./public/",import.meta.url);
  const allowed = new Set(["_headers","manifest.json","launcher-update.json","release.json","release.json.sig",
    ...r.runtime.files.map(f=>new URL(f.url).pathname.slice(1))]);
  for (const name of readdirSync(root,{recursive:true})) {
    const stat = lstatSync(new URL(name.replaceAll("\\","/"),root));
    assert.ok(!stat.isSymbolicLink());
    if (stat.isDirectory()) continue;
    const path = name.replaceAll("\\","/");
    if (allowed.has(path)) continue;
    const match = /^download\/EVOSTATE-Voice-1\.8\.0-Launcher-(\d+\.\d+\.\d+)-setup\.exe(\.sig)?$/.exec(path);
    assert.ok(match,path);
    if (match[1]==="0.1.2") {
      assert.equal(createHash("sha256").update(read(path)).digest("hex"),"56e81a9900a1e467f3cd8cf61dcf2e6c0ae6a0c00218f8c7053b11e025301e59");
    } else {
      const exe = path.replace(/\.sig$/,"");
      authenticate(read(exe),read(exe+".sig"),match[1]);
    }
  }
});
