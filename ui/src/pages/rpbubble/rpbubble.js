/**
 * World2D RP Bubble Controller (/me, /do, /oocl) — 0 innerHTML, 100% XSS-safe
 */
(function () {
  "use strict";

  var root = document.getElementById("bubbleRoot");
  var prefixEl = document.getElementById("bubblePrefix");
  var textEl = document.getElementById("bubbleText");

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
    root.setAttribute("data-kind", norm);
    prefixEl.textContent = PREFIX_MAP[norm] || "ME:";
    textEl.textContent = cleanText;
    root.classList.add("is-visible");
  }

  if (typeof window.cef === "object" && window.cef !== null && typeof window.cef.on === "function") {
    window.cef.on("rpbubble:set", function (kind, text) {
      applyBubble(kind, text);
    });
    if (typeof window.cef.emit === "function") {
      window.cef.emit("rpbubble:ready");
    }
  } else {
    applyBubble("me", "test test test");
  }
})();
