// Binary video modules are produced by the CEF build, one per requested clip.
const sources = { city: "./assets/city.webm", intro0: "./assets/intro0.webm", intro1: "./assets/intro1.webm" };
const clips = {
  city: () => import("./assets/city.webm.js"),
  intro0: () => import("./assets/intro0.webm.js"),
  intro1: () => import("./assets/intro1.webm.js"),
};
const formatTime = (n) => Math.floor(n / 60) + ":" + String(Math.floor(n % 60)).padStart(2, "0");

export function mountMedia(doc, win) {
  const get = (id) => doc.getElementById(id);
  const all = (selector) => doc.querySelectorAll(selector);
  const stage = get("stage"),
    audio = get("bgAudio"),
    film = get("cityVideo");
  const seek = get("seek"),
    volume = get("volume"),
    overlay = get("overlay");
  let dead = false,
    fading = false,
    previousFocus,
    fallback,
    fadeFrame;
  const cleanup = new AbortController();
  const on = (target, event, fn) => target.addEventListener(event, fn, { signal: cleanup.signal });
  const urls = new Map();
  async function video(el, key) {
    try {
      if (import.meta.url.includes("/ui/src/") || import.meta.url.includes("/src/pages/")) {
        el.muted = true;
        el.src = new URL(sources[key], import.meta.url).href;
        await el.play();
        return;
      }
      const { default: base64 } = await clips[key]();
      if (dead || !el.isConnected) return;
      const raw = atob(base64);
      const bytes = new Uint8Array(raw.length);
      for (let i = 0; i < raw.length; ++i) bytes[i] = raw.charCodeAt(i);
      const url = URL.createObjectURL(new Blob([bytes], { type: "video/webm" }));
      urls.set(el, url);
      el.muted = true;
      el.src = url;
      await el.play();
    } catch {
      if (!dead && el.isConnected && el !== film) el.replaceWith("Animasi tidak tersedia.");
    }
  }
  function release(el) {
    if (!el) return;
    el.pause();
    el.removeAttribute("src");
    el.load();
    if (urls.has(el)) URL.revokeObjectURL(urls.get(el));
    urls.delete(el);
  }
  const draw = (input) => {
    const percent = (Number(input.value) * 100) / (Number(input.max) || 1);
    input.style.backgroundImage = "linear-gradient(90deg,#ff9e7d " + percent + "%,#ffffff30 " + percent + "%)";
  };
  function sync() {
    const duration = Number.isFinite(audio.duration) ? audio.duration : 0;
    seek.max = duration;
    seek.value = audio.currentTime;
    get("elapsed").textContent = formatTime(audio.currentTime);
    get("duration").textContent = formatTime(duration);
    draw(seek);
  }
  function adjust() {
    if (!fading) audio.volume = Number(volume.value) / 100;
    get("mute").setAttribute("aria-pressed", String(audio.muted || !audio.volume));
    get("mute").setAttribute("aria-label", audio.muted ? "Aktifkan suara" : "Bisukan");
    draw(volume);
  }
  function playing() {
    get("play").classList.toggle("playing", !audio.paused);
    get("track").classList.toggle("playing", !audio.paused);
    get("play").setAttribute("aria-label", audio.paused ? "Putar" : "Jeda");
  }
  function play() {
    if (!dead && !fading) audio.play().catch(playing);
  }
  function toggle() {
    if (audio.paused) play();
    else audio.pause();
  }
  for (const event of ["loadedmetadata", "durationchange", "timeupdate"]) on(audio, event, sync);
  for (const event of ["play", "pause"]) on(audio, event, playing);
  on(audio, "error", () => {
    if (!dead) get("title").textContent = "Musik tidak tersedia";
  });
  on(seek, "input", () => {
    if (audio.readyState) audio.currentTime = Number(seek.value);
    draw(seek);
  });
  on(volume, "input", () => {
    audio.muted = false;
    adjust();
  });
  on(get("mute"), "click", () => {
    if (!Number(volume.value)) {
      volume.value = 5;
      audio.muted = false;
    } else audio.muted = !audio.muted;
    adjust();
  });
  for (const key of ["prev", "next"])
    on(get(key), "click", () => {
      audio.currentTime = 0;
      play();
    });
  on(get("play"), "click", toggle);
  on(get("track"), "click", toggle);
  function playlist(open) {
    stage.classList.toggle("expanded", open);
    get("playlistToggle").setAttribute("aria-expanded", String(open));
    get("playlist").inert = !open;
  }
  playlist(false);
  on(get("playlistToggle"), "click", () => playlist(!stage.classList.contains("expanded")));
  function hide(hidden) {
    stage.classList.toggle("cinema", hidden);
    for (const x of [get("side"), get("player"), get("enterCity"), get("rules").parentElement]) x.inert = hidden;
    get("hideUI").querySelector("span").textContent = hidden ? "Tampilkan UI" : "Sembunyikan UI";
  }
  on(get("hideUI"), "click", () => hide(!stage.classList.contains("cinema")));
  for (const tab of all("[data-tab]"))
    on(tab, "click", () => {
      for (const item of all("[data-tab]")) {
        item.classList.toggle("selected", item === tab);
        item.setAttribute("aria-expanded", String(item === tab));
      }
      for (const pane of all("[data-pane]")) pane.hidden = pane.dataset.pane !== tab.dataset.tab;
    });
  function close() {
    release(overlay.querySelector("video"));
    get("tabBody").replaceChildren();
    overlay.hidden = true;
    previousFocus?.focus();
  }
  function open(content) {
    previousFocus = doc.activeElement;
    get("tabBody").replaceChildren(content);
    overlay.hidden = false;
    get("dismiss").focus();
  }
  for (const card of all("[data-gallery]"))
    on(card, "click", () => {
      const key = card.dataset.gallery;
      if (clips[key]) {
        const clip = doc.createElement("video");
        clip.autoplay = clip.loop = clip.playsInline = clip.muted = true;
        open(clip);
        video(clip, key);
      } else open(card.querySelector("img").cloneNode());
    });
  on(get("rules"), "click", () =>
    open(
      "Peraturan kota\n\nTetap dalam karakter selama bermain.\nJangan gunakan informasi dari luar permainan untuk keuntungan karakter.\n\nCredits\nKomunitas dan tim pengembang EVOSTATE\nMusik · Astaga Bercanda",
    ),
  );
  on(get("discord"), "click", () => open("Discord EVOSTATE ROLEPLAY\n\ndiscord.gg/EFUMv5xtbk"));

  on(get("dismiss"), "click", close);
  on(overlay, "click", (e) => {
    if (e.target === overlay) close();
  });
  on(doc, "keydown", (e) => {
    if (e.key === "Escape") {
      if (!overlay.hidden) close();
      else if (stage.classList.contains("cinema")) hide(false);
      else playlist(false);
    } else if (e.key === "Tab" && !overlay.hidden) {
      e.preventDefault();
      get("dismiss").focus();
    } else if (["Enter", " "].includes(e.key) && e.target.matches('[role="button"]')) {
      e.preventDefault();
      e.target.click();
    }
  });
  adjust();
  playing();
  play();
  video(film, "city");
  return {
    fade(done) {
      fading = true;
      stage.classList.add("leaving");
      const start = win.performance.now(),
        from = audio.volume;
      const animate = (time) => {
        audio.volume = from * Math.max(0, Math.min(1, 1 - (time - start) / 300));
        if (time - start < 300) fadeFrame = win.requestAnimationFrame(animate);
      };
      fadeFrame = win.requestAnimationFrame(animate);
      fallback = win.setTimeout(done, 320);
    },
    restore() {
      win.clearTimeout(fallback);
      win.cancelAnimationFrame(fadeFrame);
      fading = false;
      stage.classList.remove("leaving");
      adjust();
    },
    stop() {
      dead = true;
      cleanup.abort();
      win.clearTimeout(fallback);
      win.cancelAnimationFrame(fadeFrame);
      release(film);
      release(overlay.querySelector("video"));
      stage.hidden = true;
    },
  };
}
