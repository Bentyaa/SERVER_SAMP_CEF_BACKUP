import { emitCef, isCefRuntime } from "../../bridge/cef-bridge.js";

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

if (!isCefRuntime()) {
  mockBannerEl.classList.remove("hidden");
}
