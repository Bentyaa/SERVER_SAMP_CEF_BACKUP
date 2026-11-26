import test from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import {
  clearMockState,
  emitCef,
  getMockEmittedEvents,
  onCef,
  simulateServerEvent,
} from "../src/bridge/cef-bridge.js";
import {
  computeButtonStates,
  createCountdownController,
  formatUsd,
  isValidAccountInput,
  parseHistoryPayload,
  parsePositiveIntInput,
  renderHistoryRowElement,
} from "../src/pages/bank/bank.js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const uiSrcRoot = path.resolve(__dirname, "..", "src");

function createFakeDocumentRejectingInnerHtml() {
  function makeNode(tag) {
    const attrs = new Map();
    const children = [];
    const node = {
      tagName: tag.toUpperCase(),
      className: "",
      textContent: "",
      children,
      setAttribute(k, v) {
        attrs.set(k, String(v));
      },
      getAttribute(k) {
        return attrs.get(k);
      },
      appendChild(child) {
        children.push(child);
        return child;
      },
    };
    Object.defineProperty(node, "innerHTML", {
      get() {
        return "";
      },
      set() {
        throw new Error("XSS VIOLATION: innerHTML dilarang pada renderer bank!");
      },
    });
    return node;
  }

  return {
    createElement(tag) {
      return makeNode(tag);
    },
  };
}

test("parseHistoryPayload mengurai baris valid, arah debit/kredit, dan mengabaikan entri rusak", () => {
  const payload = [
    "15~transfer_out~bank~5000~15000~Siti Rahma~Sewa bengkel~26/11 12:15",
    "14~transfer_in~bank~5000~15000~Budi Santoso~Sewa bengkel~26/11 12:15",
    "13~payday~bank~1525~20000~Pemerintah Kota~Klaim Payday~26/11 12:00",
    "12~shop_buy~cash~500~9500~Warung 24/7~Beli Air~26/11 11:55",
    "baris-rusak-tanpa-delimiter",
    "0~deposit~bank~1000~1000~ATM~ID tidak valid~26/11 11:00",
    "11~deposit~bank~-200~1000~ATM~Nominal negatif~26/11 11:00",
  ].join("|");

  const rows = parseHistoryPayload(payload);
  assert.equal(rows.length, 4);

  assert.equal(rows[0].id, 15);
  assert.equal(rows[0].txType, "transfer_out");
  assert.equal(rows[0].label, "Transfer Keluar");
  assert.equal(rows[0].direction, "debit");
  assert.equal(rows[0].wallet, "bank");
  assert.equal(rows[0].amount, 5000);
  assert.equal(rows[0].balanceAfter, 15000);
  assert.equal(rows[0].counterparty, "Siti Rahma");
  assert.equal(rows[0].note, "Sewa bengkel");

  assert.equal(rows[1].txType, "transfer_in");
  assert.equal(rows[1].direction, "credit");

  assert.equal(rows[2].txType, "payday");
  assert.equal(rows[2].label, "Klaim Payday");
  assert.equal(rows[2].direction, "credit");

  assert.equal(rows[3].wallet, "cash");
  assert.equal(rows[3].direction, "debit");

  assert.deepEqual(parseHistoryPayload(""), []);
  assert.deepEqual(parseHistoryPayload(null), []);
});

test("validasi input nominal, nomor rekening 8 digit, dan format USD", () => {
  assert.equal(formatUsd(0), "$0");
  assert.equal(formatUsd(25000), "$25.000");
  assert.equal(formatUsd(1000000000), "$1.000.000.000");
  assert.equal(formatUsd(-1500), "-$1.500");

  assert.equal(parsePositiveIntInput("1"), 1);
  assert.equal(parsePositiveIntInput("50000000"), 50000000);
  assert.equal(parsePositiveIntInput("0"), null);
  assert.equal(parsePositiveIntInput("-500"), null);
  assert.equal(parsePositiveIntInput("10.5"), null);
  assert.equal(parsePositiveIntInput("abc"), null);
  assert.equal(parsePositiveIntInput("1000000000"), null); // 10 digit ditolak

  assert.equal(isValidAccountInput("10000001"), true);
  assert.equal(isValidAccountInput("1000001"), false);
  assert.equal(isValidAccountInput("100000001"), false);
  assert.equal(isValidAccountInput("1000000A"), false);
  assert.equal(isValidAccountInput("1' OR 1=1"), false);
});

test("computeButtonStates mengatur seluruh status tombol saat idle, busy, saldo kurang, & token transfer", () => {
  const base = {
    busy: false,
    cash: 5000,
    bank: 25000,
    paydayAccrued: 1500,
    maxTx: 50000000,
    accountNo: "10000001",
    depositInput: "2000",
    withdrawInput: "10000",
    transferAccount: "10000002",
    transferAmount: "5000",
    pendingTransfer: { token: "TOK123", targetAccount: "10000002", amount: 5000 },
    countdownSec: 25,
  };

  // Semua valid -> semua tombol aktif
  const allReady = computeButtonStates(base);
  assert.deepEqual(allReady, {
    depositDisabled: false,
    withdrawDisabled: false,
    transferLookupDisabled: false,
    transferConfirmDisabled: false,
    claimPaydayDisabled: false,
  });

  // Saat busy -> seluruh tombol dinonaktifkan
  const whenBusy = computeButtonStates({ ...base, busy: true });
  assert.deepEqual(whenBusy, {
    depositDisabled: true,
    withdrawDisabled: true,
    transferLookupDisabled: true,
    transferConfirmDisabled: true,
    claimPaydayDisabled: true,
  });

  // Saldo kurang, rekening sendiri, payday 0, countdown habis
  const restricted = computeButtonStates({
    ...base,
    depositInput: "6000", // > cash 5000
    withdrawInput: "30000", // > bank 25000
    transferAccount: "10000001", // rekening sendiri
    paydayAccrued: 0,
    countdownSec: 0,
  });
  assert.deepEqual(restricted, {
    depositDisabled: true,
    withdrawDisabled: true,
    transferLookupDisabled: true,
    transferConfirmDisabled: true,
    claimPaydayDisabled: true,
  });
});

