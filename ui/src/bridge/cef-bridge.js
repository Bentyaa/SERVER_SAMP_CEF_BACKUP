// Bridge komunikasi dua arah untuk aurora-mp/omp-cef v1.4.1
// Referensi: https://github.com/aurora-mp/omp-cef/wiki/JS-API
// Mendukung Mock Mode otomatis saat dibuka di browser biasa (Chrome/Edge) di luar GTA:SA.

const mockListeners = new Map();
const mockEmitted = [];

export function isCefRuntime() {
  return (
    typeof globalThis.cef !== "undefined" &&
    typeof globalThis.cef.on === "function" &&
    typeof globalThis.cef.emit === "function"
  );
}

export function onCef(eventName, handler) {
  if (typeof eventName !== "string" || !eventName) {
    throw new TypeError("eventName harus berupa string tidak kosong");
  }
  if (typeof handler !== "function") {
    throw new TypeError("handler harus berupa fungsi");
  }

  if (isCefRuntime()) {
    globalThis.cef.on(eventName, handler);
    return;
  }

  if (!mockListeners.has(eventName)) {
    mockListeners.set(eventName, new Set());
  }
  mockListeners.get(eventName).add(handler);
}

export function emitCef(eventName, ...args) {
  if (typeof eventName !== "string" || !eventName) {
    throw new TypeError("eventName harus berupa string tidak kosong");
  }

  if (isCefRuntime()) {
    globalThis.cef.emit(eventName, ...args);
    return true;
  }

  mockEmitted.push({ eventName, args, at: Date.now() });
  if (typeof console !== "undefined" && console.info) {
    console.info(`[MOCK cef.emit] ${eventName}`, args);
  }
  return false;
}

// Helper khusus Mock Mode (pengujian di browser desktop & unit test)
export function simulateServerEvent(eventName, ...args) {
  const handlers = mockListeners.get(eventName);
  if (!handlers) return 0;
  let count = 0;
  for (const fn of handlers) {
    fn(...args);
    count += 1;
  }
  return count;
}

export function getMockEmittedEvents() {
  return [...mockEmitted];
}

export function clearMockState() {
  mockListeners.clear();
  mockEmitted.length = 0;
}
