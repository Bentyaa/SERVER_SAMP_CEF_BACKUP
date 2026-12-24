import { initPreferences } from "./preferences.js";
/**
 * Pause Menu Controller — EVOSTATE ROLEPLAY (Adaptasi Tuff Pause Menu Pack)
 * Fitur: Data karakter real-time, Peta Pratinjau -> Mode Fullscreen Interactive Map ala GTA V,
 * Ikon Blip Vektor & Legend terkategori + jarak, interaksi 1 Klik = Info Lokasi & 2 Klik = Pasang GPS,
 * Rute GPS A* ungu (#a855f7) mengikuti jalan raya asli San Andreas, Pengaturan HUD CEF & Native GTA,
 * serta /quit + 3D Disconnect Marker.
 */
import { emitCef, isCefRuntime, onCef, simulateServerEvent } from "../../bridge/cef-bridge.js";
import {
  BLIP_CATEGORIES,
  BLIP_TYPES,
  CITY_LANDMARKS,
  MAP_STYLE_STORAGE_KEY,
  createBlipElement,
  formatDistanceMeters,
  mapPctToWorld,
  worldToMapPct,
} from "../../shared/map-data.js";
import { computeGpsRoute, parseNativeRoutePayload } from "../../shared/gps-router.js";

export { CITY_LANDMARKS, mapPctToWorld, worldToMapPct };

const MAP_STYLES = Object.freeze({
  postal: "./maps/map_postal.jpg",
  satelit: "./maps/map_satelit.jpg",
  atlas: "./maps/map_atlas.jpg",
});

function formatMoney(amount) {
  const num = parseInt(amount, 10) || 0;
  return "$" + num.toLocaleString("en-US");
}

