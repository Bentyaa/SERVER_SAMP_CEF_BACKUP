/**
 * GPS Road-Network Pathfinding (A* dengan Binary Min-Heap + Spatial Grid Edge-Snapping)
 * Memakai graf jalan raya asli GTA San Andreas (4.026 node persimpangan & 4.834 ruas jalan
 * diekstrak dari NODES0..NODES63.DAT) sehingga rute GPS ungu (#a855f7) mengikuti kontur jalan
 * dan belokan 90 derajat secara akurat tanpa memotong gedung.
 */
import { ROAD_NODES_XY, ROAD_EDGES_AB } from "./road-graph-data.js";

const NODE_COUNT = ROAD_NODES_XY.length >> 1;
const EDGE_COUNT = ROAD_EDGES_AB.length >> 1;

// Precompute adjacency list memakai typed offset arrays agar bebas GC & super cepat
const ADJ = Array.from({ length: NODE_COUNT }, () => []);
const SEG_A = new Uint16Array(EDGE_COUNT);
const SEG_B = new Uint16Array(EDGE_COUNT);

// Spatial grid 20x20 (sel 300m x 300m di dunia -3000..+3000) untuk edge-snapping instan (< 0.05ms)
const GRID_DIM = 20;
const GRID_CELL = 6000 / GRID_DIM; // 300m
const GRID_BUCKETS = Array.from({ length: GRID_DIM * GRID_DIM }, () => []);

function gridCoord(v) {
  const c = Math.floor((v + 3000) / GRID_CELL);
  return c < 0 ? 0 : (c >= GRID_DIM ? GRID_DIM - 1 : c);
}

for (let i = 0; i < EDGE_COUNT; i++) {
  const a = ROAD_EDGES_AB[i * 2];
  const b = ROAD_EDGES_AB[i * 2 + 1];
  const ax = ROAD_NODES_XY[a * 2];
  const ay = ROAD_NODES_XY[a * 2 + 1];
  const bx = ROAD_NODES_XY[b * 2];
  const by = ROAD_NODES_XY[b * 2 + 1];
  const cost = Math.hypot(bx - ax, by - ay);

  ADJ[a].push(b, cost);
  ADJ[b].push(a, cost);
  SEG_A[i] = a;
  SEG_B[i] = b;

  const minGx = gridCoord(Math.min(ax, bx));
  const maxGx = gridCoord(Math.max(ax, bx));
  const minGy = gridCoord(Math.min(ay, by));
  const maxGy = gridCoord(Math.max(ay, by));
  for (let gx = minGx; gx <= maxGx; gx++) {
    for (let gy = minGy; gy <= maxGy; gy++) {
      GRID_BUCKETS[gy * GRID_DIM + gx].push(i);
    }
  }
}

// Reusable typed scratch buffers untuk A* (0 alokasi ulang per pencarian rute)
const TOTAL_NODES = NODE_COUNT + 2;
const S_ID = NODE_COUNT;
const E_ID = NODE_COUNT + 1;
const gScore = new Float32Array(TOTAL_NODES);
const fScore = new Float32Array(TOTAL_NODES);
const cameFrom = new Int32Array(TOTAL_NODES);
const stamp = new Uint32Array(TOTAL_NODES);
const closedStamp = new Uint32Array(TOTAL_NODES);
let searchGen = 0;

// Binary Min-Heap ringan untuk open set A*
const heapNode = new Int32Array(TOTAL_NODES + 16);
const heapF = new Float32Array(TOTAL_NODES + 16);
let heapSize = 0;

function heapClear() {
  heapSize = 0;
}

function heapPush(node, f) {
  let i = heapSize++;
  while (i > 0) {
    const p = (i - 1) >> 1;
    if (heapF[p] <= f) break;
    heapNode[i] = heapNode[p];
    heapF[i] = heapF[p];
    i = p;
  }
  heapNode[i] = node;
  heapF[i] = f;
}

