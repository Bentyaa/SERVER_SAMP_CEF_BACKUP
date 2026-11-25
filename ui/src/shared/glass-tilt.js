/**
 * Kota Impian Roleplay — Anti-Jitter 3D Glass Tilt & Cursor Specular Helper
 * Memperbarui CSS variables --mx, --my, --rx, --ry pada .glass-card[data-tilt].
 * Teknik kinerja:
 *   - Satu delegated listener pointermove { passive: true } + requestAnimationFrame.
 *   - Snapshot getBoundingClientRect() sekali saat pointer masuk kartu (anti-jitter, 0 layout thrashing).
 *   - Mengabaikan input sentuh (touch) & menghormati prefers-reduced-motion secara dinamis.
 *   - Mendukung data-tilt="sheen" (sorot kursor saja tanpa rotasi 3D) dan data-tilt-max="<deg>".
 *   - Classic IIFE agar bekerja langsung via file://, CEF, dan Tauri WebView2.
 */
(function () {
  "use strict";

  var DEFAULT_MAX_DEG = 4;
  var HARD_MAX_DEG = 6;
  var SELECTOR = ".glass-card[data-tilt]";
  var mq =
    typeof window !== "undefined" && typeof window.matchMedia === "function"
      ? window.matchMedia("(prefers-reduced-motion: reduce)")
      : { matches: false };

  var activeEl = null;
  var cachedRect = null;
  var pointerX = 0;
  var pointerY = 0;
  var rafId = 0;

  function maxTiltFor(el) {
    if (!el) return 0;
    var mode = el.getAttribute("data-tilt");
    if (mode === "sheen" || mode === "none") return 0;
    var custom = parseFloat(el.getAttribute("data-tilt-max"));
    if (!isNaN(custom) && custom >= 0) {
      return Math.min(HARD_MAX_DEG, custom);
    }
    return DEFAULT_MAX_DEG;
  }

  function resetCard(el) {
    if (!el) return;
    el.style.setProperty("--rx", "0deg");
    el.style.setProperty("--ry", "0deg");
    el.style.setProperty("--mx", "22%");
    el.style.setProperty("--my", "14%");
  }

  function paintFrame() {
    rafId = 0;
    if (!activeEl || mq.matches) return;
    if (!cachedRect || cachedRect.width <= 0 || cachedRect.height <= 0) {
      cachedRect = activeEl.getBoundingClientRect();
    }
    if (!cachedRect || cachedRect.width <= 0 || cachedRect.height <= 0) return;

    var relX = Math.max(0, Math.min(1, (pointerX - cachedRect.left) / cachedRect.width));
    var relY = Math.max(0, Math.min(1, (pointerY - cachedRect.top) / cachedRect.height));

    activeEl.style.setProperty("--mx", (relX * 100).toFixed(1) + "%");
    activeEl.style.setProperty("--my", (relY * 100).toFixed(1) + "%");

    var maxDeg = maxTiltFor(activeEl);
    if (maxDeg > 0) {
      var rx = ((0.5 - relY) * 2 * maxDeg).toFixed(2);
      var ry = ((relX - 0.5) * 2 * maxDeg).toFixed(2);
      activeEl.style.setProperty("--rx", rx + "deg");
      activeEl.style.setProperty("--ry", ry + "deg");
    }
  }

  function clearActive() {
    if (rafId) {
      window.cancelAnimationFrame(rafId);
      rafId = 0;
    }
    resetCard(activeEl);
    activeEl = null;
    cachedRect = null;
  }

  function bindGlobal() {
    if (document.documentElement.dataset.kiGlassTiltReady === "1") return;
    document.documentElement.dataset.kiGlassTiltReady = "1";

    document.addEventListener(
      "pointermove",
      function (e) {
        if (mq.matches || e.pointerType === "touch") return;
        var target = e.target instanceof Element ? e.target.closest(SELECTOR) : null;
        if (target !== activeEl) {
          resetCard(activeEl);
          activeEl = target;
          cachedRect = activeEl ? activeEl.getBoundingClientRect() : null;
        }
        if (!activeEl) return;
        pointerX = e.clientX;
        pointerY = e.clientY;
        if (!rafId) rafId = window.requestAnimationFrame(paintFrame);
      },
      { passive: true }
    );

    document.documentElement.addEventListener("pointerleave", clearActive, { passive: true });
    document.documentElement.addEventListener("pointercancel", clearActive, { passive: true });
    window.addEventListener("blur", clearActive);
    window.addEventListener(
      "resize",
      function () {
        cachedRect = null;
      },
      { passive: true }
    );
    window.addEventListener(
      "scroll",
      function () {
        cachedRect = null;
      },
      { passive: true, capture: true }
    );
    if (typeof mq.addEventListener === "function") {
      mq.addEventListener("change", function () {
        if (mq.matches) clearActive();
      });
    }
  }

  window.KiGlassTilt = {
    attach: function () {
      bindGlobal();
    },
    initAll: bindGlobal,
    reset: clearActive,
  };

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", bindGlobal);
  } else {
    bindGlobal();
  }
})();