export function initPauseMenu({ doc = document, win = window, bridge = null } = {}) {
  const api = bridge || { emitCef, isCefRuntime, onCef, simulateServerEvent };

  const playerNameEl = doc.getElementById("pausePlayerName");
  const playerIdEl = doc.getElementById("pausePlayerId");
  const cashEl = doc.getElementById("pauseCash");
  const bankEl = doc.getElementById("pauseBank");
  const jobEl = doc.getElementById("pauseJob");
  const locationEl = doc.getElementById("pauseLocation");
  const onlineEl = doc.getElementById("pauseOnline");
  const pingEl = doc.getElementById("pausePing");
  const serverInfoEl = doc.getElementById("pauseServerInfo");

  const btnResume = doc.getElementById("btnResume");
  const btnMap = doc.getElementById("btnMap");
  const btnSettings = doc.getElementById("btnSettings");
  const btnQuit = doc.getElementById("btnQuit");

  const mapPanel = doc.getElementById("mapPanel");
  const settingsPanel = doc.getElementById("settingsPanel");
  const quitModal = doc.getElementById("quitModal");

  const btnCloseMap = doc.getElementById("btnCloseMap");
  const btnExpandMap = doc.getElementById("btnExpandMap");
  const btnExitFullscreen = doc.getElementById("btnExitFullscreen");
  const btnCloseSettings = doc.getElementById("btnCloseSettings");
  const btnOpenHudSettings = doc.getElementById("btnOpenHudSettings");
  const btnOpenNativeSettings = doc.getElementById("btnOpenNativeSettings");
  const btnCancelQuit = doc.getElementById("btnCancelQuit");
  const btnConfirmQuit = doc.getElementById("btnConfirmQuit");

  const mapStage = doc.getElementById("mapStage");
  const mapCanvas = doc.getElementById("mapCanvas");
  const mapImage = doc.getElementById("mapImage");
  const mapRouteSvg = doc.getElementById("mapRouteSvg");
  const mapJobRouteOutline = doc.getElementById("mapJobRouteOutline");
  const mapJobRouteLine = doc.getElementById("mapJobRouteLine");
  const mapJobRouteBadge = doc.getElementById("mapJobRouteBadge");
  const mapRouteOutline = doc.getElementById("mapRouteOutline");
  const mapRouteLine = doc.getElementById("mapRouteLine");
  const mapRouteBadge = doc.getElementById("mapRouteBadge");
  const mapLandmarksLayer = doc.getElementById("mapLandmarksLayer");
  const mapPlayerMarker = doc.getElementById("mapPlayerMarker");
  const mapJobMarker = doc.getElementById("mapJobMarker");
  const mapWaypointMarker = doc.getElementById("mapWaypointMarker");
  const mapInfoCard = doc.getElementById("mapInfoCard");
  const mapInfoIcon = doc.getElementById("mapInfoIcon");
  const mapInfoTitle = doc.getElementById("mapInfoTitle");
  const mapInfoCategory = doc.getElementById("mapInfoCategory");
  const mapInfoMeta = doc.getElementById("mapInfoMeta");
  const mapInfoDesc = doc.getElementById("mapInfoDesc");
  const btnInfoClose = doc.getElementById("btnInfoClose");
  const btnInfoSetGps = doc.getElementById("btnInfoSetGps");
  const mapPreviewHint = doc.getElementById("mapPreviewHint");
  const mapFullscreenHints = doc.getElementById("mapFullscreenHints");
  const mapCoordsReadout = doc.getElementById("mapCoordsReadout");
  const legendCategories = doc.getElementById("legendCategories");
  const legendCount = doc.getElementById("legendCount");
  const landmarkList = doc.getElementById("landmarkList");
  const btnZoomIn = doc.getElementById("btnZoomIn");
  const btnZoomOut = doc.getElementById("btnZoomOut");
  const btnZoomReset = doc.getElementById("btnZoomReset");
  const btnClearGps = doc.getElementById("btnClearGps");
  const pauseToast = doc.getElementById("pauseToast");

  let activePanel = "none"; // "none" | "map" | "settings"
  let mapFullscreen = false;
  let activeCategory = "all";
  let selectedLandmark = null; // landmark currently highlighted / shown in Info Card
  let quitOpen = false;
  let infoOpen = false;
  let leaving = false;
  const root = doc.getElementById("pauseRoot");
  const cityInfo = doc.getElementById("cityInfo");
  function hideInfo() {
    infoOpen = false;
    if (cityInfo) cityInfo.hidden = true;
  }
  for (const button of doc.querySelectorAll?.("[data-info]") || []) {
    button.addEventListener("click", () => {
      const key = button.dataset.info;
      if (infoOpen && cityInfo.dataset.current === key) return hideInfo();
      infoOpen = true;
      cityInfo.dataset.current = key;
      cityInfo.querySelector("span").textContent = key === "discord" ? "discord.gg/EFUMv5xtbk"
        : key === "city" ? serverInfoEl.textContent : "EVOSTATE ROLEPLAY";
      cityInfo.hidden = false;
    });
  }
  function resume() {
    if (leaving) return;
    leaving = true;
    const send = () => api.emitCef("pause:resume");
    if (!doc.body) return send();
    root.classList.add("leaving");
    win.setTimeout(send, 260);
  }
  let lastEscAt = 0;
  let toastTimer = null;

  let playerCoords = { x: 1480.42, y: -1803.13 };
  let activeJobCp = null; // Kanal 1 (Kuning — Bus / Kurir / Disnaker / Faksi): { x, y, mode }
  let nativeJobRoute = null;
  let activeWaypoint = null; // Kanal 2 (Ungu — Waypoint Manual pemain): { x, y, label }
  let nativeWpRoute = null;
  let zoom = 1;
  let panX = 0;
  let panY = 0;
  let dragging = false;
  let dragMoved = false;
  let dragStartX = 0;
  let dragStartY = 0;
  let poiItems = []; // [{ el, lm }]

  function showToast(msg) {
    if (!pauseToast) return;
    pauseToast.textContent = String(msg || "");
    pauseToast.classList.add("is-visible");
    if (toastTimer) clearTimeout(toastTimer);
    toastTimer = setTimeout(() => pauseToast.classList.remove("is-visible"), 2600);
  }

  function updateMarkerScales() {
    const inv = 1 / Math.max(1, zoom);
    // Skala adaptif gaya GTA V: ringkas saat overview (zoom 1x), tajam saat zoom dekat
    const visualBoost = Math.min(1.06, 0.78 + (zoom - 1) * 0.2);
    const poiTf = `translate(-50%, -50%) scale(${(visualBoost * inv).toFixed(3)})`;
    const markerTf = `translate(-50%, -50%) scale(${inv.toFixed(3)})`;
    const showSubCluster = zoom >= 2.0;
    for (let i = 0; i < poiItems.length; i++) {
      const item = poiItems[i];
      const isSelected = Boolean(selectedLandmark && selectedLandmark.id === item.lm.id);
      const hiddenSub = Boolean(item.lm.subCluster && !showSubCluster && !isSelected);
      item.el.classList.toggle("hidden", hiddenSub);
      item.el.classList.toggle("is-selected", isSelected);
      item.el.style.transform = poiTf;
    }
    if (mapPlayerMarker) mapPlayerMarker.style.transform = markerTf;
    if (mapJobMarker) mapJobMarker.style.transform = markerTf;
    if (mapWaypointMarker) mapWaypointMarker.style.transform = markerTf;
    const outlineW = `${(1.25 * inv).toFixed(3)}`;
    const lineW = `${(0.74 * inv).toFixed(3)}`;
    if (mapJobRouteOutline) mapJobRouteOutline.style.strokeWidth = outlineW;
    if (mapJobRouteLine) mapJobRouteLine.style.strokeWidth = lineW;
    if (mapRouteOutline) mapRouteOutline.style.strokeWidth = outlineW;
    if (mapRouteLine) mapRouteLine.style.strokeWidth = lineW;
  }

  function applyMapTransform() {
    if (!mapCanvas) return;
    const maxOffset = ((zoom - 1) / 2) * 100;
    panX = Math.max(-maxOffset, Math.min(maxOffset, panX));
    panY = Math.max(-maxOffset, Math.min(maxOffset, panY));
    mapCanvas.style.transform = `translate(${panX.toFixed(2)}%, ${panY.toFixed(2)}%) scale(${zoom.toFixed(2)})`;
    updateMarkerScales();
  }

  function centerMapOnWorld(wx, wy, targetZoom = Math.max(zoom, 1.8)) {
    const pos = worldToMapPct(wx, wy);
    zoom = Math.max(1, Math.min(4.5, targetZoom));
    panX = (50 - pos.left) * zoom;
    panY = (50 - pos.top) * zoom;
    applyMapTransform();
  }

  function updatePlayerMarker() {
    if (!mapPlayerMarker) return;
    const pos = worldToMapPct(playerCoords.x, playerCoords.y);
    mapPlayerMarker.style.left = `${pos.left.toFixed(2)}%`;
    mapPlayerMarker.style.top = `${pos.top.toFixed(2)}%`;
    if (activeJobCp || activeWaypoint) {
      drawGpsRoute();
    }
    if (selectedLandmark) {
      updateInfoCardContent(selectedLandmark);
    }
  }

  function isMatchingNativeRoute(routeObj, target) {
    if (!routeObj || !target || routeObj.status !== "ok" || !Array.isArray(routeObj.points) || routeObj.points.length < 2) {
      return false;
    }
    return Math.hypot(routeObj.destX - target.x, routeObj.destY - target.y) <= 25;
  }

  function routePointsToSvg(points) {
    return points.map((pt) => {
      const pct = worldToMapPct(pt.x, pt.y);
      return `${pct.left.toFixed(2)},${pct.top.toFixed(2)}`;
    }).join(" ");
  }

  function drawGpsRoute() {
    let jobRouteObj = null;
    let wpRouteObj = null;

    // 1. Kanal Pekerjaan / Misi (Kuning — independen)
    if (activeJobCp) {
      const useNativeJob = isMatchingNativeRoute(nativeJobRoute, activeJobCp);
      jobRouteObj = useNativeJob
        ? nativeJobRoute
        : computeGpsRoute(playerCoords.x, playerCoords.y, activeJobCp.x, activeJobCp.y);
      const jobSvgPts = routePointsToSvg(jobRouteObj.points);
      if (mapJobRouteOutline) mapJobRouteOutline.setAttribute("points", jobSvgPts);
      if (mapJobRouteLine) mapJobRouteLine.setAttribute("points", jobSvgPts);
      if (mapJobRouteBadge) {
        mapJobRouteBadge.textContent = `Rute Kerja · ${formatDistanceMeters(jobRouteObj.distanceMeters)}`;
        mapJobRouteBadge.classList.remove("hidden");
      }
      if (mapJobMarker) {
        const pos = worldToMapPct(activeJobCp.x, activeJobCp.y);
        mapJobMarker.style.left = `${pos.left.toFixed(2)}%`;
        mapJobMarker.style.top = `${pos.top.toFixed(2)}%`;
        mapJobMarker.classList.remove("hidden");
      }
    } else {
      if (mapJobRouteOutline) mapJobRouteOutline.setAttribute("points", "");
      if (mapJobRouteLine) mapJobRouteLine.setAttribute("points", "");
      if (mapJobRouteBadge) mapJobRouteBadge.classList.add("hidden");
      if (mapJobMarker) mapJobMarker.classList.add("hidden");
    }

    // 2. Kanal Waypoint Manual (Ungu — independen, bisa tampil bersamaan dengan kuning)
    if (activeWaypoint) {
      const useNativeWp = isMatchingNativeRoute(nativeWpRoute, activeWaypoint);
      wpRouteObj = useNativeWp
        ? nativeWpRoute
        : computeGpsRoute(playerCoords.x, playerCoords.y, activeWaypoint.x, activeWaypoint.y);
      const wpSvgPts = routePointsToSvg(wpRouteObj.points);
      if (mapRouteOutline) mapRouteOutline.setAttribute("points", wpSvgPts);
      if (mapRouteLine) mapRouteLine.setAttribute("points", wpSvgPts);
      if (mapRouteBadge) {
        mapRouteBadge.textContent = `GPS · ${formatDistanceMeters(wpRouteObj.distanceMeters)}`;
        mapRouteBadge.classList.remove("hidden");
      }
      if (mapWaypointMarker) {
        const pos = worldToMapPct(activeWaypoint.x, activeWaypoint.y);
        mapWaypointMarker.style.left = `${pos.left.toFixed(2)}%`;
        mapWaypointMarker.style.top = `${pos.top.toFixed(2)}%`;
        mapWaypointMarker.classList.remove("hidden");
      }
    } else {
      if (mapRouteOutline) mapRouteOutline.setAttribute("points", "");
      if (mapRouteLine) mapRouteLine.setAttribute("points", "");
      if (mapRouteBadge) mapRouteBadge.classList.add("hidden");
      if (mapWaypointMarker) mapWaypointMarker.classList.add("hidden");
    }

    if (mapRouteSvg) {
      const anyActive = Boolean(activeJobCp || activeWaypoint);
      mapRouteSvg.classList.toggle("hidden", !anyActive);
    }

    updateMarkerScales();
    return wpRouteObj || jobRouteObj;
  }

  function updateInfoCardContent(lm) {
    if (!lm || !mapInfoCard) return;
    const meta = BLIP_TYPES[lm.type] || BLIP_TYPES.gov;
    const dist = Math.hypot(lm.x - playerCoords.x, lm.y - playerCoords.y);
    if (mapInfoIcon) {
      mapInfoIcon.textContent = "";
      mapInfoIcon.style.setProperty("--blip-bg", meta.bg);
      mapInfoIcon.appendChild(createBlipElement(doc, lm.type, 17));
    }
    if (mapInfoTitle) mapInfoTitle.textContent = lm.name;
    if (mapInfoCategory) mapInfoCategory.textContent = meta.label;
    if (mapInfoMeta) mapInfoMeta.textContent = `${lm.area} · ${formatDistanceMeters(dist)} dari posisi Anda`;
    if (mapInfoDesc) mapInfoDesc.textContent = lm.desc || "Lokasi layanan resmi EVOSTATE ROLEPLAY.";
  }

  function showLocationInfo(lm) {
    if (!lm) return;
    selectedLandmark = lm;
    updateInfoCardContent(lm);
    if (mapInfoCard) mapInfoCard.classList.remove("hidden");
    if (mapCoordsReadout) {
      const dist = formatDistanceMeters(Math.hypot(lm.x - playerCoords.x, lm.y - playerCoords.y));
      mapCoordsReadout.textContent = `${lm.name} (${dist}) · Klik 2x untuk pasang rute GPS`;
    }
    updateMarkerScales();
    renderLegendSelection();
  }

  function hideLocationInfo() {
    selectedLandmark = null;
    if (mapInfoCard) mapInfoCard.classList.add("hidden");
    updateMarkerScales();
    renderLegendSelection();
  }

  function renderLegendSelection() {
    if (!landmarkList || !Array.isArray(landmarkList.children)) return;
    for (let i = 0; i < landmarkList.children.length; i++) {
      const btn = landmarkList.children[i];
      if (!btn || typeof btn.getAttribute !== "function") continue;
      const id = btn.getAttribute("data-lm-id");
      btn.classList.toggle("is-selected", Boolean(selectedLandmark && selectedLandmark.id === id));
    }
  }

  function syncJobCpVisual(active, jx, jy, mode = "job", requestNative = false) {
    if (!active) {
      activeJobCp = null;
      nativeJobRoute = null;
      drawGpsRoute();
      return null;
    }
    const nx = Number(jx) || 0;
    const ny = Number(jy) || 0;
    if (nativeJobRoute && Math.hypot(nativeJobRoute.destX - nx, nativeJobRoute.destY - ny) > 25) {
      nativeJobRoute = null;
    }
    activeJobCp = { x: nx, y: ny, mode: mode === "race" ? "race" : "job" };
    if (requestNative && api.isCefRuntime()) {
      api.emitCef("gps:setTarget", nx, ny, activeJobCp.mode);
    }
    return drawGpsRoute();
  }

  function syncWaypointVisual(active, wx, wy, labelText = "", requestNative = false) {
    if (!active) {
      activeWaypoint = null;
      nativeWpRoute = null;
      drawGpsRoute();
      return null;
    }
    const nx = Number(wx) || 0;
    const ny = Number(wy) || 0;
    if (nativeWpRoute && Math.hypot(nativeWpRoute.destX - nx, nativeWpRoute.destY - ny) > 25) {
      nativeWpRoute = null;
    }
    activeWaypoint = { x: nx, y: ny, label: labelText || "" };
    if (requestNative && api.isCefRuntime()) {
      api.emitCef("gps:setTarget", nx, ny, "waypoint");
    }
    return drawGpsRoute();
  }

  function placeWaypoint(wx, wy, labelText = "") {
    nativeWpRoute = null;
    const route = syncWaypointVisual(true, wx, wy, labelText, true);
    const distLabel = route ? formatDistanceMeters(route.distanceMeters) : "";
    if (mapCoordsReadout) {
      mapCoordsReadout.textContent = labelText
        ? `Rute GPS ke ${labelText}${distLabel ? ` (${distLabel})` : ""}`
        : `Rute GPS di X: ${Number(wx).toFixed(1)}, Y: ${Number(wy).toFixed(1)}${distLabel ? ` (${distLabel})` : ""}`;
    }
    api.emitCef("pause:set_waypoint", Number(wx), Number(wy));
    showToast(labelText ? `Rute GPS ke ${labelText} (${distLabel || "aktif"})` : "Rute GPS dipasang di peta.");
  }

  function clearWaypoint() {
    // Hapus HANYA kanal Waypoint Manual (ungu) — JANGAN pernah menghapus Rute Pekerjaan (kuning)!
    syncWaypointVisual(false, 0, 0);
    if (mapCoordsReadout) {
      mapCoordsReadout.textContent = mapFullscreen
        ? "1x Klik ikon: Info lokasi · 2x Klik: Pasang GPS · Klik kanan: Hapus GPS"
        : "Klik peta untuk membuka Peta Penuh";
    }
    if (api.isCefRuntime()) {
      api.emitCef("gps:clearTarget", "waypoint");
    }
    api.emitCef("pause:clear_waypoint");
    showToast("Penanda & rute GPS biasa dibersihkan.");
  }

  function setMapFullscreen(enabled) {
    mapFullscreen = Boolean(enabled);
    doc.getElementById("pauseRoot")?.classList.toggle("map-expanded", mapFullscreen);
    if (mapPanel) mapPanel.classList.toggle("is-fullscreen", mapFullscreen);
    if (btnExpandMap) btnExpandMap.classList.toggle("hidden", mapFullscreen);
    if (btnExitFullscreen) btnExitFullscreen.classList.toggle("hidden", !mapFullscreen);
    if (btnCloseMap) btnCloseMap.classList.toggle("hidden", mapFullscreen);
    if (mapPreviewHint) mapPreviewHint.classList.toggle("hidden", mapFullscreen);
    if (mapFullscreenHints) mapFullscreenHints.classList.toggle("hidden", !mapFullscreen);
    if (!mapFullscreen) {
      hideLocationInfo();
    }
    if (mapCoordsReadout && !activeWaypoint) {
      mapCoordsReadout.textContent = mapFullscreen
        ? "1x Klik ikon: Info lokasi · 2x Klik: Pasang GPS · Klik kanan: Hapus GPS"
        : "Klik peta untuk membuka Peta Penuh";
    }
    if (mapFullscreen) {
      centerMapOnWorld(playerCoords.x, playerCoords.y, Math.max(zoom, 1.55));
    } else {
      zoom = 1.25;
      centerMapOnWorld(playerCoords.x, playerCoords.y, 1.25);
    }
  }

  function setPanel(name) {
    hideInfo();
    root?.classList.toggle("has-panel", name !== "none");
    activePanel = name;
    if (name !== "map" && mapFullscreen) {
      setMapFullscreen(false);
    }
    if (mapPanel) mapPanel.classList.toggle("hidden", name !== "map");
    if (settingsPanel) settingsPanel.classList.toggle("hidden", name !== "settings");
    if (btnMap) btnMap.classList.toggle("is-active", name === "map");
    if (btnSettings) btnSettings.classList.toggle("is-active", name === "settings");
  }

  function setQuitModal(open) {
    hideInfo();
    quitOpen = Boolean(open);
    if (doc.body) {
      for (const layer of doc.querySelectorAll(".tuff-pause-left,.tuff-pause-right")) layer.inert = quitOpen;
    }
    if (quitModal) quitModal.classList.toggle("hidden", !quitOpen);
    (quitOpen ? btnCancelQuit : btnQuit)?.focus?.();
  }

  function handleEscapeAction() {
    const now = Date.now();
    if (now - lastEscAt < 180) return;
    lastEscAt = now;

    if (quitOpen) {
      setQuitModal(false);
      return;
    }
    if (infoOpen) return hideInfo();
    if (mapFullscreen) {
      setMapFullscreen(false);
      return;
    }
    if (activePanel !== "none") {
      setPanel("none");
      return;
    }
    resume();
  }

  function renderCategoryTabs() {
    if (!legendCategories) return;
    legendCategories.textContent = "";
    for (const cat of BLIP_CATEGORIES) {
      const btn = doc.createElement("button");
      btn.type = "button";
      btn.className = cat.key === activeCategory ? "tuff-cat-chip is-active" : "tuff-cat-chip";
      btn.textContent = cat.label;
      btn.setAttribute("data-legend-cat", cat.key);
      btn.addEventListener("click", () => {
        activeCategory = cat.key;
        renderCategoryTabs();
        renderLegendList();
      });
      legendCategories.appendChild(btn);
    }
  }

  function renderMapBlips() {
    if (!mapLandmarksLayer) return;
    mapLandmarksLayer.textContent = "";
    poiItems = [];
    for (const lm of CITY_LANDMARKS) {
      const meta = BLIP_TYPES[lm.type] || BLIP_TYPES.gov;
      const pos = worldToMapPct(lm.x, lm.y);
      const dot = doc.createElement("span");
      dot.className = lm.major ? "tuff-map-poi" : "tuff-map-poi is-minor";
      dot.style.setProperty("--blip-bg", meta.bg);
      dot.style.left = `${pos.left.toFixed(2)}%`;
      dot.style.top = `${pos.top.toFixed(2)}%`;
      dot.setAttribute("data-lm-id", lm.id);
      dot.title = `${lm.name} (${lm.area})`;
      dot.appendChild(createBlipElement(doc, lm.type, lm.major ? 10.5 : 8.2));

      // 1 Klik = tampilkan Info Card lokasi (TIDAK memasang GPS)
      dot.addEventListener("click", (ev) => {
        if (ev && typeof ev.stopPropagation === "function") ev.stopPropagation();
        if (!mapFullscreen) {
          setMapFullscreen(true);
        }
        showLocationInfo(lm);
      });

      // 2 Klik (Double Click) = pasang Waypoint GPS & rute ungu
      dot.addEventListener("dblclick", (ev) => {
        if (ev && typeof ev.stopPropagation === "function") ev.stopPropagation();
        if (!mapFullscreen) {
          setMapFullscreen(true);
        }
        showLocationInfo(lm);
        placeWaypoint(lm.x, lm.y, lm.name);
      });

      mapLandmarksLayer.appendChild(dot);
      poiItems.push({ el: dot, lm });
    }
    updateMarkerScales();
  }

  function renderLegendList() {
    if (!landmarkList) return;
    landmarkList.textContent = "";

    const filtered = CITY_LANDMARKS.filter((lm) => {
      if (activeCategory === "all") return true;
      const meta = BLIP_TYPES[lm.type];
      return meta && meta.category === activeCategory;
    })
      .map((lm) => ({
        ...lm,
        dist: Math.hypot(lm.x - playerCoords.x, lm.y - playerCoords.y),
      }))
      .sort((a, b) => a.dist - b.dist);

    if (legendCount) legendCount.textContent = String(filtered.length);

    for (const lm of filtered) {
      const meta = BLIP_TYPES[lm.type] || BLIP_TYPES.gov;
      const btn = doc.createElement("button");
      btn.type = "button";
      btn.className = selectedLandmark && selectedLandmark.id === lm.id
        ? "tuff-landmark-btn is-selected"
        : "tuff-landmark-btn";
      btn.setAttribute("data-lm-id", lm.id);

      const icWrap = doc.createElement("span");
      icWrap.className = "tuff-lm-icon";
      icWrap.style.setProperty("--blip-bg", meta.bg);
      icWrap.appendChild(createBlipElement(doc, lm.type, 13));

      const copy = doc.createElement("span");
      copy.className = "tuff-lm-copy";
      const strong = doc.createElement("strong");
      strong.textContent = lm.name;
      const sub = doc.createElement("span");
      sub.textContent = lm.area;
      copy.append(strong, sub);

      const distEl = doc.createElement("span");
      distEl.className = "tuff-lm-dist";
      distEl.textContent = formatDistanceMeters(lm.dist);

      btn.append(icWrap, copy, distEl);

      // 1 Klik Legend = fokus kamera ke lokasi & tampilkan Info Card (TIDAK memasang GPS)
      btn.addEventListener("click", () => {
        if (!mapFullscreen) {
          setMapFullscreen(true);
        }
        showLocationInfo(lm);
        centerMapOnWorld(lm.x, lm.y, Math.max(zoom, 2.3));
      });

      // 2 Klik Legend = fokus kamera + pasang Waypoint GPS & rute ungu
      btn.addEventListener("dblclick", () => {
        if (!mapFullscreen) {
          setMapFullscreen(true);
        }
        showLocationInfo(lm);
        centerMapOnWorld(lm.x, lm.y, Math.max(zoom, 2.4));
        placeWaypoint(lm.x, lm.y, lm.name);
      });

      landmarkList.appendChild(btn);
    }
  }

  // Navigasi Utama
  if (btnResume) {
    btnResume.addEventListener("click", resume);
  }
  if (btnMap) {
    btnMap.addEventListener("click", () => {
      const next = activePanel === "map" ? "none" : "map";
      setPanel(next);
      if (next === "map") {
        updatePlayerMarker();
        renderLegendList();
        centerMapOnWorld(playerCoords.x, playerCoords.y, 1.35);
      }
    });
  }
  const modes = [0, 1, 2].map(i => doc.getElementById("voiceMode" + i));
  const mute = doc.getElementById("voiceMute");
  const change = initPreferences(doc, win, api);
  const tabs = ["general", "display", "audio", "keys", "voice"];
  for (const tab of tabs) {
    doc.getElementById(tab + "Tab")?.addEventListener("click", () => {
      for (const name of tabs) {
        doc.getElementById(name + "Tab")?.setAttribute("aria-pressed", String(tab === name));
        doc.getElementById(name + "Settings")?.classList.toggle("hidden", tab !== name);
      }
      change?.(tab);
      if (tab === "voice") api.emitCef("pause:voice", -1);
    });
  }
  modes.forEach((button, i) => button?.addEventListener("click", () => api.emitCef("pause:voice", i)));
  doc.getElementById("retryVoice")?.addEventListener("click", () => api.emitCef("pause:voice", -1));
  mute?.addEventListener("click", () => api.emitCef("pause:voice", 3));
  api.onCef("pause:voiceState", (status, mode, muted, talking) => {
    const retry = doc.getElementById("retryVoice");
    if (retry) retry.hidden = status === 2;
    mute.disabled = status !== 2;
    modes.forEach((button, i) => {
      button.disabled = mute.disabled;
      button.setAttribute("aria-pressed", String(i === mode));
    });
    mute.textContent = muted ? "Aktifkan mikrofon" : "Bisukan mikrofon";
    doc.getElementById("voiceStatus").textContent = status === 0 ? "SampVoice tidak terhubung. Periksa sampvoice.asi di folder GTA lalu mulai ulang game."
      : status === 1 ? "SampVoice terhubung, mikrofon tidak terdeteksi"
      : muted ? "Mikrofon dibisukan" : talking ? "Sedang bicara" : "Mikrofon siap · Push to Talk";
  });

  if (btnSettings) {
    btnSettings.addEventListener("click", () => {
      setPanel(activePanel === "settings" ? "none" : "settings");
    });
  }
  if (btnQuit) {
    btnQuit.addEventListener("click", () => setQuitModal(true));
  }

  if (btnCloseMap) btnCloseMap.addEventListener("click", () => setPanel("none"));
  if (btnExpandMap) btnExpandMap.addEventListener("click", () => setMapFullscreen(true));
  if (btnExitFullscreen) btnExitFullscreen.addEventListener("click", () => setMapFullscreen(false));
  if (btnCloseSettings) btnCloseSettings.addEventListener("click", () => setPanel("none"));

  if (btnInfoClose) {
    btnInfoClose.addEventListener("click", (ev) => {
      if (ev && typeof ev.stopPropagation === "function") ev.stopPropagation();
      hideLocationInfo();
    });
  }
  if (btnInfoSetGps) {
    btnInfoSetGps.addEventListener("click", (ev) => {
      if (ev && typeof ev.stopPropagation === "function") ev.stopPropagation();
      if (selectedLandmark) {
        placeWaypoint(selectedLandmark.x, selectedLandmark.y, selectedLandmark.name);
      }
    });
  }
  if (mapInfoCard) {
    mapInfoCard.addEventListener("click", (ev) => {
      if (ev && typeof ev.stopPropagation === "function") ev.stopPropagation();
    });
    mapInfoCard.addEventListener("dblclick", (ev) => {
      if (ev && typeof ev.stopPropagation === "function") ev.stopPropagation();
    });
  }

  if (btnOpenHudSettings) {
    btnOpenHudSettings.addEventListener("click", () => {
      api.emitCef("pause:open_hud_settings");
    });
  }
  if (btnOpenNativeSettings) {
    btnOpenNativeSettings.addEventListener("click", () => {
      api.emitCef("pause:native_settings");
    });
  }

  if (btnCancelQuit) btnCancelQuit.addEventListener("click", () => setQuitModal(false));
  if (btnConfirmQuit) {
    btnConfirmQuit.addEventListener("click", () => {
      btnConfirmQuit.disabled = true;
      api.emitCef("pause:quit");
    });
  }
  if (quitModal) {
    quitModal.addEventListener("click", (ev) => {
      if (ev.target === quitModal) setQuitModal(false);
    });
  }

  // Layer Switcher Peta (Sinkron 2-arah dengan CEF Minimap & /hudsettings)
  function applyMapStyle(styleKey, notifyServer = false) {
    const cleanKey = Object.prototype.hasOwnProperty.call(MAP_STYLES, styleKey) ? styleKey : "postal";
    if (mapImage) mapImage.src = MAP_STYLES[cleanKey];
    if (typeof doc.querySelectorAll === "function") {
      doc.querySelectorAll("[data-map-style]").forEach((b) => {
        b.classList.toggle("is-active", b.getAttribute("data-map-style") === cleanKey);
      });
    }
    try {
      if (win && win.localStorage) {
        win.localStorage.setItem(MAP_STYLE_STORAGE_KEY, cleanKey);
      }
    } catch {
      // Abaikan
    }
    if (notifyServer) {
      api.emitCef("map:setStyle", cleanKey);
    }
  }

  if (typeof doc.querySelectorAll === "function") {
    doc.querySelectorAll("[data-map-style]").forEach((btn) => {
      btn.addEventListener("click", () => {
        const styleKey = btn.getAttribute("data-map-style");
        if (!styleKey || !Object.prototype.hasOwnProperty.call(MAP_STYLES, styleKey)) return;
        applyMapStyle(styleKey, true);
      });
    });
  }

  try {
    const savedStyle = win && win.localStorage ? win.localStorage.getItem(MAP_STYLE_STORAGE_KEY) : null;
    if (savedStyle && Object.prototype.hasOwnProperty.call(MAP_STYLES, savedStyle)) {
      applyMapStyle(savedStyle, false);
    }
  } catch {
    // Abaikan
  }

  // Zoom & Pan Peta
  if (btnZoomIn) {
    btnZoomIn.addEventListener("click", (ev) => {
      if (ev && typeof ev.stopPropagation === "function") ev.stopPropagation();
      zoom = Math.min(4.5, zoom + 0.45);
      applyMapTransform();
    });
  }
  if (btnZoomOut) {
    btnZoomOut.addEventListener("click", (ev) => {
      if (ev && typeof ev.stopPropagation === "function") ev.stopPropagation();
      zoom = Math.max(1, zoom - 0.45);
      if (zoom === 1) {
        panX = 0;
        panY = 0;
      }
      applyMapTransform();
    });
  }
  if (btnZoomReset) {
    btnZoomReset.addEventListener("click", (ev) => {
      if (ev && typeof ev.stopPropagation === "function") ev.stopPropagation();
      centerMapOnWorld(playerCoords.x, playerCoords.y, mapFullscreen ? 2.0 : 1.5);
    });
  }
  if (btnClearGps) {
    btnClearGps.addEventListener("click", () => clearWaypoint());
  }

  if (mapStage && mapCanvas) {
    mapStage.addEventListener("mousedown", (ev) => {
      if (ev.button !== 0 || !mapFullscreen) return;
      dragging = true;
      dragMoved = false;
      dragStartX = ev.clientX;
      dragStartY = ev.clientY;
    });

    if (typeof win.addEventListener === "function") {
      win.addEventListener("mousemove", (ev) => {
        if (!dragging || !mapFullscreen || zoom <= 1) return;
        const rect = mapStage.getBoundingClientRect();
        if (!rect.width || !rect.height) return;
        const dx = ev.clientX - dragStartX;
        const dy = ev.clientY - dragStartY;
        if (Math.abs(dx) > 4 || Math.abs(dy) > 4) dragMoved = true;
        dragStartX = ev.clientX;
        dragStartY = ev.clientY;
        panX += (dx / rect.width) * 100;
        panY += (dy / rect.height) * 100;
        applyMapTransform();
      });

      win.addEventListener("mouseup", () => {
        dragging = false;
      });
    }

    // 1 Klik pada stage: di Pratinjau -> buka Fullscreen; di Fullscreen -> tutup Info Card (TIDAK pasang GPS)
    mapStage.addEventListener("click", (ev) => {
      if (!mapFullscreen) {
        setMapFullscreen(true);
        return;
      }
      if (dragMoved) {
        dragMoved = false;
        return;
      }
      if (selectedLandmark) {
        hideLocationInfo();
      }
      const rect = mapCanvas.getBoundingClientRect();
      if (!rect.width || !rect.height) return;
      const leftPct = ((ev.clientX - rect.left) / rect.width) * 100;
      const topPct = ((ev.clientY - rect.top) / rect.height) * 100;
      const world = mapPctToWorld(leftPct, topPct);
      if (mapCoordsReadout) {
        mapCoordsReadout.textContent = `Koordinat X: ${world.x.toFixed(1)}, Y: ${world.y.toFixed(1)} · Klik 2x untuk pasang GPS`;
      }
    });

    // 2 Klik (Double Click) di titik mana pun pada Peta Fullscreen -> pasang Waypoint GPS & rute ungu
    mapStage.addEventListener("dblclick", (ev) => {
      if (!mapFullscreen) {
        setMapFullscreen(true);
        return;
      }
      const rect = mapCanvas.getBoundingClientRect();
      if (!rect.width || !rect.height) return;
      const leftPct = ((ev.clientX - rect.left) / rect.width) * 100;
      const topPct = ((ev.clientY - rect.top) / rect.height) * 100;
      const world = mapPctToWorld(leftPct, topPct);
      placeWaypoint(world.x, world.y);
    });

    mapStage.addEventListener("contextmenu", (ev) => {
      if (ev && typeof ev.preventDefault === "function") ev.preventDefault();
      if (mapFullscreen && activeWaypoint) {
        clearWaypoint();
      }
    });

    mapStage.addEventListener("wheel", (ev) => {
      if (!mapFullscreen) return;
      ev.preventDefault();
      const delta = ev.deltaY < 0 ? 0.3 : -0.3;
      zoom = Math.max(1, Math.min(4.5, zoom + delta));
      if (zoom === 1) {
        panX = 0;
        panY = 0;
      }
      applyMapTransform();
    }, { passive: false });
  }

  // Listener ESC (Quit Modal -> Exit Fullscreen Map -> Close Panel -> Resume Game)
  api.onCef("cef:escape_menu", () => {
    handleEscapeAction();
  });

  if (typeof win.addEventListener === "function") {
    win.addEventListener("keydown", (ev) => {
      if (quitOpen && ev.key === "Tab") {
        ev.preventDefault();
        (doc.activeElement === btnCancelQuit ? btnConfirmQuit : btnCancelQuit)?.focus?.();
        return;
      }
      if (ev.key === "Escape" && !ev.repeat) {
        ev.preventDefault();
        handleEscapeAction();
      }
    });
  }

  // Sinkronisasi state real-time dari server Pawn
  api.onCef("pause:state", (rawJson) => {
    let data = null;
    try {
      data = typeof rawJson === "string" ? JSON.parse(rawJson) : rawJson;
    } catch {
      return;
    }
    if (!data || typeof data !== "object") return;

    if (playerNameEl && data.name) playerNameEl.textContent = String(data.name);
    if (playerIdEl && typeof data.id !== "undefined") playerIdEl.textContent = `ID ${parseInt(data.id, 10) || 0}`;
    if (cashEl && typeof data.cash !== "undefined") cashEl.textContent = formatMoney(data.cash);
    if (bankEl && typeof data.bank !== "undefined") bankEl.textContent = formatMoney(data.bank);
    if (jobEl && data.job) jobEl.textContent = String(data.job);
    if (locationEl && data.location) locationEl.textContent = String(data.location);
    if (onlineEl && typeof data.online !== "undefined") {
      const online = Math.max(0, parseInt(data.online, 10) || 0);
      const maxP = Math.max(1, parseInt(data.maxPlayers, 10) || 100);
      onlineEl.textContent = `${online} / ${maxP}`;
    }
    if (pingEl && typeof data.ping !== "undefined") {
      pingEl.textContent = `${Math.max(0, parseInt(data.ping, 10) || 0)} ms`;
    }
    const clock = doc.getElementById("serverTime");
    if (clock && data.time) clock.textContent = data.time;
    if (serverInfoEl && data.serverAddress) {
      serverInfoEl.textContent = `EVOSTATE ROLEPLAY · ${String(data.serverAddress)}`;
    }
    if (typeof data.x !== "undefined" && typeof data.y !== "undefined") {
      playerCoords = { x: Number(data.x) || 0, y: Number(data.y) || 0 };
      updatePlayerMarker();
      if (activePanel === "map") {
        renderLegendList();
      }
    }
    if (typeof data.mapStyle === "string" && data.mapStyle) {
      applyMapStyle(data.mapStyle, false);
    }
    if (typeof data.jobCpActive === "boolean") {
      const jobKind = parseInt(data.jobCpKind, 10) || 3;
      syncJobCpVisual(data.jobCpActive, Number(data.jobCpX) || 0, Number(data.jobCpY) || 0, jobKind === 2 ? "race" : "job", data.jobCpActive);
    }
    if (typeof data.wpActive === "boolean") {
      syncWaypointVisual(data.wpActive, Number(data.wpX) || 0, Number(data.wpY) || 0, activeWaypoint ? activeWaypoint.label : "", data.wpActive);
    } else if (typeof data.cpActive === "boolean") {
      const cpKind = parseInt(data.cpKind, 10) || 1;
      if (cpKind === 2 || cpKind === 3) {
        syncJobCpVisual(data.cpActive, Number(data.cpX) || 0, Number(data.cpY) || 0, cpKind === 2 ? "race" : "job", data.cpActive);
      } else {
        syncWaypointVisual(data.cpActive, Number(data.cpX) || 0, Number(data.cpY) || 0, "", data.cpActive);
      }
    }
  });

  api.onCef("map:style", (styleKey) => {
    if (typeof styleKey === "string") applyMapStyle(styleKey, false);
  });

  api.onCef("pause:jobCp", (rawPayload) => {
    if (typeof rawPayload !== "string") return;
    const parts = rawPayload.split("|");
    const active = parts[0] === "1" || parts[0] === "true";
    const jx = parts.length >= 2 ? parseFloat(parts[1]) : 0;
    const jy = parts.length >= 3 ? parseFloat(parts[2]) : 0;
    const kind = parts.length >= 4 ? parseInt(parts[3], 10) : 3;
    syncJobCpVisual(active, jx, jy, kind === 2 ? "race" : "job", active);
  });

  api.onCef("pause:waypoint", (rawPayload) => {
    if (typeof rawPayload !== "string") return;
    const parts = rawPayload.split("|");
    const active = parts[0] === "1" || parts[0] === "true";
    const wx = parts.length >= 2 ? parseFloat(parts[1]) : 0;
    const wy = parts.length >= 3 ? parseFloat(parts[2]) : 0;
    syncWaypointVisual(active, wx, wy, activeWaypoint ? activeWaypoint.label : "", active);
  });

  // Backwards-compat event router
  api.onCef("pause:checkpoint", (rawPayload) => {
    if (typeof rawPayload !== "string") return;
    const parts = rawPayload.split("|");
    const active = parts[0] === "1" || parts[0] === "true";
    const wx = parts.length >= 2 ? parseFloat(parts[1]) : 0;
    const wy = parts.length >= 3 ? parseFloat(parts[2]) : 0;
    const kind = parts.length >= 4 ? parseInt(parts[3], 10) : 1;
    if (kind === 2 || kind === 3) {
      syncJobCpVisual(active, wx, wy, kind === 2 ? "race" : "job", active);
    } else {
      syncWaypointVisual(active, wx, wy, "", active);
    }
  });

  // Terima hasil pathfinding jalan asli GTA:SA (CThePaths::DoPathSearch) dari client.dll per kanal
  api.onCef("gps:nativeRoute", (rawPayload) => {
    const parsed = parseNativeRoutePayload(rawPayload);
    if (!parsed) return;

    if (parsed.status === "clear") {
      if (parsed.channel === "job" || parsed.channel === "all") {
        nativeJobRoute = null;
        if (parsed.channel === "job") activeJobCp = null;
      }
      if (parsed.channel === "waypoint" || parsed.channel === "all") {
        nativeWpRoute = null;
        if (parsed.channel === "waypoint") activeWaypoint = null;
      }
      drawGpsRoute();
      return;
    }

    if (parsed.status === "fallback") {
      if (parsed.channel === "job") nativeJobRoute = null;
      else nativeWpRoute = null;
      drawGpsRoute();
      return;
    }

    if (parsed.status === "ok") {
      if (parsed.channel === "job") {
        nativeJobRoute = parsed;
        if (!activeJobCp) {
          activeJobCp = { x: parsed.destX, y: parsed.destY, mode: parsed.mode || "job" };
        }
        drawGpsRoute();
      } else {
        nativeWpRoute = parsed;
        if (!activeWaypoint) {
          activeWaypoint = { x: parsed.destX, y: parsed.destY, label: "" };
        }
        drawGpsRoute();
        if (isMatchingNativeRoute(nativeWpRoute, activeWaypoint) && mapCoordsReadout) {
          const distLabel = formatDistanceMeters(nativeWpRoute.distanceMeters);
          mapCoordsReadout.textContent = activeWaypoint.label
            ? `Rute GPS ke ${activeWaypoint.label} (${distLabel})`
            : `Rute GPS di X: ${activeWaypoint.x.toFixed(1)}, Y: ${activeWaypoint.y.toFixed(1)} (${distLabel})`;
        }
      }
    }
  });

  renderCategoryTabs();
  renderMapBlips();
  renderLegendList();
  updatePlayerMarker();

  if (!api.isCefRuntime()) {
    api.simulateServerEvent("pause:state", JSON.stringify({
      name: "Budi_Santoso",
      id: 7,
      cash: 12500,
      bank: 84500,
      job: "SAPD · Komandan",
      location: "Pershing Square, Los Santos",
      online: 48,
      maxPlayers: 100,
      ping: 22,
      x: 1480.42,
      y: -1803.13,
      serverAddress: "127.0.0.1:7777",
      cpActive: true,
      cpX: 397.75,
      cpY: -1329.15,
    }));
  } else {
    api.emitCef("pause:ui_ready");
  }

  return {
    setPanel,
    setMapFullscreen,
    setQuitModal,
    handleEscapeAction,
    showLocationInfo,
    hideLocationInfo,
    placeWaypoint,
    clearWaypoint,
  };
}

if (typeof document !== "undefined" && document.getElementById("pauseRoot")) {
  initPauseMenu();
}