function heapPop() {
  const top = heapNode[0];
  const lastN = heapNode[--heapSize];
  const lastF = heapF[heapSize];
  if (heapSize > 0) {
    let i = 0;
    const half = heapSize >> 1;
    while (i < half) {
      let c = (i << 1) + 1;
      const r = c + 1;
      if (r < heapSize && heapF[r] < heapF[c]) c = r;
      if (lastF <= heapF[c]) break;
      heapNode[i] = heapNode[c];
      heapF[i] = heapF[c];
      i = c;
    }
    heapNode[i] = lastN;
    heapF[i] = lastF;
  }
  return top;
}

function projectPointToSegment(px, py, ax, ay, bx, by) {
  const vx = bx - ax;
  const vy = by - ay;
  const lenSq = vx * vx + vy * vy;
  if (lenSq < 1e-6) {
    return { x: ax, y: ay, t: 0, distSq: (px - ax) * (px - ax) + (py - ay) * (py - ay) };
  }
  let t = ((px - ax) * vx + (py - ay) * vy) / lenSq;
  if (t < 0) t = 0;
  else if (t > 1) t = 1;
  const qx = ax + vx * t;
  const qy = ay + vy * t;
  const dx = px - qx;
  const dy = py - qy;
  return { x: qx, y: qy, t, distSq: dx * dx + dy * dy };
}

function snapToRoadNetwork(wx, wy) {
  const gx0 = gridCoord(wx);
  const gy0 = gridCoord(wy);

  let best = null;

  // Cari di radius sel 3x3 (<= 300m..600m) terlebih dulu, perluas bila di area hutan/laut
  for (let rad = 1; rad <= 3; rad++) {
    const minX = Math.max(0, gx0 - rad);
    const maxX = Math.min(GRID_DIM - 1, gx0 + rad);
    const minY = Math.max(0, gy0 - rad);
    const maxY = Math.min(GRID_DIM - 1, gy0 + rad);
    for (let gx = minX; gx <= maxX; gx++) {
      for (let gy = minY; gy <= maxY; gy++) {
        const bucket = GRID_BUCKETS[gy * GRID_DIM + gx];
        for (let k = 0; k < bucket.length; k++) {
          const segIdx = bucket[k];
          const a = SEG_A[segIdx];
          const b = SEG_B[segIdx];
          const proj = projectPointToSegment(
            wx,
            wy,
            ROAD_NODES_XY[a * 2],
            ROAD_NODES_XY[a * 2 + 1],
            ROAD_NODES_XY[b * 2],
            ROAD_NODES_XY[b * 2 + 1]
          );
          if (!best || proj.distSq < best.distSq) {
            best = { segIdx, a, b, x: proj.x, y: proj.y, t: proj.t, distSq: proj.distSq };
          }
        }
      }
    }
    if (best && best.distSq <= (rad * GRID_CELL) * (rad * GRID_CELL)) {
      return best;
    }
  }

  // Fallback scan penuh bila titik jauh di luar area jalan utama
  if (!best) {
    for (let segIdx = 0; segIdx < EDGE_COUNT; segIdx++) {
      const a = SEG_A[segIdx];
      const b = SEG_B[segIdx];
      const proj = projectPointToSegment(
        wx,
        wy,
        ROAD_NODES_XY[a * 2],
        ROAD_NODES_XY[a * 2 + 1],
        ROAD_NODES_XY[b * 2],
        ROAD_NODES_XY[b * 2 + 1]
      );
      if (!best || proj.distSq < best.distSq) {
        best = { segIdx, a, b, x: proj.x, y: proj.y, t: proj.t, distSq: proj.distSq };
      }
    }
  }
  return best;
}

function polylineDistance(points) {
  let total = 0;
  for (let i = 1; i < points.length; i++) {
    total += Math.hypot(points[i].x - points[i - 1].x, points[i].y - points[i - 1].y);
  }
  return total;
}