test("createCountdownController menghitung mundur tepat ke 0 dan berhenti aman saat dibatalkan", () => {
  let activeCallback = null;
  let clearedCount = 0;
  const fakeSetInterval = (fn) => {
    activeCallback = fn;
    return 42;
  };
  const fakeClearInterval = (id) => {
    if (id === 42) {
      clearedCount += 1;
      activeCallback = null;
    }
  };

  const ticks = [];
  let expired = 0;
  const ctrl = createCountdownController({
    onTick: (sec) => ticks.push(sec),
    onExpire: () => {
      expired += 1;
    },
    setIntervalFn: fakeSetInterval,
    clearIntervalFn: fakeClearInterval,
  });

  ctrl.start(3);
  assert.deepEqual(ticks, [3]);
  assert.equal(ctrl.getRemaining(), 3);

  activeCallback(); // 2
  activeCallback(); // 1
  assert.deepEqual(ticks, [3, 2, 1]);
  assert.equal(expired, 0);

  activeCallback(); // 0 -> expire
  assert.deepEqual(ticks, [3, 2, 1, 0]);
  assert.equal(expired, 1);
  assert.equal(clearedCount, 1);
  assert.equal(activeCallback, null);

  // Mulai ulang lalu batalkan di tengah jalan -> onExpire tidak dipanggil
  ctrl.start(10);
  activeCallback(); // 9
  ctrl.stop();
  assert.equal(ctrl.getRemaining(), 0);
  assert.equal(activeCallback, null);
  assert.equal(expired, 1);
});

test("renderHistoryRowElement tahan XSS (0 innerHTML, payload dirender literal sebagai textContent)", () => {
  const xssCounterparty = '<img src=x onerror="alert(1)">';
  const xssNote = "<script>document.cookie='pwn'</script>";
  const payload = `77~transfer_in~bank~1000~26000~${xssCounterparty}~${xssNote}~26/11 12:30`;
  const [row] = parseHistoryPayload(payload);

  const fakeDoc = createFakeDocumentRejectingInnerHtml();
  const el = renderHistoryRowElement(fakeDoc, row);

  const mainDiv = el.children[1];
  assert.equal(mainDiv.children[0].textContent, `Transfer Masuk · ${xssCounterparty}`);
  assert.equal(mainDiv.children[1].textContent, xssNote);
  // Tidak ada elemen <img> atau <script> yang dibuat di subtree
  const allTags = [];
  const collectTags = (n) => {
    allTags.push(n.tagName);
    for (const c of n.children || []) collectTags(c);
  };
  collectTags(el);
  assert.equal(allTags.includes("IMG"), false);
  assert.equal(allTags.includes("SCRIPT"), false);
});

test("audit statis: bank.js bebas innerHTML & batas backdrop-filter bank/HUD terjaga", () => {
  const bankJs = fs.readFileSync(path.join(uiSrcRoot, "pages/bank/bank.js"), "utf8");
  const bankCss = fs.readFileSync(path.join(uiSrcRoot, "pages/bank/bank.css"), "utf8");
  const hudCss = fs.readFileSync(path.join(uiSrcRoot, "pages/hud/css/style.css"), "utf8");

  assert.equal(/innerHTML\s*=/.test(bankJs), false, "bank.js tidak boleh memakai innerHTML");
  assert.equal(/backdrop-filter\s*:/i.test(bankCss), false, "bank.css tidak boleh menambah backdrop-filter di luar 1 .glass-card");
  assert.equal(/backdrop-filter\s*:/i.test(hudCss), false, "HUD harus tetap 0 backdrop-filter");
});

test("bridge event bank:transfer_lookup -> confirm dan hud:toast bekerja di Mock Mode", () => {
  clearMockState();
  const receivedToasts = [];
  onCef("hud:toast", (tone, title, msg, dur) => {
    receivedToasts.push({ tone, title, msg, dur });
  });

  emitCef("bank:transfer_lookup", "10000002", "5000", "Sewa");
  emitCef("bank:transfer_confirm", "TOKEN64", "10000002", "5000");

  const emitted = getMockEmittedEvents();
  assert.equal(emitted.length, 2);
  assert.equal(emitted[0].eventName, "bank:transfer_lookup");
  assert.deepEqual(emitted[0].args, ["10000002", "5000", "Sewa"]);
  assert.equal(emitted[1].eventName, "bank:transfer_confirm");
  assert.deepEqual(emitted[1].args, ["TOKEN64", "10000002", "5000"]);

  const delivered = simulateServerEvent("hud:toast", "gold", "Transfer Masuk", "Menerima $5.000", 4500);
  assert.equal(delivered, 1);
  assert.deepEqual(receivedToasts, [
    { tone: "gold", title: "Transfer Masuk", msg: "Menerima $5.000", dur: 4500 },
  ]);
});
