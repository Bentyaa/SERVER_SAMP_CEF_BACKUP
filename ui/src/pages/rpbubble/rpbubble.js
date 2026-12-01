/**
 * World2D RP Bubble Controller (/me, /do, /oocl) — 0 innerHTML, 100% XSS-safe
 * Dilengkapi polling window.cef, retry handshake rpbubble:ready, wake-up focus/visibility,
 * dan konfirmasi DOM rpbubble:shown agar semua viewer sekitar pasti menerima & menampilkan bubble.
 */
(function () {
  "use strict";

  var root = document.getElementById("bubbleRoot");
  var prefixEl = document.getElementById("bubblePrefix");
  var textEl = document.getElementById("bubbleText");
  var received = false;
  var boundCef = false;
  var retryTimer = null;
  var retryCount = 0;

  var PREFIX_MAP = {
    me: "ME:",
    do: "DO:",
    oocl: "OOC:",
  };

  function applyBubble(kind, text) {
    if (!root || !prefixEl || !textEl) return;
    var norm = String(kind || "me").toLowerCase();
    if (norm !== "me" && norm !== "do" && norm !== "oocl") {
      norm = "me";
    }
    var cleanText = String(text || "").trim();
    if (!cleanText) {
      root.classList.remove("is-visible");
      return;
    }
    received = true;
    if (retryTimer) {
      clearInterval(retryTimer);
      retryTimer = null;
    }
    root.setAttribute("data-kind", norm);
    prefixEl.textContent = PREFIX_MAP[norm] || "ME:";
    textEl.textContent = cleanText;
    root.classList.add("is-visible");
    if (typeof window.cef === "object" && window.cef !== null && typeof window.cef.emit === "function") {
      window.cef.emit("rpbubble:shown");
    }
  }

  function tryHandshake() {
    if (typeof window.cef === "object" && window.cef !== null && typeof window.cef.on === "function") {
      if (!boundCef) {
        boundCef = true;
        window.cef.on("rpbubble:set", function (kind, text) {
          applyBubble(kind, text);
        });
      }
      if (!received && typeof window.cef.emit === "function") {
        window.cef.emit("rpbubble:ready");
      }
      return true;
    }
    return false;
  }

  function startRetryLoop() {
    if (retryTimer) return;
    retryTimer = setInterval(function () {
      retryCount++;
      if (received || retryCount >= 50) {
        clearInterval(retryTimer);
        retryTimer = null;
        return;
      }
      tryHandshake();
    }, 150);
  }

  tryHandshake();
  startRetryLoop();

  document.addEventListener("visibilitychange", function () {
    if (!document.hidden && !received) {
      tryHandshake();
      startRetryLoop();
    }
  });
  window.addEventListener("focus", function () {
    if (!received) {
      tryHandshake();
      startRetryLoop();
    }
  });

  // Fallback preview hanya saat dibuka lokal di browser biasa (file://)
  if (typeof window.cef !== "object" && window.location && window.location.protocol === "file:") {
    applyBubble("me", "test test test");
  }
})();