function pushUniquePoint(arr, x, y) {
  if (arr.length > 0) {
    const last = arr[arr.length - 1];
    if (Math.hypot(last.x - x, last.y - y) < 1.5) return;
  }
  arr.push({ x, y });
}

/**
 * Hitung rute GPS terpendek mengikuti jaringan jalan raya asli San Andreas (A*).
 * @param {number} startX
 * @param {number} startY
 * @param {number} endX
 * @param {number} endY
 * @returns {{ points: Array<{x:number,y:number}>, distanceMeters: number }}
 */
export function computeGpsRoute(startX, startY, endX, endY) {
  const sx = Number(startX) || 0;
  const sy = Number(startY) || 0;
  const ex = Number(endX) || 0;
  const ey = Number(endY) || 0;

  const directDist = Math.hypot(ex - sx, ey - sy);
  if (directDist < 32) {
    return { points: [{ x: sx, y: sy }, { x: ex, y: ey }], distanceMeters: directDist };
  }

  const snapStart = snapToRoadNetwork(sx, sy);
  const snapEnd = snapToRoadNetwork(ex, ey);
  if (!snapStart || !snapEnd) {
    return { points: [{ x: sx, y: sy }, { x: ex, y: ey }], distanceMeters: directDist };
  }

  // Jika keduanya berada pada segmen jalan yang sama
  if (snapStart.segIdx === snapEnd.segIdx) {
    const pts = [];
    pushUniquePoint(pts, sx, sy);
    if (Math.sqrt(snapStart.distSq) > 6) pushUniquePoint(pts, snapStart.x, snapStart.y);
    if (Math.sqrt(snapEnd.distSq) > 6) pushUniquePoint(pts, snapEnd.x, snapEnd.y);
    pushUniquePoint(pts, ex, ey);
    return { points: pts, distanceMeters: polylineDistance(pts) };
  }

  // Mulai generasi pencarian baru (0 reset seluruh array)
  searchGen = (searchGen + 1) >>> 0;
  if (searchGen === 0) {
    stamp.fill(0);
    closedStamp.fill(0);
    searchGen = 1;
  }
  const gen = searchGen;

  heapClear();
  stamp[S_ID] = gen;
  gScore[S_ID] = 0;
  fScore[S_ID] = Math.hypot(snapEnd.x - snapStart.x, snapEnd.y - snapStart.y);
  cameFrom[S_ID] = -1;
  heapPush(S_ID, fScore[S_ID]);

  const sAx = ROAD_NODES_XY[snapStart.a * 2];
  const sAy = ROAD_NODES_XY[snapStart.a * 2 + 1];
  const sBx = ROAD_NODES_XY[snapStart.b * 2];
  const sBy = ROAD_NODES_XY[snapStart.b * 2 + 1];
  const startPair = [
    snapStart.a, Math.hypot(sAx - snapStart.x, sAy - snapStart.y),
    snapStart.b, Math.hypot(sBx - snapStart.x, sBy - snapStart.y),
  ];

  const eAx = ROAD_NODES_XY[snapEnd.a * 2];
  const eAy = ROAD_NODES_XY[snapEnd.a * 2 + 1];
  const eBx = ROAD_NODES_XY[snapEnd.b * 2];
  const eBy = ROAD_NODES_XY[snapEnd.b * 2 + 1];
  const endCostA = Math.hypot(eAx - snapEnd.x, eAy - snapEnd.y);
  const endCostB = Math.hypot(eBx - snapEnd.x, eBy - snapEnd.y);
  const endXSnap = snapEnd.x;
  const endYSnap = snapEnd.y;

  let found = false;
  while (heapSize > 0) {
    const curr = heapPop();
    if (curr === E_ID) {
      found = true;
      break;
    }
    if (closedStamp[curr] === gen) continue;
    closedStamp[curr] = gen;

    const currG = gScore[curr];
    const neighbors = curr === S_ID ? startPair : ADJ[curr];
    for (let i = 0; i < neighbors.length; i += 2) {
      const nb = neighbors[i];
      if (closedStamp[nb] === gen) continue;
      const tentativeG = currG + neighbors[i + 1];
      if (stamp[nb] !== gen || tentativeG < gScore[nb]) {
        stamp[nb] = gen;
        cameFrom[nb] = curr;
        gScore[nb] = tentativeG;
        const nx = ROAD_NODES_XY[nb * 2];
        const ny = ROAD_NODES_XY[nb * 2 + 1];
        const f = tentativeG + Math.hypot(endXSnap - nx, endYSnap - ny);
        fScore[nb] = f;
        heapPush(nb, f);
      }
    }

    if (curr === snapEnd.a || curr === snapEnd.b) {
      const eCost = curr === snapEnd.a ? endCostA : endCostB;
      const tentativeG = currG + eCost;
      if (stamp[E_ID] !== gen || tentativeG < gScore[E_ID]) {
        stamp[E_ID] = gen;
        cameFrom[E_ID] = curr;
        gScore[E_ID] = tentativeG;
        fScore[E_ID] = tentativeG;
        heapPush(E_ID, tentativeG);
      }
    }
  }

  if (!found) {
    return { points: [{ x: sx, y: sy }, { x: ex, y: ey }], distanceMeters: directDist };
  }

  const rawChain = [];
  let cursor = E_ID;
  while (cursor !== -1) {
    if (cursor === S_ID) {
      rawChain.push({ x: snapStart.x, y: snapStart.y });
    } else if (cursor === E_ID) {
      rawChain.push({ x: snapEnd.x, y: snapEnd.y });
    } else {
      rawChain.push({ x: ROAD_NODES_XY[cursor * 2], y: ROAD_NODES_XY[cursor * 2 + 1] });
    }
    cursor = cameFrom[cursor];
  }
  rawChain.reverse();

  const points = [];
  pushUniquePoint(points, sx, sy);
  for (let i = 0; i < rawChain.length; i++) {
    pushUniquePoint(points, rawChain[i].x, rawChain[i].y);
  }
  pushUniquePoint(points, ex, ey);

  return {
    points,
    distanceMeters: polylineDistance(points),
  };
}

