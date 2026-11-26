import { emitCef, isCefRuntime, onCef } from "../../bridge/cef-bridge.js";

const closeBtn = document.getElementById("closeBtn");
const mockBannerEl = document.getElementById("mockBanner");

function closeCredits() {
  emitCef("credits:close");
}

closeBtn.addEventListener("click", closeCredits);

window.addEventListener("keydown", (e) => {
  if (e.key === "Escape") {
    closeCredits();
  }
});

onCef("cef:escape_menu", (visible) => {
  if (!visible) {
    closeCredits();
  }
});

if (!isCefRuntime()) {
  mockBannerEl.classList.remove("hidden");
}
