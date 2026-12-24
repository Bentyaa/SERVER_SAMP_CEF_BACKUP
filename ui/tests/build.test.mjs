import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import { buildUi, detectDynamicAssetRefs } from "../scripts/build.mjs";

function makeTempFixture(files, keepConfig = null) {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), "ki-ui-build-test-"));
  const srcDir = path.join(root, "src");
  const distDir = path.join(root, "dist");
  const keepListPath = path.join(root, "assets-keep.json");

  for (const [rel, content] of Object.entries(files)) {
    const full = path.join(srcDir, rel);
    fs.mkdirSync(path.dirname(full), { recursive: true });
    fs.writeFileSync(full, content);
  }
  if (keepConfig) {
    fs.writeFileSync(keepListPath, JSON.stringify(keepConfig, null, 2), "utf8");
  }

  return {
    root,
    srcDir,
    distDir,
    keepListPath: keepConfig ? keepListPath : null,
    cleanup() {
      fs.rmSync(root, { recursive: true, force: true });
    },
  };
}

test("buildUi menyalin aset terpakai & keep eksplisit serta mengecualikan aset tak terpakai", () => {
  const fx = makeTempFixture(
    {
      "pages/demo/index.html": '<link rel="stylesheet" href="./demo.css"><img src="./img/used.png">',
      "pages/demo/demo.css": "body { color: #fff; }",
      "pages/demo/img/used.png": Buffer.from([0x89, 0x50, 0x4e, 0x47]),
      "pages/demo/img/unused.png": Buffer.from([0x89, 0x50, 0x4e, 0x47]),
      "pages/demo/img/kept-dynamic.png": Buffer.from([0x89, 0x50, 0x4e, 0x47]),
      "assets/source/raw.png": Buffer.from([0x89, 0x50, 0x4e, 0x47]),
    },
    { keep: ["pages/demo/img/kept-dynamic.png"] }
  );

  try {
    const res = buildUi({
      srcDir: fx.srcDir,
      distDir: fx.distDir,
      serverCefRoot: null,
      serverResourceDir: null,
      keepListPath: fx.keepListPath,
      cleanPakCache: false,
      silent: true,
    });

    assert.equal(fs.existsSync(path.join(fx.distDir, "pages/demo/img/used.png")), true);
    assert.equal(fs.existsSync(path.join(fx.distDir, "pages/demo/img/kept-dynamic.png")), true);
    assert.equal(fs.existsSync(path.join(fx.distDir, "pages/demo/img/unused.png")), false);
    assert.equal(fs.existsSync(path.join(fx.distDir, "assets/source/raw.png")), false);
    assert.equal(res.warnings.length, 0);
  } finally {
    fx.cleanup();
  }
});

test("buildUi GAGAL jika HTML merujuk gambar yang tidak ada di hasil build", () => {
  const fx = makeTempFixture({
    "pages/demo/index.html": '<img src="./img/tidak-ada.png">',
  });

  try {
    assert.throws(
      () =>
        buildUi({
          srcDir: fx.srcDir,
          distDir: fx.distDir,
          serverCefRoot: null,
          serverResourceDir: null,
          keepListPath: null,
          cleanPakCache: false,
          silent: true,
        }),
      /pages\/demo\/img\/tidak-ada\.png/
    );
  } finally {
    fx.cleanup();
  }
});

test("buildUi GAGAL jika CSS merujuk file .webp yang tidak dikemas untuk CEF", () => {
  const fx = makeTempFixture({
    "pages/demo/style.css": 'body { background-image: url("../../assets/brand/bg.webp"); }',
    "assets/brand/bg.webp": Buffer.from("RIFF"),
  });

  try {
    assert.throws(
      () =>
        buildUi({
          srcDir: fx.srcDir,
          distDir: fx.distDir,
          serverCefRoot: null,
          serverResourceDir: null,
          keepListPath: null,
          cleanPakCache: false,
          silent: true,
        }),
      /assets\/brand\/bg\.webp/
    );
  } finally {
    fx.cleanup();
  }
});

test("buildUi GAGAL jika JS merujuk aset yang hilang atau entri keep tidak ada", () => {
  const fxJs = makeTempFixture({
    "pages/demo/app.js": 'const icon = "./images/hilang.png";',
  });
  try {
    assert.throws(
      () =>
        buildUi({
          srcDir: fxJs.srcDir,
          distDir: fxJs.distDir,
          serverCefRoot: null,
          serverResourceDir: null,
          keepListPath: null,
          cleanPakCache: false,
          silent: true,
        }),
      /pages\/demo\/images\/hilang\.png/
    );
  } finally {
    fxJs.cleanup();
  }

  const fxKeep = makeTempFixture(
    { "pages/demo/index.html": "<h1>OK</h1>" },
    { keep: ["pages/demo/images/hantu.png"] }
  );
  try {
    assert.throws(
      () =>
        buildUi({
          srcDir: fxKeep.srcDir,
          distDir: fxKeep.distDir,
          serverCefRoot: null,
          serverResourceDir: null,
          keepListPath: fxKeep.keepListPath,
          cleanPakCache: false,
          silent: true,
        }),
      /pages\/demo\/images\/hantu\.png/
    );
  } finally {
    fxKeep.cleanup();
  }
});

test("detectDynamicAssetRefs mendeteksi template string & penggabungan path di JS", () => {
  const sampleJs = [
    'const safe = `Halo ${name}`;',
    'const dynamicTpl = `./images/${itemCode}.png`;',
    'const dynamicConcat = "./img/" + fileName;',
    'const dynamicExt = iconBase + ".jpg";',
  ].join("\n");

  const warnings = detectDynamicAssetRefs("pages/demo/app.js", sampleJs);
  assert.equal(warnings.length, 3);
  assert.equal(warnings[0].line, 2);
  assert.equal(warnings[0].kind, "template-literal");
  assert.equal(warnings[1].line, 3);
  assert.equal(warnings[1].kind, "string-concat");
  assert.equal(warnings[2].line, 4);
  assert.equal(warnings[2].kind, "string-concat");
});

test("Loading VP9 survives conversion to an offline module in both outputs", async () => {
  const source = "pages/loading/assets/city.webm";
  const bytes = fs.readFileSync(new URL("../src/" + source, import.meta.url));
  const fx = makeTempFixture({ [source]: bytes }, { loadingVideo: ["city"] });
  try {
    const resource = path.join(fx.root, "rp_ui");
    const result = buildUi({ ...fx, serverCefRoot: null, serverResourceDir: resource, silent: true });
    assert.ok(result.selectedFiles.includes(source + ".js"));
    for (const dir of [resource, fx.distDir]) {
      const module = fs.readFileSync(path.join(dir, source + ".js"), "utf8");
      assert.ok(module.length < 20 * 1024 * 1024);
      const encoded = JSON.parse(module.slice("export default ".length).trim().slice(0, -1));
      assert.ok(Buffer.from(encoded, "base64").equals(bytes));
    }
  } finally { fx.cleanup(); }
});

test("Build rejects invalid video before replacing CEF output", () => {
  const fx = makeTempFixture({ "pages/loading/assets/city.webm": "not a VP9 clip" }, { loadingVideo: ["city"] });
  try {
    assert.throws(() => buildUi({ ...fx, serverCefRoot: null, serverResourceDir: null, silent: true }), /VP9 WebM/);
  } finally { fx.cleanup(); }
});