/**
 * Potong bagian rute di belakang pemain secara real-time, atau re-route otomatis
 * bila pemain menyimpang > 55m dari jalur aktif.
 */
export function updateRouteProgress(route, px, py, destX, destY) {
  if (!route || !Array.isArray(route.points) || route.points.length < 2) {
    return computeGpsRoute(px, py, destX, destY);
  }

  const pts = route.points;
  const last = pts[pts.length - 1];
  if (Math.hypot(last.x - destX, last.y - destY) > 10) {
    return computeGpsRoute(px, py, destX, destY);
  }

  let bestSeg = 0;
  let bestProj = null;
  for (let i = 0; i < pts.length - 1; i++) {
    const proj = projectPointToSegment(px, py, pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y);
    if (!bestProj || proj.distSq < bestProj.distSq) {
      bestProj = proj;
      bestSeg = i;
    }
  }

  if (!bestProj || bestProj.distSq > 55 * 55) {
    return computeGpsRoute(px, py, destX, destY);
  }

  const trimmed = [{ x: px, y: py }];
  if (bestProj.distSq > 81) {
    pushUniquePoint(trimmed, bestProj.x, bestProj.y);
  }
  for (let i = bestSeg + 1; i < pts.length; i++) {
    pushUniquePoint(trimmed, pts[i].x, pts[i].y);
  }
  if (trimmed.length < 2) {
    trimmed.push({ x: destX, y: destY });
  }

  return {
    points: trimmed,
    distanceMeters: polylineDistance(trimmed),
  };
}

/**
 * Mengurai payload 1-string event lokal `gps:nativeRoute` dari `client.dll`
 * (hasil native `CThePaths::DoPathSearch` di GTA:SA).
 * Format:
 * - "CLEAR"
 * - "FALLBACK|<mode>|<destX>|<destY>"
 * - "OK|<mode>|<destX>|<destY>|<distMeters>|<x0>,<y0>;<x1>,<y1>;..."
 */
