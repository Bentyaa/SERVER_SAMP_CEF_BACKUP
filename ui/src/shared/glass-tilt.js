/**
 * Kota Impian Roleplay — Lightweight 3D Glass Tilt & Cursor Glow Helper
 * Memperbarui CSS variables --mx, --my, --rx, --ry (maks ±4 derajat) pada .glass-card[data-tilt].
 * Mendukung pembukaan langsung via file:// (classic script, tanpa bundler/CDN) dan prefers-reduced-motion.
 */
(function () {
  "use strict";

  var MAX_TILT_DEG = 4;
  var prefersReducedMotion =
    typeof window !== "undefined" &&
    typeof window.matchMedia === "function" &&
    window.matchMedia("(prefers-reduced-motion: reduce)").matches;

  function attachTilt(el) {
    if (!el || el.dataset.kiTiltBound === "1") return;
    el.dataset.kiTiltBound = "1";

    var rafId = 0;
    var lastEvent = null;

    function update() {
      rafId = 0;
      if (!lastEvent) return;
      var rect = el.getBoundingClientRect();
      if (rect.width <= 0 || rect.height <= 0) return;

      var relX = Math.max(0, Math.min(1, (lastEvent.clientX - rect.left) / rect.width));
      var relY = Math.max(0, Math.min(1, (lastEvent.clientY - rect.top) / rect.height));

      el.style.setProperty("--mx", (relX * 100).toFixed(1) + "%");
      el.style.setProperty("--my", (relY * 100).toFixed(1) + "%");

      if (!prefersReducedMotion) {
        var ry = ((relX - 0.5) * 2 * MAX_TILT_DEG).toFixed(2);
        var rx = ((0.5 - relY) * 2 * MAX_TILT_DEG).toFixed(2);
        el.style.setProperty("--rx", rx + "deg");
        el.style.setProperty("--ry", ry + "deg");
      }
    }

    el.addEventListener("pointermove", function (e) {
      lastEvent = e;
      if (!rafId) rafId = window.requestAnimationFrame(update);
    });

    el.addEventListener("pointerleave", function () {
      lastEvent = null;
      if (rafId) {
        window.cancelAnimationFrame(rafId);
        rafId = 0;
      }
      el.style.setProperty("--rx", "0deg");
      el.style.setProperty("--ry", "0deg");
      el.style.setProperty("--mx", "50%");
      el.style.setProperty("--my", "18%");
    });
  }

  function initAll() {
    var cards = document.querySelectorAll(".glass-card[data-tilt]");
    for (var i = 0; i < cards.length; i += 1) {
      attachTilt(cards[i]);
    }
  }

  window.KiGlassTilt = { attach: attachTilt, initAll: initAll };

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initAll);
  } else {
    initAll();
  }
})();
