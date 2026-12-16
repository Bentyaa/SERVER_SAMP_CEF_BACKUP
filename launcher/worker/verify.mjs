import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { createHash } from "node:crypto";
const base = process.argv[2] || "https://launcher-update.bentyaa.workers.dev";
const local = path => readFileSync(new URL("./public/" + path, import.meta.url));
async function verify(path) {
  const response = await fetch(base + "/" + path, {redirect:"error"});
  assert.equal(response.status, 200, path);
  if (path.endsWith(".json")) assert.match(response.headers.get("content-type"), /application\/json/);
  const bytes = Buffer.from(await response.arrayBuffer());
  const hash = data => createHash("sha256").update(data).digest("hex");
  assert.equal(hash(bytes), hash(local(path)), path);
  console.log("OK", path);
}
await verify("launcher-update.json");
await verify("manifest.json");
const m = JSON.parse(local("manifest.json"));
for (const asset of [m.launcher_update,...m.files]) {
  await verify(new URL(asset.url).pathname.slice(1));
}
for (const path of ["/.env","/runtime/1.4.1.0/cef/libcef.dll","/wrangler.jsonc"]) {
  assert.equal((await fetch(base + path,{method:"HEAD"})).status,404,path);
}