export function parseNativeRoutePayload(rawPayload) {
  if (typeof rawPayload !== "string") return null;
  const trimmed = rawPayload.trim();
  if (!trimmed) return null;

  const parts = trimmed.split("|");
  const statusTag = parts[0];

  if (statusTag === "CLEAR") {
    const rawCh = (parts[1] || "").toLowerCase();
    const channel = rawCh === "job" || rawCh === "race"
      ? "job"
      : (rawCh === "waypoint" ? "waypoint" : "all");
    return {
      status: "clear",
      channel,
      mode: "",
      destX: 0,
      destY: 0,
      distanceMeters: 0,
      points: [],
      source: "native",
    };
  }

  if (statusTag === "FALLBACK") {
    const mode = parts[1] || "waypoint";
    const channel = (mode === "job" || mode === "race") ? "job" : "waypoint";
    const destX = parseFloat(parts[2]);
    const destY = parseFloat(parts[3]);
    if (!Number.isFinite(destX) || !Number.isFinite(destY)) return null;
    return {
      status: "fallback",
      channel,
      mode,
      destX,
      destY,
      distanceMeters: 0,
      points: [],
      source: "fallback",
    };
  }

  if (statusTag !== "OK" || parts.length < 6) return null;

  const mode = parts[1] || "waypoint";
  const channel = (mode === "job" || mode === "race") ? "job" : "waypoint";
  const destX = parseFloat(parts[2]);
  const destY = parseFloat(parts[3]);
  const reportedDist = parseFloat(parts[4]);
  const rawPts = parts[5];

  if (!Number.isFinite(destX) || !Number.isFinite(destY) || !rawPts) return null;

  const points = [];
  const tokens = rawPts.split(";");
  for (let i = 0; i < tokens.length; i++) {
    const seg = tokens[i];
    if (!seg) continue;
    const comma = seg.indexOf(",");
    if (comma <= 0) continue;
    const x = parseFloat(seg.slice(0, comma));
    const y = parseFloat(seg.slice(comma + 1));
    if (Number.isFinite(x) && Number.isFinite(y)) {
      pushUniquePoint(points, x, y);
    }
  }

  if (points.length < 2) return null;

  const calcDist = polylineDistance(points);
  return {
    status: "ok",
    channel,
    mode,
    destX,
    destY,
    distanceMeters: Number.isFinite(reportedDist) && reportedDist > 0 ? reportedDist : calcDist,
    points,
    source: "native",
  };
}

/**
 * Memotong bagian jalur native yang sudah dilewati di belakang pemain secara mulus (60 FPS)
 * tanpa mengganti hasil pathfinding native dengan graf statis.
 */
export function trimRouteFromPlayer(route, px, py) {
  if (!route || !Array.isArray(route.points) || route.points.length < 2) {
    return null;
  }

  const pts = route.points;
  let bestSeg = 0;
  let bestProj = null;
  for (let i = 0; i < pts.length - 1; i++) {
    const proj = projectPointToSegment(px, py, pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y);
    if (!bestProj || proj.distSq < bestProj.distSq) {
      bestProj = proj;
      bestSeg = i;
    }
  }

  if (!bestProj) return route;

  const trimmed = [{ x: px, y: py }];
  if (bestProj.distSq > 36) {
    pushUniquePoint(trimmed, bestProj.x, bestProj.y);
  }
  for (let i = bestSeg + 1; i < pts.length; i++) {
    pushUniquePoint(trimmed, pts[i].x, pts[i].y);
  }
  if (trimmed.length < 2) {
    trimmed.push(pts[pts.length - 1]);
  }

  return {
    ...route,
    points: trimmed,
    distanceMeters: polylineDistance(trimmed),
  };
}

export function getRoadGraphStats() {
  return { nodeCount: NODE_COUNT, edgeCount: EDGE_COUNT };
}
