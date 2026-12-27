/**
 * HUD EVOSTATE ROLEPLAY — Full Tuff HUD (Default) + GTA VI HUD Style (Utuh) + GF-UI Overlays
 * 100% Vanilla ES Module, 0 innerHTML, 0 backdrop-filter, bridge omp-cef.
 */
import { presentDocument } from './ffd/card.js';
import { showItemDelta } from '../../shared/item-delta.js';
import { emitCef, isCefRuntime, onCef } from '../../bridge/cef-bridge.js';
import {
    BLIP_TYPES,
    CITY_LANDMARKS,
    MAP_STYLE_STORAGE_KEY,
    createBlipElement,
    formatDistanceMeters
} from '../../shared/map-data.js';
import {
    computeGpsRoute,
    parseNativeRoutePayload,
    trimRouteFromPlayer,
    updateRouteProgress
} from '../../shared/gps-router.js';

(function () {
    'use strict';

    const isCefAvailable = isCefRuntime();
    const STORAGE_KEY = 'ki_tuff_hud_settings_v3';
    const LEGACY_KEY = 'sync_hud_settings';
    const MAP_STYLE_KEY = MAP_STYLE_STORAGE_KEY;
    const SVG_NS = 'http://www.w3.org/2000/svg';

    const TUFF_AUDIO_CHIME = './assets/chime.ogg';
    const TUFF_AUDIO_LOWFUEL = './assets/lowfuel.mp3';

    const MINIMAP_WORLD_SIZE = 6000;
    const MINIMAP_HALF_WORLD = 3000;
    const MINIMAP_IMG_PX = 1536;
    const MINIMAP_PX_PER_UNIT = MINIMAP_IMG_PX / MINIMAP_WORLD_SIZE;

    const MINIMAP_TEXTURES = Object.freeze({
        postal: '../pause/maps/map_postal.jpg',
        satelit: '../pause/maps/map_satelit.jpg',
        atlas: '../pause/maps/map_atlas.jpg'
    });

    const DEFAULT_SETTINGS = {
        hudStyle: 'classic',
        fps: '60',
        waypointMode: 'ALWAYS',
        muteAlerts: false,
        hideOverlay: false,
        mapMode: 'ALWAYS',
        mapShape: 'square',
        mapStyle: 'postal',
        compassMode: 'ALWAYS',
        postalMode: 'ALWAYS',
        cinematic: false,
        speedoStyle: 1,
        speedUnit: 'kmh',
        hideSpeedo: false,
        seatbeltAlert: true,
        lowFuelAlert: true,
        showPlayerInfo: true,
        pinfoStyle: 1,
        pinfo: {
            logo: true,
            id: true,
            time: true,
            date: true,
            bank: true,
            cash: true,
            job: true
        },
        hideStatus: false,
        statusStyle: 1,
        thresholds: {
            health: 100,
            armor: 100,
            hunger: 100,
            thirst: 100,
            stress: 1,
            stamina: 99,
            oxygen: 99
        },
        colors: {
            health: '#ff6e6b',
            armor: '#f0f7fa',
            hunger: '#ff9e7d',
            thirst: '#22d3ee',
            stress: '#d946ef',
            stamina: '#ff9e7d',
            oxygen: '#22d3ee',
            speed: '#ff9e7d',
            fuel: '#ff9e7d',
            engine: '#22d3ee'
        },
        layout: {
            playerInfo: { dx: 0, dy: 0, scale: 1 },
            compass: { dx: 0, dy: 0, scale: 1 },
            status: { dx: 0, dy: 0, scale: 1 },
            vehicle: { dx: 0, dy: 0, scale: 1 },
            minimap: { dx: 0, dy: 0, scale: 1 }
        }
    };

    function cloneDefaults() {
        return JSON.parse(JSON.stringify(DEFAULT_SETTINGS));
    }

    let settings = cloneDefaults();

    const statusState = {
        health: 100,
        armor: 0,
        hunger: 100,
        thirst: 100,
        stamina: 100,
        oxygen: 100,
        stress: 0
    };

    const vehicleState = {
        show: false,
        speed: 0,
        fuel: 100,
        engine: 100,
        seatbelt: false,
        engineOn: false,
        lightsOn: false,
        locked: false
    };

    let editorActive = false;
    let editorGridOn = true;
    let editorSnapOn = true;
    let lastMinimapSent = null;
    let lastSeatbeltChimeAt = 0;
    let lastLowFuelChimeAt = 0;

    // ==========================================
    // DOM Cache
    // ==========================================
    const $ = (id) => document.getElementById(id);

    const DOM = {
        hudContainer: $('hud-container'),
        tuffRoot: $('tuff-hud-root'),
        cinematicTop: $('tuff-cinematic-top'),
        cinematicBottom: $('tuff-cinematic-bottom'),
        editorGrid: $('tuff-editor-grid'),
        editorBar: $('tuff-editor-bar'),
        btnEditorGrid: $('btnEditorGrid'),
        btnEditorSnap: $('btnEditorSnap'),
        btnEditorReset: $('btnEditorReset'),
        btnEditorExit: $('btnEditorExit'),

        // Tuff Player Info
        playerInfo: $('tuff-player-info'),
        pinfoLogo: $('tuff-pinfo-logo'),
        pinfoId: $('tuff-pinfo-id'),
        pinfoTime: $('tuff-pinfo-time'),
        pinfoDate: $('tuff-pinfo-date'),
        pinfoBank: $('tuff-pinfo-bank'),
        pinfoCash: $('tuff-pinfo-cash'),
        pinfoJob: $('tuff-pinfo-job'),
        serverLogo: $('server-logo'),
        serverName: $('server-name'),
        serverId: $('server-id'),
        clockValue: $('tuff-clock-value'),
        dateValue: $('tuff-date-value'),
        bankValue: $('bank-value'),
        cashValue: $('cash-value'),
        jobValue: $('tuff-job-value'),

        // Tuff Compass
        compass: $('tuff-compass'),
        compassDir: $('tuff-compass-dir'),
        compassZone: $('tuff-compass-zone'),
        compassStreet: $('tuff-compass-street'),
        postalChip: $('tuff-postal-chip'),
        postalVal: $('tuff-postal-val'),

        // Tuff Status Group
        statusGroup: $('tuff-status-group'),
        stats: {
            health: { el: $('tuff-stat-health'), ring: $('tuff-ring-health'), vfill: $('tuff-vfill-health'), bar: $('tuff-bar-health') },
            armor: { el: $('tuff-stat-armor'), ring: $('tuff-ring-armor'), vfill: $('tuff-vfill-armor'), bar: $('tuff-bar-armor') },
            hunger: { el: $('tuff-stat-hunger'), ring: $('tuff-ring-hunger'), vfill: $('tuff-vfill-hunger'), bar: $('tuff-bar-hunger') },
            thirst: { el: $('tuff-stat-thirst'), ring: $('tuff-ring-thirst'), vfill: $('tuff-vfill-thirst'), bar: $('tuff-bar-thirst') },
            stress: { el: $('tuff-stat-stress'), ring: $('tuff-ring-stress'), vfill: $('tuff-vfill-stress'), bar: $('tuff-bar-stress') },
            stamina: { el: $('tuff-stat-stamina'), ring: $('tuff-ring-stamina'), vfill: $('tuff-vfill-stamina'), bar: $('tuff-bar-stamina') },
            oxygen: { el: $('tuff-stat-oxygen'), ring: $('tuff-ring-oxygen'), vfill: $('tuff-vfill-oxygen'), bar: $('tuff-bar-oxygen') }
        },

        // Tuff Vehicle Group (4 Speedometers + Chips)
        vehicleGroup: $('tuff-vehicle-group'),
        speedo1: $('tuff-speedo-1'),
        speedo2: $('tuff-speedo-2'),
        speedo3: $('tuff-speedo-3'),
        speedo4: $('tuff-speedo-4'),
        speedArc: $('tuff-speed-arc'),
        fuelArc: $('tuff-fuel-arc'),
        dialFuel: $('evo-dial-fuel'),
        speedVal: $('speed-value'),
        speedUnit: $('speed-unit'),
        fuelPct: $('tuff-fuel-pct'),
        enginePct: $('tuff-engine-pct'),
        s2Speed: $('tuff-s2-speed'),
        s2Unit: $('tuff-s2-unit'),
        s2Gear: $('tuff-s2-gear'),
        s2Rpm: $('tuff-s2-rpm'),
        s2Fuel: $('tuff-s2-fuel'),
        s2Eng: $('tuff-s2-eng'),
        s2FuelTxt: $('tuff-s2-fuel-txt'),
        s2EngTxt: $('tuff-s2-eng-txt'),
        s3Arc: $('tuff-s3-arc'),
        s3Speed: $('tuff-s3-speed'),
        s3Unit: $('tuff-s3-unit'),
        s3Gear: $('tuff-s3-gear'),
        s3FuelRing: $('tuff-s3-fuel-ring'),
        s3EngRing: $('tuff-s3-eng-ring'),
        s4Speed: $('tuff-s4-speed'),
        s4Unit: $('tuff-s4-unit'),
        s4Gear: $('tuff-s4-gear'),
        s4Fuel: $('tuff-s4-fuel'),
        s4Eng: $('tuff-s4-eng'),
        indEngine: $('veh-ind-engine'),
        indEngineText: $('veh-ind-engine-text'),
        indLights: $('veh-ind-lights'),
        indLightsText: $('veh-ind-lights-text'),
        indLock: $('veh-ind-lock'),
        indLockText: $('veh-ind-lock-text'),
        indSeatbelt: $('veh-ind-seatbelt'),
        indSeatbeltText: $('veh-ind-seatbelt-text'),

        // CEF Minimap
        minimapWrap: $('tuff-minimap-wrap'),
        mmFrame: $('mm-frame'),
        mmViewport: $('mm-viewport'),
        mmWorld: $('mm-world'),
        mmImage: $('mm-image'),
        mmRouteSvg: $('mm-route-svg'),
        mmJobRouteOutline: $('mm-job-route-outline'),
        mmJobRouteLine: $('mm-job-route-line'),
        mmRouteOutline: $('mm-route-outline'),
        mmRouteLine: $('mm-route-line'),
        mmLandmarks: $('mm-landmarks'),
        mmJobCheckpoint: $('mm-job-checkpoint'),
        mmCheckpoint: $('mm-checkpoint'),
        mmPlayerArrow: $('mm-player-arrow'),
        mmNorthBadge: $('mm-north-badge'),
        mmJobEdgeArrow: $('mm-job-edge-arrow'),
        mmEdgeArrow: $('mm-edge-arrow'),
        mmJobDist: $('mm-job-dist'),
        mmTargetDist: $('mm-target-dist'),

        // GF-UI Shared Overlays
        bannerStack: $('hud-banner-stack'),
        toastStack: $('hud-toast-stack'),
        gfTextUi: $('gf-textui'),
        gfTextUiKey: $('gf-textui-key'),
        gfTextUiText: $('gf-textui-text'),
        gfProgress: $('gf-progress'),
        gfProgressLabel: $('gf-progress-label'),
        gfProgressPercent: $('gf-progress-percent'),
        gfProgressFill: $('gf-progress-fill'),
        gfProgressCancel: $('gf-progress-cancel'),

        // GTA VI HUD Elements (100% Utuh)
        gta6Root: $('gta6-hud-root'),
        gta6ServerName: $('g6-server-name'),
        gta6ServerId: $('g6-server-id'),
        gta6MoneyBank: $('g6-money-bank'),
        gta6MoneyCash: $('g6-money-cash'),
        gta6Bank: $('g6-bank'),
        gta6Cash: $('g6-cash'),
        gta6RowHealth: $('g6-row-health'),
        gta6FillHealth: $('g6-fill-health'),
        gta6RowArmor: $('g6-row-armor'),
        gta6FillArmor: $('g6-fill-armor'),
        gta6RowHunger: $('g6-row-hunger'),
        gta6FillHunger: $('g6-fill-hunger'),
        gta6RowThirst: $('g6-row-thirst'),
        gta6FillThirst: $('g6-fill-thirst'),
        gta6RowStress: $('g6-row-stress'),
        gta6FillStress: $('g6-fill-stress'),
        gta6Vehicle: $('g6-vehicle'),
        gta6Speed: $('g6-speed'),
        gta6SpeedUnit: $('g6-speed-unit'),
        gta6ChipEngine: $('g6-chip-engine'),
        gta6RingEngine: $('g6-ring-engine'),
        gta6ChipFuel: $('g6-chip-fuel'),
        gta6RingFuel: $('g6-ring-fuel'),
        gta6ChipBelt: $('g6-chip-belt'),
        gta6IndEngine: $('g6-ind-engine'),
        gta6IndLights: $('g6-ind-lights'),
        gta6IndLock: $('g6-ind-lock'),

        // Settings Modal
        settingsMenu: $('settings-menu'),
        closeBtn: $('close-btn'),
        saveBtn: $('save-btn'),
        resetBtn: $('reset-btn'),
        btnOpenEditor: $('btnOpenEditor'),
        btnResetLayout: $('btnResetLayout'),
        btnResetPinfo: $('btnResetPinfo'),
        btnResetThresholds: $('btnResetThresholds'),
        btnResetColors: $('btnResetColors'),
        toggleCinematic: $('toggle-cinematic'),
        toggleHideSpeedo: $('toggle-hide-speedo'),
        toggleSeatbeltAlert: $('toggle-seatbelt-alert'),
        toggleLowFuelAlert: $('toggle-lowfuel-alert'),
        toggleShowPinfo: $('toggle-show-pinfo'),
        toggleHideStatus: $('toggle-hide-status')
    };

    // ==========================================
    // Helpers
    // ==========================================
    const frame = document.createElement('iframe');
    frame.id = 'pack-hud';
    frame.title = 'EVOSTATE HUD';
    let packReady = false;
    let packOpen = false;
    const pending = new Map();
    function sendPack(type, payload = {}) {
        if (packReady) frame.contentWindow.postMessage({type, ...payload}, '*');
        else {
            const previous = pending.get(type);
            if (type === 'player') payload.fields = {...previous?.fields, ...payload.fields};
            pending.set(type, {...previous, ...payload});
        }
    }
    function setPackFocus(open) {
        packOpen = open;
        frame.classList.toggle('interactive', open);
        if (open) {
            frame.focus();
            sendPack('openSettings', {inVehicle:vehicleState.show});
        } else {
            frame.blur();
            lastSettingsClose = performance.now();
            emitCef('hud:closeSettings');
        }
    }
    const radarKey = 'evostate.tuff.radar.v1';
    function moveRadar(pos) {
        if (!pos || ![pos.x, pos.y, pos.width, pos.height].every(Number.isFinite)) return;
        const width = Math.min(innerWidth, Math.max(80, pos.width));
        const height = Math.min(innerHeight, Math.max(60, pos.height));
        Object.assign(DOM.minimapWrap.style, {
            left: Math.max(0, Math.min(innerWidth - width, pos.x)) + 'px',
            top: Math.max(0, Math.min(innerHeight - height, pos.y)) + 'px',
            width: width + 'px', height: height + 'px', transform: 'none'
        });
    }
    function anchorRadar() {
        const rect = DOM.minimapWrap.getBoundingClientRect();
        sendPack('setMinimapAnchor', {action:'setMinimapAnchor', data:{
            x:rect.left, y:rect.top, width:rect.width, height:rect.height
        }, resX:innerWidth, resY:innerHeight, defaultLeft:rect.left});
    }
    window.addEventListener('message', event => {
        if (event.source !== frame.contentWindow) return;
        const {name, data} = event.data;
        if (name === 'ready') {
            packReady = true;
            try { moveRadar(JSON.parse(localStorage.getItem(radarKey))); } catch {}
            document.body.classList.add('pack-ready');
            for (const [type, payload] of pending) sendPack(type, payload);
            pending.clear();
            anchorRadar();
        } else if (name === 'PreviewMinimapPos' || name === 'SaveMinimapPos') {
            moveRadar(data.pos);
            if (name === 'SaveMinimapPos') {
                localStorage.setItem(radarKey, JSON.stringify(data.pos));
                anchorRadar();
            }
        } else if (name === 'ResetMinimap' || name === 'ResetUIPositions') {
            localStorage.removeItem(radarKey);
            DOM.minimapWrap.removeAttribute('style');
            anchorRadar();
        } else if (name === 'ExitSettings' && packOpen) setPackFocus(false);
        else if (name === 'ToggleHudVisibility') {
            sendPack('setHudVisibility',data);
            DOM.minimapWrap.style.visibility = data.visible ? '' : 'hidden';
        } else if (name === 'preferences' || name === 'PreviewSettings') {
            settings.mapMode = data.MAP || settings.mapMode;
            settings.mapShape = data.MAPTYPE === 'CIRCLE' ? 'circle' : 'square';
            DOM.minimapWrap.dataset.mapShape = settings.mapShape;
            if (name === 'preferences') {
                settings.fps = data.FPS;
                settings.lowFuelAlert = !!data.LOWFUELWARNING;
                settings.seatbeltAlert = !!data.SEATBELTWARNING;
                settings.waypointMode = data.WAYPOINT;
            }
            applyMinimapVisibility();
            requestAnimationFrame(anchorRadar);
        }
    });
    window.addEventListener('resize', anchorRadar);

    function formatCurrency(amount) {
        const number = parseInt(amount, 10) || 0;
        return '$' + number.toLocaleString('en-US');
    }

    function clampPct(v) {
        return Math.max(0, Math.min(100, Number(v) || 0));
    }

    function playTuffCue(src, volume = 0.14) {
        try {
            const a = new Audio(src);
            a.volume = volume;
            const p = a.play();
            if (p && typeof p.catch === 'function') p.catch(() => {});
        } catch {
            // Abaikan bila perangkat audio tidak siap
        }
    }

    function buildRpmSegments() {
        if (!DOM.s2Rpm) return;
        DOM.s2Rpm.textContent = '';
        for (let i = 0; i < 14; i++) {
            const seg = document.createElement('span');
            seg.className = i >= 11 ? 'tuff-rpm-seg is-red' : 'tuff-rpm-seg';
            DOM.s2Rpm.appendChild(seg);
        }
    }

    // Ganti bentuk SVG ring status secara aman tanpa innerHTML
    function rebuildStatusRingGeometry(styleNum, stats = DOM.stats) {
        const statKeys = Object.keys(stats);
        for (const key of statKeys) {
            const item = stats[key];
            if (!item || !item.el) continue;
            const svg = item.el.querySelector('.tuff-stat-ring');
            if (!svg) continue;
            svg.textContent = '';

            let bgEl;
            let fgEl;
            if (styleNum === 1) {
                bgEl = document.createElementNS(SVG_NS, 'path');
                fgEl = document.createElementNS(SVG_NS, 'path');
                for (const el of [bgEl, fgEl]) {
                    el.setAttribute('d', 'M22 2.64 H11.44 Q2.64 2.64 2.64 11.44 V32.56 Q2.64 41.36 11.44 41.36 H32.56 Q41.36 41.36 41.36 32.56 V11.44 Q41.36 2.64 32.56 2.64 Z');
                }
            } else if (styleNum === 4 || styleNum === 5) {
                bgEl = document.createElementNS(SVG_NS, 'circle');
                fgEl = document.createElementNS(SVG_NS, 'circle');
                for (const el of [bgEl, fgEl]) {
                    el.setAttribute('cx', '22');
                    el.setAttribute('cy', '22');
                    el.setAttribute('r', '19');
                    el.setAttribute('transform', 'rotate(-90 22 22)');
                }
            } else if (styleNum === 2) {
                const pts = '22,2 40,12 40,32 22,42 4,32 4,12';
                bgEl = document.createElementNS(SVG_NS, 'polygon');
                fgEl = document.createElementNS(SVG_NS, 'polygon');
                bgEl.setAttribute('points', pts);
                fgEl.setAttribute('points', pts);
            } else if (styleNum === 3) {
                const pts = '22,3 41,22 22,41 3,22';
                bgEl = document.createElementNS(SVG_NS, 'polygon');
                fgEl = document.createElementNS(SVG_NS, 'polygon');
                bgEl.setAttribute('points', pts);
                fgEl.setAttribute('points', pts);
            } else {
                bgEl = document.createElementNS(SVG_NS, 'rect');
                fgEl = document.createElementNS(SVG_NS, 'rect');
                for (const el of [bgEl, fgEl]) {
                    el.setAttribute('x', '3');
                    el.setAttribute('y', '3');
                    el.setAttribute('width', '38');
                    el.setAttribute('height', '38');
                    el.setAttribute('rx', '10');
                }
            }

            bgEl.setAttribute('class', 'tuff-ring-bg');
            fgEl.setAttribute('class', 'tuff-ring-fg');
            if (stats === DOM.stats) fgEl.setAttribute('id', `tuff-ring-${key}`);
            svg.append(bgEl, fgEl);
            item.ring = fgEl;
        }
    }

    function setRingStroke(ringEl, pct) {
        if (!ringEl) return;
        ringEl.setAttribute('pathLength', '100');
        ringEl.style.strokeDasharray = '100';
        ringEl.style.strokeDashoffset = String(100 - clampPct(pct));
    }

    // ==========================================
    // LocalStorage Load / Save (Pertahankan hudStyle dari versi lama)
    // ==========================================
    function loadSettings() {
        try {
            const raw = localStorage.getItem(STORAGE_KEY);
            if (raw) {
                const parsed = JSON.parse(raw);
                settings = Object.assign(cloneDefaults(), parsed);
                settings.pinfo = Object.assign({}, DEFAULT_SETTINGS.pinfo, parsed.pinfo || {});
                settings.thresholds = Object.assign({}, DEFAULT_SETTINGS.thresholds, parsed.thresholds || {});
                settings.colors = Object.assign({}, DEFAULT_SETTINGS.colors, parsed.colors || {});
                settings.layout = {
                    playerInfo: Object.assign({}, DEFAULT_SETTINGS.layout.playerInfo, parsed.layout?.playerInfo || {}),
                    compass: Object.assign({}, DEFAULT_SETTINGS.layout.compass, parsed.layout?.compass || {}),
                    status: Object.assign({}, DEFAULT_SETTINGS.layout.status, parsed.layout?.status || {}),
                    vehicle: Object.assign({}, DEFAULT_SETTINGS.layout.vehicle, parsed.layout?.vehicle || {}),
                    minimap: Object.assign({}, DEFAULT_SETTINGS.layout.minimap, parsed.layout?.minimap || {})
                };
                const sharedMapStyle = localStorage.getItem(MAP_STYLE_KEY);
                if (sharedMapStyle && Object.prototype.hasOwnProperty.call(MINIMAP_TEXTURES, sharedMapStyle)) {
                    settings.mapStyle = sharedMapStyle;
                }
                return;
            }
            const legacy = localStorage.getItem(LEGACY_KEY);
            if (legacy) {
                const parsedOld = JSON.parse(legacy);
                if (parsedOld && parsedOld.hudStyle === 'gta6') {
                    settings.hudStyle = 'gta6';
                }
            }
            const sharedMapStyle = localStorage.getItem(MAP_STYLE_KEY);
            if (sharedMapStyle && Object.prototype.hasOwnProperty.call(MINIMAP_TEXTURES, sharedMapStyle)) {
                settings.mapStyle = sharedMapStyle;
            }
        } catch {
            settings = cloneDefaults();
        }
    }

    function saveSettings() {
        try {
            localStorage.setItem(STORAGE_KEY, JSON.stringify(settings));
            if (settings.mapStyle && Object.prototype.hasOwnProperty.call(MINIMAP_TEXTURES, settings.mapStyle)) {
                localStorage.setItem(MAP_STYLE_KEY, settings.mapStyle);
            }
        } catch {
            // Abaikan bila quota penuh
        }
    }

    // ==========================================
    // Layout & Visibility Engine
    // ==========================================
    function shouldShowByMode(mode) {
        if (editorActive) return true;
        if (mode === 'NEVER') return false;
        if (mode === 'CAR') return vehicleState.show;
        if (mode === 'FOOT') return !vehicleState.show;
        return true;
    }

    // ==========================================
    // CEF Minimap Engine (60 FPS dt-lerp + Ikon Blip SVG + A* GPS Route)
    // ==========================================
    const minimapState = {
        targetX: 1480.42,
        targetY: -1803.13,
        targetCamDeg: 0,
        targetEntDeg: 0,
        targetZoom: 1.85,
        inVehicle: false,
        speedKmh: 0,
        curX: 1480.42,
        curY: -1803.13,
        curCamDeg: 0,
        curEntDeg: 0,
        curZoom: 1.85,
        // Kanal 1 (Kuning — Pekerjaan / Misi: Bus, Kurir, Disnaker, Faksi)
        jobCpActive: false,
        jobCpX: 0,
        jobCpY: 0,
        jobCpKind: 0,
        nativeJobRoute: null,
        activeJobRoute: null,
        lastJobRouteUpdateMs: 0,
        lastJobRouteX: 0,
        lastJobRouteY: 0,
        // Kanal 2 (Ungu — Waypoint Manual pemain)
        wpActive: false,
        wpX: 0,
        wpY: 0,
        nativeWpRoute: null,
        activeWpRoute: null,
        lastWpRouteUpdateMs: 0,
        lastWpRouteX: 0,
        lastWpRouteY: 0,
        lastRafMs: 0,
        rafId: null,
        landmarkItems: []
    };

    function sanitizeMapStyle(style) {
        const key = String(style || '').trim().toLowerCase();
        return Object.prototype.hasOwnProperty.call(MINIMAP_TEXTURES, key) ? key : 'postal';
    }

    function worldToMinimapPx(wx, wy) {
        const clampedX = Math.max(-MINIMAP_HALF_WORLD, Math.min(MINIMAP_HALF_WORLD, Number(wx) || 0));
        const clampedY = Math.max(-MINIMAP_HALF_WORLD, Math.min(MINIMAP_HALF_WORLD, Number(wy) || 0));
        return {
            px: (clampedX + MINIMAP_HALF_WORLD) * MINIMAP_PX_PER_UNIT,
            py: (MINIMAP_HALF_WORLD - clampedY) * MINIMAP_PX_PER_UNIT
        };
    }

    function shortestAngleLerp(current, target, factor) {
        let diff = ((target - current + 540) % 360) - 180;
        if (Math.abs(diff) < 0.05) return ((target % 360) + 360) % 360;
        const next = current + diff * factor;
        return ((next % 360) + 360) % 360;
    }

    function computeMinimapTargetZoom(inVeh, speedKmh) {
        if (!inVeh) return 1.85;
        const s = Math.max(0, Math.min(180, Number(speedKmh) || 0));
        // Auto-zoom khas GTA V: 1.44 saat melaju pelan -> 0.86 saat ngebut di tol
        return 1.44 - (s / 180) * 0.58;
    }

    function buildMinimapLandmarks() {
        if (!DOM.mmLandmarks) return;
        DOM.mmLandmarks.textContent = '';
        minimapState.landmarkItems = [];
        for (const lm of CITY_LANDMARKS) {
            const meta = BLIP_TYPES[lm.type] || BLIP_TYPES.gov;
            const pt = worldToMinimapPx(lm.x, lm.y);
            const blip = document.createElement('span');
            blip.className = lm.major ? 'tuff-mm-blip' : 'tuff-mm-blip is-minor';
            blip.style.setProperty('--blip-bg', meta.bg);
            blip.style.left = `${pt.px.toFixed(2)}px`;
            blip.style.top = `${pt.py.toFixed(2)}px`;
            blip.style.zIndex = lm.major ? '6' : '4';
            blip.title = lm.name;
            blip.appendChild(createBlipElement(document, lm.type, lm.major ? 10 : 8));
            DOM.mmLandmarks.appendChild(blip);
            const effectiveRange = lm.subCluster ? Math.min(meta.minimapRange || 460, 180) : (meta.minimapRange || 800);
            minimapState.landmarkItems.push({
                el: blip,
                x: lm.x,
                y: lm.y,
                maxRangeSq: effectiveRange * effectiveRange
            });
        }
    }

    function isMatchingNativeChannelRoute(routeObj, destX, destY) {
        if (!routeObj || routeObj.status !== 'ok' || !Array.isArray(routeObj.points) || routeObj.points.length < 2) {
            return false;
        }
        return Math.hypot(routeObj.destX - destX, routeObj.destY - destY) <= 25;
    }

    function updateSingleMinimapChannelRoute(channel, forceFull = false) {
        const isJob = channel === 'job';
        const active = isJob ? minimapState.jobCpActive : minimapState.wpActive;
        const destX = isJob ? minimapState.jobCpX : minimapState.wpX;
        const destY = isJob ? minimapState.jobCpY : minimapState.wpY;
        const outlineEl = isJob ? DOM.mmJobRouteOutline : DOM.mmRouteOutline;
        const lineEl = isJob ? DOM.mmJobRouteLine : DOM.mmRouteLine;

        if (!active) {
            if (isJob) minimapState.activeJobRoute = null;
            else minimapState.activeWpRoute = null;
            if (outlineEl) outlineEl.setAttribute('points', '');
            if (lineEl) lineEl.setAttribute('points', '');
            return false;
        }

        const now = performance.now();
        const lastX = isJob ? minimapState.lastJobRouteX : minimapState.lastWpRouteX;
        const lastY = isJob ? minimapState.lastJobRouteY : minimapState.lastWpRouteY;
        const lastMs = isJob ? minimapState.lastJobRouteUpdateMs : minimapState.lastWpRouteUpdateMs;
        const prevRoute = isJob ? minimapState.activeJobRoute : minimapState.activeWpRoute;
        const nativeRoute = isJob ? minimapState.nativeJobRoute : minimapState.nativeWpRoute;

        const movedSq =
            (minimapState.curX - lastX) * (minimapState.curX - lastX) +
            (minimapState.curY - lastY) * (minimapState.curY - lastY);

        let nextRoute = prevRoute;
        if (forceFull || !prevRoute || now - lastMs >= 90 || movedSq >= 9) {
            if (isMatchingNativeChannelRoute(nativeRoute, destX, destY)) {
                nextRoute = trimRouteFromPlayer(nativeRoute, minimapState.curX, minimapState.curY) || nativeRoute;
            } else {
                nextRoute = forceFull || !prevRoute
                    ? computeGpsRoute(minimapState.curX, minimapState.curY, destX, destY)
                    : updateRouteProgress(prevRoute, minimapState.curX, minimapState.curY, destX, destY);
            }
            if (isJob) {
                minimapState.activeJobRoute = nextRoute;
                minimapState.lastJobRouteUpdateMs = now;
                minimapState.lastJobRouteX = minimapState.curX;
                minimapState.lastJobRouteY = minimapState.curY;
            } else {
                minimapState.activeWpRoute = nextRoute;
                minimapState.lastWpRouteUpdateMs = now;
                minimapState.lastWpRouteX = minimapState.curX;
                minimapState.lastWpRouteY = minimapState.curY;
            }
        }

        const pts = nextRoute ? nextRoute.points : [];
        if (outlineEl && lineEl) {
            if (pts.length >= 2) {
                const svgPts = pts.map((pt) => {
                    const p = worldToMinimapPx(pt.x, pt.y);
                    return `${p.px.toFixed(1)},${p.py.toFixed(1)}`;
                }).join(' ');
                outlineEl.setAttribute('points', svgPts);
                lineEl.setAttribute('points', svgPts);
                return true;
            }
            outlineEl.setAttribute('points', '');
            lineEl.setAttribute('points', '');
        }
        return false;
    }

    function refreshMinimapRoute(forceFull = false) {
        const hasJobPts = updateSingleMinimapChannelRoute('job', forceFull);
        const hasWpPts = updateSingleMinimapChannelRoute('waypoint', forceFull);
        if (DOM.mmRouteSvg) {
            DOM.mmRouteSvg.classList.toggle('hidden', !(hasJobPts || hasWpPts));
        }
    }

    function clampPointToMinimapRim(vx, vy, halfW, halfH, isCircle) {
        if (isCircle) {
            const radius = Math.max(12, Math.min(halfW, halfH));
            const len = Math.hypot(vx, vy);
            if (len < 0.001) return { x: 0, y: -radius, outside: false };
            const outside = len > radius;
            const scale = outside ? (radius / len) : 1;
            return { x: vx * scale, y: vy * scale, outside };
        }
        const outside = Math.abs(vx) > halfW || Math.abs(vy) > halfH;
        if (!outside) return { x: vx, y: vy, outside: false };
        const scaleX = Math.abs(vx) > 0.001 ? halfW / Math.abs(vx) : Infinity;
        const scaleY = Math.abs(vy) > 0.001 ? halfH / Math.abs(vy) : Infinity;
        const scale = Math.min(scaleX, scaleY);
        return { x: vx * scale, y: vy * scale, outside: true };
    }

    // Local coordinates stay independent of the editor scale.
    let radarSize = null;
    if (DOM.mmViewport && typeof ResizeObserver !== 'undefined') {
        new ResizeObserver(([entry]) => {
            radarSize = entry.contentRect;
            renderMinimapFrame();
        }).observe(DOM.mmViewport);
    }

    function renderMinimapFrame() {
        if (!DOM.mmWorld || !DOM.minimapWrap || DOM.minimapWrap.classList.contains('hidden')) {
            return;
        }

        const p = worldToMinimapPx(minimapState.curX, minimapState.curY);
        const camDeg = minimapState.curCamDeg;
        const zoom = minimapState.curZoom;
        const invScale = 1 / Math.max(0.55, zoom);

        // Rotate world around dead-center player coordinate (right-to-left CSS transform)
        DOM.mmWorld.style.transform =
            `scale(${zoom.toFixed(4)}) rotate(${(-camDeg).toFixed(2)}deg) translate3d(${(-p.px).toFixed(2)}px, ${(-p.py).toFixed(2)}px, 0)`;

        // Jaga ketebalan garis rute GPS tetap konstan dan tajam di semua level zoom (mengikuti V_HUD fGPSLineSize_OnRadar = 5.0)
        const outlineStroke = `${(7.8 * invScale).toFixed(2)}px`;
        const lineStroke = `${(4.8 * invScale).toFixed(2)}px`;
        if (minimapState.jobCpActive && DOM.mmJobRouteOutline && DOM.mmJobRouteLine) {
            DOM.mmJobRouteOutline.style.strokeWidth = outlineStroke;
            DOM.mmJobRouteLine.style.strokeWidth = lineStroke;
        }
        if (minimapState.wpActive && DOM.mmRouteOutline && DOM.mmRouteLine) {
            DOM.mmRouteOutline.style.strokeWidth = outlineStroke;
            DOM.mmRouteLine.style.strokeWidth = lineStroke;
        }

        // Filter jarak blip agar minimap tidak penuh sesak + counter-rotate agar ikon tetap tegak
        const poiTransform = `translate(-50%, -50%) rotate(${camDeg.toFixed(2)}deg) scale(${invScale.toFixed(3)})`;
        const cx = minimapState.curX;
        const cy = minimapState.curY;
        for (let i = 0; i < minimapState.landmarkItems.length; i++) {
            const item = minimapState.landmarkItems[i];
            const dx = item.x - cx;
            const dy = item.y - cy;
            const visible = (dx * dx + dy * dy) <= item.maxRangeSq;
            item.el.classList.toggle('hidden', !visible);
            if (visible) {
                item.el.style.transform = poiTransform;
            }
        }

        // Player arrow points relative to camera heading
        if (DOM.mmPlayerArrow) {
            const relDeg = ((minimapState.curEntDeg - camDeg) % 360 + 360) % 360;
            DOM.mmPlayerArrow.style.transform = `translate(-50%, -50%) rotate(${relDeg.toFixed(1)}deg)`;
        }

        const rect = radarSize;
        const halfW = rect && rect.width > 16 ? (rect.width / 2) : 116;
        const halfH = rect && rect.height > 16 ? (rect.height / 2) : 80;
        const isCircle = settings.hudStyle !== 'gta6' && settings.mapShape === 'circle';

        // North badge sliding around minimap rim
        if (DOM.mmNorthBadge) {
            const camRad = (camDeg * Math.PI) / 180;
            const nUx = Math.sin(-camRad);
            const nUy = -Math.cos(-camRad);
            const rimN = clampPointToMinimapRim(nUx * 999, nUy * 999, halfW - 1, halfH - 1, isCircle);
            DOM.mmNorthBadge.style.transform = `translate(${rimN.x.toFixed(1)}px, ${rimN.y.toFixed(1)}px)`;
        }

        // Render 2 kanal rute independen sekaligus: Pekerjaan (Kuning) & Waypoint Manual (Ungu)
        const anyRouteActive = minimapState.jobCpActive || minimapState.wpActive;
        if (anyRouteActive) {
            refreshMinimapRoute(false);
        } else if (DOM.mmRouteSvg) {
            DOM.mmRouteSvg.classList.add('hidden');
        }

        const renderChannelMarkers = (active, destX, destY, routeObj, cpEl, edgeEl, distEl, prefixLabel) => {
            if (!active) {
                if (cpEl) cpEl.classList.add('hidden');
                if (edgeEl) edgeEl.classList.add('hidden');
                if (distEl) distEl.classList.add('hidden');
                return;
            }
            const cpPx = worldToMinimapPx(destX, destY);
            if (cpEl) {
                cpEl.classList.remove('hidden');
                cpEl.style.left = `${cpPx.px.toFixed(2)}px`;
                cpEl.style.top = `${cpPx.py.toFixed(2)}px`;
                cpEl.style.transform = poiTransform;
            }

            const dwx = destX - minimapState.curX;
            const dwy = destY - minimapState.curY;
            const distM = routeObj && Number.isFinite(routeObj.distanceMeters)
                ? routeObj.distanceMeters
                : Math.hypot(dwx, dwy);

            if (distEl) {
                distEl.classList.remove('hidden');
                if (distEl === DOM.mmTargetDist) {
                    const distance = (distM / 1000).toFixed(1);
                    if (distance !== distEl.dataset.km) {
                        distEl.dataset.km = distance;
                        sendPack('updateSpeedometer', {WayPoint:distance});
                    }
                }
                distEl.textContent = prefixLabel ? `${prefixLabel} ${formatDistanceMeters(distM)}` : formatDistanceMeters(distM);
            }

            if (edgeEl) {
                const dx0 = dwx * MINIMAP_PX_PER_UNIT;
                const dy0 = -dwy * MINIMAP_PX_PER_UNIT;
                const rad = (-camDeg * Math.PI) / 180;
                const c = Math.cos(rad);
                const s = Math.sin(rad);
                const sx = (dx0 * c - dy0 * s) * zoom;
                const sy = (dx0 * s + dy0 * c) * zoom;
                const edge = clampPointToMinimapRim(sx, sy, halfW - 10, halfH - 10, isCircle);
                if (edge.outside) {
                    const arrowDeg = (Math.atan2(sx, -sy) * 180) / Math.PI;
                    edgeEl.classList.remove('hidden');
                    edgeEl.style.transform =
                        `translate(${edge.x.toFixed(1)}px, ${edge.y.toFixed(1)}px) rotate(${arrowDeg.toFixed(1)}deg)`;
                } else {
                    edgeEl.classList.add('hidden');
                }
            }
        };

        const bothActive = minimapState.jobCpActive && minimapState.wpActive;
        renderChannelMarkers(
            minimapState.jobCpActive,
            minimapState.jobCpX,
            minimapState.jobCpY,
            minimapState.activeJobRoute,
            DOM.mmJobCheckpoint,
            DOM.mmJobEdgeArrow,
            DOM.mmJobDist,
            bothActive ? 'Kerja' : ''
        );
        renderChannelMarkers(
            minimapState.wpActive,
            minimapState.wpX,
            minimapState.wpY,
            minimapState.activeWpRoute,
            DOM.mmCheckpoint,
            DOM.mmEdgeArrow,
            DOM.mmTargetDist,
            bothActive ? 'GPS' : ''
        );
    }

    function stepMinimapAnimation(ts) {
        minimapState.rafId = null;
        const now = typeof ts === 'number' ? ts : performance.now();
        const interval = 1000 / ([30, 60, 90].includes(+settings.fps) ? +settings.fps : 60);
        if (minimapState.lastRafMs && now - minimapState.lastRafMs < interval - 1) {
            minimapState.rafId = requestAnimationFrame(stepMinimapAnimation);
            return;
        }
        const dt = minimapState.lastRafMs > 0 ? Math.min(0.05, Math.max(0.004, (now - minimapState.lastRafMs) / 1000)) : 0.016;
        minimapState.lastRafMs = now;

        // Exponential frame-rate-independent 60 FPS smoothing
        const posFactor = 1 - Math.exp(-14.0 * dt);
        const angFactor = 1 - Math.exp(-15.0 * dt);
        const zoomFactor = 1 - Math.exp(-5.5 * dt);

        const dx = minimapState.targetX - minimapState.curX;
        const dy = minimapState.targetY - minimapState.curY;
        // Snap langsung bila teleport > 120m
        if (dx * dx + dy * dy > 14400) {
            minimapState.curX = minimapState.targetX;
            minimapState.curY = minimapState.targetY;
            minimapState.curCamDeg = minimapState.targetCamDeg;
            minimapState.curEntDeg = minimapState.targetEntDeg;
            minimapState.curZoom = minimapState.targetZoom;
            if (minimapState.jobCpActive || minimapState.wpActive) refreshMinimapRoute(true);
        } else {
            minimapState.curX += dx * posFactor;
            minimapState.curY += dy * posFactor;
            minimapState.curCamDeg = shortestAngleLerp(minimapState.curCamDeg, minimapState.targetCamDeg, angFactor);
            minimapState.curEntDeg = shortestAngleLerp(minimapState.curEntDeg, minimapState.targetEntDeg, angFactor);
            minimapState.curZoom += (minimapState.targetZoom - minimapState.curZoom) * zoomFactor;
        }

        renderMinimapFrame();

        const settled =
            Math.abs(minimapState.targetX - minimapState.curX) < 0.03 &&
            Math.abs(minimapState.targetY - minimapState.curY) < 0.03 &&
            Math.abs(((minimapState.targetCamDeg - minimapState.curCamDeg + 540) % 360) - 180) < 0.08 &&
            Math.abs(((minimapState.targetEntDeg - minimapState.curEntDeg + 540) % 360) - 180) < 0.12 &&
            Math.abs(minimapState.targetZoom - minimapState.curZoom) < 0.002;

        if (!settled) {
            minimapState.rafId = requestAnimationFrame(stepMinimapAnimation);
        } else {
            minimapState.lastRafMs = 0;
        }
    }

    function scheduleMinimapRender() {
        if (minimapState.rafId === null) {
            minimapState.rafId = requestAnimationFrame(stepMinimapAnimation);
        }
    }

    function handleMinimapTick(rawPayload) {
        if (typeof rawPayload !== 'string' || !rawPayload) return;
        const parts = rawPayload.split('|');
        if (parts.length < 5) return;
        const x = parseFloat(parts[0]);
        const y = parseFloat(parts[1]);
        const camDeg = parseFloat(parts[2]);
        const entDeg = parseFloat(parts[3]);
        const inVeh = parts[4] === '1' || parts[4] === 'true';
        const speedKmh = parts.length >= 6 ? parseFloat(parts[5]) : 0;

        if (!Number.isFinite(x) || !Number.isFinite(y)) return;
        minimapState.targetX = x;
        minimapState.targetY = y;
        if (Number.isFinite(camDeg)) minimapState.targetCamDeg = ((camDeg % 360) + 360) % 360;
        if (Number.isFinite(entDeg)) minimapState.targetEntDeg = ((entDeg % 360) + 360) % 360;
        minimapState.inVehicle = inVeh;
        minimapState.speedKmh = Number.isFinite(speedKmh) ? speedKmh : 0;
        minimapState.targetZoom = computeMinimapTargetZoom(inVeh, minimapState.speedKmh);

        if (settings.mapMode === 'CAR') {
            applyMinimapVisibility();
        }
        scheduleMinimapRender();
    }

    function handleMinimapJobCp(rawPayload) {
        if (typeof rawPayload !== 'string') return;
        const parts = rawPayload.split('|');
        const active = parts[0] === '1' || parts[0] === 'true';
        const x = parts.length >= 2 ? parseFloat(parts[1]) : 0;
        const y = parts.length >= 3 ? parseFloat(parts[2]) : 0;
        const kind = parts.length >= 4 ? parseInt(parts[3], 10) : 3;
        const z = parts.length >= 5 ? parseFloat(parts[4]) : NaN;

        const nextActive = active && Number.isFinite(x) && Number.isFinite(y);
        const nextX = Number.isFinite(x) ? x : 0;
        const nextY = Number.isFinite(y) ? y : 0;
        const nextKind = Number.isFinite(kind) ? kind : 3;

        if (!nextActive || (minimapState.nativeJobRoute && Math.hypot(minimapState.nativeJobRoute.destX - nextX, minimapState.nativeJobRoute.destY - nextY) > 25)) {
            minimapState.nativeJobRoute = null;
        }

        minimapState.jobCpActive = nextActive;
        minimapState.jobCpX = nextX;
        minimapState.jobCpY = nextY;
        minimapState.jobCpKind = nextKind;

        if (isCefAvailable) {
            if (nextActive) {
                const mode = nextKind === 2 ? 'race' : 'job';
                if (Number.isFinite(z)) emitCef('gps:setTarget', nextX, nextY, z, mode);
                else emitCef('gps:setTarget', nextX, nextY, mode);
            } else {
                emitCef('gps:clearTarget', 'job');
            }
        }

        refreshMinimapRoute(true);
        renderMinimapFrame();
    }

    function handleMinimapWaypoint(rawPayload) {
        if (typeof rawPayload !== 'string') return;
        const parts = rawPayload.split('|');
        const active = parts[0] === '1' || parts[0] === 'true';
        const x = parts.length >= 2 ? parseFloat(parts[1]) : 0;
        const y = parts.length >= 3 ? parseFloat(parts[2]) : 0;
        const z = parts.length >= 5 ? parseFloat(parts[4]) : NaN;

        const nextActive = active && Number.isFinite(x) && Number.isFinite(y);
        const nextX = Number.isFinite(x) ? x : 0;
        const nextY = Number.isFinite(y) ? y : 0;

        if (!nextActive || (minimapState.nativeWpRoute && Math.hypot(minimapState.nativeWpRoute.destX - nextX, minimapState.nativeWpRoute.destY - nextY) > 25)) {
            minimapState.nativeWpRoute = null;
        }

        sendPack('setWayPoint', {status:nextActive});
        minimapState.wpActive = nextActive;
        minimapState.wpX = nextX;
        minimapState.wpY = nextY;

        if (isCefAvailable) {
            if (nextActive) {
                if (Number.isFinite(z)) emitCef('gps:setTarget', nextX, nextY, z, 'waypoint');
                else emitCef('gps:setTarget', nextX, nextY, 'waypoint');
            } else {
                emitCef('gps:clearTarget', 'waypoint');
            }
        }

        refreshMinimapRoute(true);
        renderMinimapFrame();
    }

    // Legacy backwards-compat router
    function handleMinimapCheckpoint(rawPayload) {
        if (typeof rawPayload !== 'string') return;
        const parts = rawPayload.split('|');
        const kind = parts.length >= 4 ? parseInt(parts[3], 10) : 1;
        if (kind === 2 || kind === 3) {
            handleMinimapJobCp(rawPayload);
        } else {
            handleMinimapWaypoint(rawPayload);
        }
    }

    function handleNativeGpsRoute(rawPayload) {
        const parsed = parseNativeRoutePayload(rawPayload);
        if (!parsed) return;

        if (parsed.status === 'clear') {
            if (parsed.channel === 'job' || parsed.channel === 'all') {
                minimapState.nativeJobRoute = null;
                if (parsed.channel === 'job') minimapState.jobCpActive = false;
            }
            if (parsed.channel === 'waypoint' || parsed.channel === 'all') {
                minimapState.nativeWpRoute = null;
                if (parsed.channel === 'waypoint') minimapState.wpActive = false;
            }
            refreshMinimapRoute(true);
            renderMinimapFrame();
            return;
        }

        if (parsed.status === 'fallback') {
            if (parsed.channel === 'job') minimapState.nativeJobRoute = null;
            else minimapState.nativeWpRoute = null;
            refreshMinimapRoute(true);
            renderMinimapFrame();
            return;
        }

        if (parsed.status === 'ok') {
            if (parsed.channel === 'job') {
                minimapState.nativeJobRoute = parsed;
                if (minimapState.jobCpActive && isMatchingNativeChannelRoute(parsed, minimapState.jobCpX, minimapState.jobCpY)) {
                    refreshMinimapRoute(true);
                    renderMinimapFrame();
                }
            } else {
                minimapState.nativeWpRoute = parsed;
                if (minimapState.wpActive && isMatchingNativeChannelRoute(parsed, minimapState.wpX, minimapState.wpY)) {
                    refreshMinimapRoute(true);
                    renderMinimapFrame();
                }
            }
        }
    }

    function applyMinimapStyle(styleKey, broadcastServer = false) {
        const clean = sanitizeMapStyle(styleKey);
        settings.mapStyle = clean;
        if (DOM.minimapWrap) DOM.minimapWrap.setAttribute('data-map-style', clean);
        if (DOM.mmImage) {
            const nextSrc = MINIMAP_TEXTURES[clean];
            if (DOM.mmImage.getAttribute('src') !== nextSrc) {
                DOM.mmImage.setAttribute('src', nextSrc);
            }
        }
        try {
            localStorage.setItem(MAP_STYLE_KEY, clean);
        } catch {
            // Abaikan
        }
        if (broadcastServer && isCefAvailable) {
            emitCef('map:setStyle', clean);
        }
    }

    function applyMinimapVisibility() {
        if (!DOM.minimapWrap) return;
        const inCar = vehicleState.show || minimapState.inVehicle;
        let showMap = true;
        if (!editorActive) {
            if (settings.mapMode === 'NEVER') showMap = false;
            else if (settings.mapMode === 'CAR') showMap = inCar;
        }
        DOM.minimapWrap.classList.toggle('hidden', !showMap);
        if (showMap) {
            renderMinimapFrame();
        }
    }

    function syncMinimapWithServer() {
        applyMinimapVisibility();
        // Radar bawaan GTA:SA selalu disembunyikan — CEF Minimap mengambil alih penuh
        if (!isCefAvailable) return;
        if (lastMinimapSent !== false) {
            lastMinimapSent = false;
            emitCef('hud:minimap', false);
        }
    }

    function applyGroupTransforms() {
        const map = [
            ['playerInfo', DOM.playerInfo, false],
            ['compass', DOM.compass, true],
            ['status', DOM.statusGroup, false],
            ['vehicle', DOM.vehicleGroup, false],
            ['minimap', DOM.minimapWrap, false]
        ];
        for (const [key, el, centeredX] of map) {
            if (!el) continue;
            const l = settings.layout[key] || { dx: 0, dy: 0, scale: 1 };
            const dx = Math.round(Number(l.dx) || 0);
            const dy = Math.round(Number(l.dy) || 0);
            const sc = Math.max(0.75, Math.min(1.45, Number(l.scale) || 1));
            el.style.transform = centeredX
                ? `translate(calc(-50% + ${dx}px), ${dy}px) scale(${sc.toFixed(2)})`
                : `translate(${dx}px, ${dy}px) scale(${sc.toFixed(2)})`;
        }
    }

    function applySettings() {
        const isGta6 = !editorActive && settings.hudStyle === 'gta6';
        document.body.classList.toggle('hud-style-gta6', isGta6);
        document.body.classList.toggle('evo-hide', settings.hideOverlay && !editorActive);
        $('hud-hide').setAttribute('aria-pressed', String(settings.hideOverlay));
        $('hud-mute').setAttribute('aria-pressed', String(settings.muteAlerts));
        const voice = $('kirp-voice-pill');
        const voiceParent = isGta6 ? DOM.hudContainer : DOM.statusGroup;
        if (voice.parentNode !== voiceParent) voiceParent.prepend(voice);
        if (DOM.gta6Root) DOM.gta6Root.hidden = !isGta6;

        // Cinematic Bars
        if (DOM.cinematicTop) DOM.cinematicTop.classList.toggle('hidden', !settings.cinematic);
        if (DOM.cinematicBottom) DOM.cinematicBottom.classList.toggle('hidden', !settings.cinematic);

        // Player Info
        if (DOM.playerInfo) {
            DOM.playerInfo.classList.toggle('hidden', !settings.showPlayerInfo && !editorActive);
            DOM.playerInfo.setAttribute('data-pinfo-style', String(settings.pinfoStyle || 1));
        }
        if (DOM.pinfoLogo) DOM.pinfoLogo.classList.toggle('hidden', !settings.pinfo.logo);
        if (DOM.pinfoId) DOM.pinfoId.classList.toggle('hidden', !settings.pinfo.id);
        if (DOM.pinfoTime) DOM.pinfoTime.classList.toggle('hidden', !settings.pinfo.time);
        if (DOM.pinfoDate) DOM.pinfoDate.classList.toggle('hidden', !settings.pinfo.date);
        if (DOM.pinfoBank) DOM.pinfoBank.classList.toggle('hidden', !settings.pinfo.bank);
        if (DOM.pinfoCash) DOM.pinfoCash.classList.toggle('hidden', !settings.pinfo.cash);
        if (DOM.pinfoJob) DOM.pinfoJob.classList.toggle('hidden', !settings.pinfo.job);

        // GTA VI Cash/Bank sync
        if (DOM.gta6MoneyCash) DOM.gta6MoneyCash.hidden = !settings.pinfo.cash;
        if (DOM.gta6MoneyBank) DOM.gta6MoneyBank.hidden = !settings.pinfo.bank;

        // Compass & Postal
        if (DOM.compass) {
            DOM.compass.classList.toggle('hidden', !shouldShowByMode(settings.compassMode));
        }
        if (DOM.postalChip) {
            DOM.postalChip.classList.toggle('hidden', !shouldShowByMode(settings.postalMode));
        }

        // Status Style & Colors
        const stStyle = Math.max(1, Math.min(7, parseInt(settings.statusStyle, 10) || 1));
        if (DOM.statusGroup) {
            DOM.statusGroup.classList.toggle('hidden', settings.hideStatus && !editorActive);
            DOM.statusGroup.setAttribute('data-status-style', String(stStyle));
        }
        rebuildStatusRingGeometry(stStyle);

        for (const key of Object.keys(DOM.stats)) {
            const col = settings.colors[key];
            const el = DOM.stats[key]?.el;
            if (el && col) {
                el.style.setProperty('--st-color', col);
            }
        }

        // Speedometer Style (1..4) & Colors
        const spStyle = Math.max(1, Math.min(4, parseInt(settings.speedoStyle, 10) || 1));
        if (DOM.vehicleGroup) DOM.vehicleGroup.setAttribute('data-speedo-style', String(spStyle));
        if (DOM.speedo1) DOM.speedo1.classList.toggle('hidden', spStyle !== 1);
        if (DOM.speedo2) DOM.speedo2.classList.toggle('hidden', spStyle !== 2);
        if (DOM.speedo3) DOM.speedo3.classList.toggle('hidden', spStyle !== 3);
        if (DOM.speedo4) DOM.speedo4.classList.toggle('hidden', spStyle !== 4);

        if (DOM.speedArc) DOM.speedArc.style.stroke = settings.colors.speed;
        if (DOM.fuelArc) DOM.fuelArc.style.stroke = settings.colors.fuel;
        if (DOM.s3Arc) DOM.s3Arc.style.stroke = settings.colors.speed;
        if (DOM.s3FuelRing) DOM.s3FuelRing.style.stroke = settings.colors.fuel;
        if (DOM.s3EngRing) DOM.s3EngRing.style.stroke = settings.colors.engine;
        if (DOM.s2Fuel) DOM.s2Fuel.style.background = settings.colors.fuel;
        if (DOM.s2Eng) DOM.s2Eng.style.background = settings.colors.engine;
        if (DOM.s4Fuel) DOM.s4Fuel.style.background = settings.colors.fuel;
        if (DOM.s4Eng) DOM.s4Eng.style.background = settings.colors.engine;

        // CEF Minimap Shape & Theme
        if (DOM.minimapWrap) {
            const shape = settings.mapShape === 'circle' ? 'circle' : 'square';
            DOM.minimapWrap.setAttribute('data-map-shape', shape);
        }
        applyMinimapStyle(settings.mapStyle, false);

        applyGroupTransforms();
        syncSettingsControlsUI();
        updateStatusUI();
        updateVehicleUI();
    }

    function syncSettingsControlsUI() {
        const isGta6 = !editorActive && settings.hudStyle === 'gta6';
        document.querySelectorAll('.hud-model-btn').forEach((btn) => {
            btn.classList.toggle('active', btn.getAttribute('data-hud-style') === (isGta6 ? 'gta6' : 'classic'));
        });

        // Segmented groups
        document.querySelectorAll('.tuff-seg-group').forEach((grp) => {
            const key = grp.getAttribute('data-seg');
            const curVal = String(settings[key] ?? '');
            grp.querySelectorAll('.tuff-seg-btn').forEach((btn) => {
                btn.classList.toggle('is-active', btn.getAttribute('data-val') === curVal);
            });
        });

        // Speedometer & Status pickers
        document.querySelectorAll('[data-speedo-pick]').forEach((btn) => {
            btn.classList.toggle('is-active', Number(btn.getAttribute('data-speedo-pick')) === Number(settings.speedoStyle));
        });
        document.querySelectorAll('[data-status-pick]').forEach((btn) => {
            btn.classList.toggle('is-active', Number(btn.getAttribute('data-status-pick')) === Number(settings.statusStyle));
        });

        // Toggles
        if (DOM.toggleCinematic) DOM.toggleCinematic.checked = Boolean(settings.cinematic);
        if (DOM.toggleHideSpeedo) DOM.toggleHideSpeedo.checked = Boolean(settings.hideSpeedo);
        if (DOM.toggleSeatbeltAlert) DOM.toggleSeatbeltAlert.checked = Boolean(settings.seatbeltAlert);
        if (DOM.toggleLowFuelAlert) DOM.toggleLowFuelAlert.checked = Boolean(settings.lowFuelAlert);
        if (DOM.toggleShowPinfo) DOM.toggleShowPinfo.checked = Boolean(settings.showPlayerInfo);
        if (DOM.toggleHideStatus) DOM.toggleHideStatus.checked = Boolean(settings.hideStatus);

        // Specific Player Info checkboxes
        document.querySelectorAll('[data-pinfo-key]').forEach((inp) => {
            const k = inp.getAttribute('data-pinfo-key');
            if (k && k in settings.pinfo) inp.checked = Boolean(settings.pinfo[k]);
        });

        // Threshold sliders
        document.querySelectorAll('[data-th-key]').forEach((inp) => {
            const k = inp.getAttribute('data-th-key');
            if (k && k in settings.thresholds) {
                inp.value = String(settings.thresholds[k]);
                const lbl = document.querySelector(`[data-th-val="${k}"]`);
                if (lbl) lbl.textContent = `${settings.thresholds[k]}%`;
            }
        });

        // Color inputs
        document.querySelectorAll('[data-color-key]').forEach((inp) => {
            const k = inp.getAttribute('data-color-key');
            if (k && settings.colors[k]) inp.value = settings.colors[k];
        });
    }

    // ==========================================
    // Status, Info, Meta & Vehicle Updaters
    // ==========================================
    function updateStatusUI() {
        const vals = statusState;
        const th = settings.thresholds;

        const visibilityRules = {
            health: editorActive || vals.health <= th.health,
            armor: editorActive || (vals.armor > 0 && vals.armor <= th.armor),
            hunger: editorActive || vals.hunger <= th.hunger,
            thirst: editorActive || vals.thirst <= th.thirst,
            stress: editorActive || (vals.stress > 0 && vals.stress >= th.stress),
            stamina: editorActive || (vals.stamina < 100 && vals.stamina <= th.stamina),
            oxygen: editorActive || (vals.oxygen < 100 && vals.oxygen <= th.oxygen)
        };

        for (const key of Object.keys(DOM.stats)) {
            const item = DOM.stats[key];
            if (!item || !item.el) continue;
            const pct = clampPct(vals[key]);
            item.el.classList.toggle('hidden', !visibilityRules[key]);
            item.el.dataset.value = pct + '%';
            item.el.style.setProperty('--level', pct + '%');
            if (key === 'stress') {
                item.el.classList.toggle('is-low', pct >= 80);
            } else {
                item.el.classList.toggle('is-low', pct <= 20);
            }
            if (key === 'health') {
                item.el.classList.toggle('is-dead', pct <= 0);
            }
            setRingStroke(item.ring, pct);
            if (item.vfill) item.vfill.style.height = `${pct}%`;
            if (item.bar) item.bar.style.width = `${pct}%`;
        }

        // Sync GTA VI HUD Status Bars (100% Utuh)
        if (DOM.gta6FillHealth) {
            DOM.gta6FillHealth.style.width = `${clampPct(vals.health)}%`;
            DOM.gta6RowHealth.classList.toggle('low', vals.health <= 25);
        }
        if (DOM.gta6RowArmor && DOM.gta6FillArmor) {
            DOM.gta6RowArmor.hidden = vals.armor <= 0;
            DOM.gta6FillArmor.style.width = `${clampPct(vals.armor)}%`;
        }
        if (DOM.gta6RowHunger && DOM.gta6FillHunger) {
            DOM.gta6RowHunger.hidden = false;
            DOM.gta6FillHunger.style.width = `${clampPct(vals.hunger)}%`;
            DOM.gta6RowHunger.classList.toggle('low', vals.hunger <= 25);
        }
        if (DOM.gta6RowThirst && DOM.gta6FillThirst) {
            DOM.gta6RowThirst.hidden = false;
            DOM.gta6FillThirst.style.width = `${clampPct(vals.thirst)}%`;
            DOM.gta6RowThirst.classList.toggle('low', vals.thirst <= 25);
        }
        if (DOM.gta6RowStress && DOM.gta6FillStress) {
            DOM.gta6RowStress.hidden = vals.stress <= 0;
            DOM.gta6FillStress.style.width = `${clampPct(vals.stress)}%`;
            DOM.gta6RowStress.classList.toggle('low', vals.stress >= 70);
        }
    }

    function updateStatus(health, armor, hunger, thirst, stamina, oxygen, stress) {
        if (typeof health !== 'undefined' && health !== null) statusState.health = parseInt(health, 10) || 0;
        if (typeof armor !== 'undefined' && armor !== null) statusState.armor = parseInt(armor, 10) || 0;
        if (typeof hunger !== 'undefined' && hunger !== null) statusState.hunger = parseInt(hunger, 10) || 0;
        if (typeof thirst !== 'undefined' && thirst !== null) statusState.thirst = parseInt(thirst, 10) || 0;
        if (typeof stamina !== 'undefined' && stamina !== null) statusState.stamina = clampPct(stamina);
        if (typeof oxygen !== 'undefined' && oxygen !== null) statusState.oxygen = clampPct(oxygen);
        if (typeof stress !== 'undefined' && stress !== null) statusState.stress = parseInt(stress, 10) || 0;
        const v = statusState;
        sendPack('player', {fields:{Health:v.health, Armor:v.armor, Hunger:v.hunger, Thrist:v.thirst,
            Stamina:v.stamina, Oxygen:v.oxygen, Stress:v.stress}});
        updateStatusUI();
    }

    function updateInfo(name, id, cash, bank) {
        sendPack('player', {fields:{ID:id, Money:cash, Bank:bank}});
        if (typeof name !== 'undefined' && name !== null) {
            if (DOM.serverName) DOM.serverName.textContent = String(name);
            if (DOM.gta6ServerName) DOM.gta6ServerName.textContent = String(name).toUpperCase();
        }
        if (typeof id !== 'undefined' && id !== null) {
            const idNum = String(id).replace(/^ID:\s*/i, '').trim();
            if (DOM.serverId) DOM.serverId.textContent = `ID ${idNum}`;
            if (DOM.gta6ServerId) DOM.gta6ServerId.textContent = idNum;
        }
        if (typeof cash !== 'undefined' && cash !== null) {
            const fmtCash = formatCurrency(cash);
            if (DOM.cashValue) DOM.cashValue.textContent = fmtCash;
            if (DOM.gta6Cash) DOM.gta6Cash.textContent = fmtCash;
        }
        if (typeof bank !== 'undefined' && bank !== null) {
            const fmtBank = formatCurrency(bank);
            if (DOM.bankValue) DOM.bankValue.textContent = fmtBank;
            if (DOM.gta6Bank) DOM.gta6Bank.textContent = fmtBank;
        }
    }

    function updateMeta(jobText, headingText, zoneText, streetText, postalText) {
        sendPack('player', {fields:{Job:jobText}});
        sendPack('updateSpeedometer', {heading:headingText, street:streetText, zone:zoneText});
        sendPack('updatePostal', {code:postalText});
        if (DOM.jobValue && typeof jobText === 'string' && jobText.trim() !== '') {
            DOM.jobValue.textContent = jobText.trim();
        }
        if (DOM.compassDir && typeof headingText === 'string' && headingText.trim() !== '') {
            DOM.compassDir.textContent = headingText.trim();
        }
        if (DOM.compassZone && typeof zoneText === 'string' && zoneText.trim() !== '') {
            DOM.compassZone.textContent = zoneText.trim();
        }
        if (DOM.compassStreet && typeof streetText === 'string') {
            const clean = streetText.trim();
            DOM.compassStreet.textContent = clean;
            DOM.compassStreet.parentElement.classList.toggle('hidden', clean === '');
        }
        if (DOM.postalVal && typeof postalText === 'string' && postalText.trim() !== '') {
            DOM.postalVal.textContent = postalText.trim();
        }
    }

    let serverClock = false;
    function updateTelemetry(time, date, online, weapon, ammo, weaponId) {
        sendPack('player', {fields:{Time:time, Date:date}});
        sendPack(weaponId > 0 && ammo > 0 ? 'updateAmmo' : 'hideAmmo', {ammoTotal:ammo});
        if (/^\d{2}:\d{2}$/.test(time) && /^\d{2}\/\d{2}\/\d{4}$/.test(date)) {
            serverClock = true;
            DOM.clockValue.textContent = time;
            DOM.dateValue.textContent = date;
        }
        const count = $('hud-online');
        count.hidden = !Number.isInteger(online) || online < 0;
        count.textContent = count.hidden ? '' : online + ' online ·';
        const line = $('hud-weapon');
        const armed = weaponId > 0 && typeof weapon === 'string' && weapon.trim();
        const hasAmmo = weaponId >= 16 && weaponId <= 43 && Number.isInteger(ammo) && ammo >= 0;
        line.classList.toggle('hidden', !armed);
        line.textContent = armed ? weapon + (hasAmmo ? ' · ' + ammo : '') : '';
    }

    function updateLocalClock() {
        if (serverClock) return;
        const now = new Date();
        const hh = String(now.getHours()).padStart(2, '0');
        const mm = String(now.getMinutes()).padStart(2, '0');
        const dd = String(now.getDate()).padStart(2, '0');
        const mo = String(now.getMonth() + 1).padStart(2, '0');
        const yyyy = String(now.getFullYear());
        if (DOM.clockValue) DOM.clockValue.textContent = `${hh}:${mm}`;
        if (DOM.dateValue) DOM.dateValue.textContent = `${dd}/${mo}/${yyyy}`;
    }

    function updateVehicleUI(visibilityChanged = true) {
        const showGta6Veh = Boolean(!settings.hideSpeedo && vehicleState.show);
        const showTuffVeh = Boolean(editorActive || (!settings.hideSpeedo && vehicleState.show));

        if (DOM.gta6Vehicle) DOM.gta6Vehicle.hidden = !showGta6Veh;
        const group = DOM.vehicleGroup;
        if (showTuffVeh) {
            group.classList.remove('hidden', 'evo-leaving');
        } else if (window.matchMedia('(prefers-reduced-motion: reduce)').matches) {
            group.classList.add('hidden');
        } else if (!group.classList.contains('hidden')) {
            group.classList.add('evo-leaving');
        }

        DOM.minimapWrap.classList.toggle('hide-waypoint', !shouldShowByMode(settings.waypointMode));
        if (visibilityChanged) {
            DOM.compass.classList.toggle('hidden', !shouldShowByMode(settings.compassMode));
            DOM.postalChip.classList.toggle('hidden', !shouldShowByMode(settings.postalMode));
            syncMinimapWithServer();
        }

        if (!showTuffVeh && !showGta6Veh) return;

        const isKmh = settings.speedUnit !== 'mph';
        const unit = isKmh ? 'KMH' : 'MPH';
        const rawSpeed = editorActive && !vehicleState.show ? 88 : vehicleState.speed;
        const displaySpeed = isKmh ? rawSpeed : Math.round(rawSpeed * 0.621371);
        const fuelPct = clampPct(vehicleState.fuel);
        const engPct = clampPct(vehicleState.engine);

        // Sync GTA VI Vehicle HUD (100% Utuh)
        if (DOM.gta6Speed) DOM.gta6Speed.textContent = String(displaySpeed);
        if (DOM.gta6SpeedUnit) DOM.gta6SpeedUnit.textContent = unit;
        if (DOM.gta6RingEngine && DOM.gta6ChipEngine) {
            DOM.gta6RingEngine.style.strokeDashoffset = (62.83 * (1 - engPct / 100)).toFixed(2);
            DOM.gta6ChipEngine.classList.toggle('warn', engPct <= 70 && engPct > 40);
            DOM.gta6ChipEngine.classList.toggle('low', engPct <= 40);
        }
        if (DOM.gta6RingFuel && DOM.gta6ChipFuel) {
            DOM.gta6RingFuel.style.strokeDashoffset = (62.83 * (1 - fuelPct / 100)).toFixed(2);
            DOM.gta6ChipFuel.classList.toggle('low', fuelPct <= 20);
        }
        if (DOM.gta6ChipBelt) {
            DOM.gta6ChipBelt.classList.toggle('unbuckled', !vehicleState.seatbelt);
            DOM.gta6ChipBelt.classList.toggle('buckled', vehicleState.seatbelt);
        }
        if (DOM.gta6IndEngine) {
            DOM.gta6IndEngine.classList.toggle('is-on', vehicleState.engineOn);
            DOM.gta6IndEngine.textContent = vehicleState.engineOn ? 'MESIN ON' : 'MESIN OFF';
        }
        if (DOM.gta6IndLights) {
            DOM.gta6IndLights.classList.toggle('is-lights', vehicleState.lightsOn);
            DOM.gta6IndLights.textContent = vehicleState.lightsOn ? 'LAMPU ON' : 'LAMPU';
        }
        if (DOM.gta6IndLock) {
            DOM.gta6IndLock.classList.toggle('is-locked', vehicleState.locked);
            DOM.gta6IndLock.textContent = vehicleState.locked ? 'KUNCI' : 'BUKA';
        }

        const maxDial = isKmh ? 240 : 150;
        const speedRatio = Math.max(0, Math.min(1, displaySpeed / maxDial));

        // Style 1: Tuff Arc Dial
        if (DOM.speedVal) DOM.speedVal.textContent = String(displaySpeed);
        if (DOM.speedUnit) DOM.speedUnit.textContent = unit;
        if (DOM.fuelPct) DOM.fuelPct.textContent = `${fuelPct}%`;
        if (DOM.enginePct) DOM.enginePct.textContent = `${engPct}%`;
        $('evo-needle').style.transform = 'rotate(' + (270 * speedRatio) + 'deg)';
        DOM.dialFuel.textContent = fuelPct + '%';
        DOM.dialFuel.classList.toggle('is-low', fuelPct <= 20);
        if (DOM.speedArc) {
            DOM.speedArc.style.strokeDashoffset = (100 * (1 - speedRatio)).toFixed(2);
            DOM.speedArc.classList.toggle('is-redline', speedRatio >= 0.82);
        }
        if (DOM.fuelArc) {
            DOM.fuelArc.style.strokeDashoffset = (100 - fuelPct).toFixed(2);
            DOM.fuelArc.classList.toggle('is-low', fuelPct <= 20);
        }

        // Style 2: Tuff Speed Segmented Bar
        if (DOM.s2Speed) DOM.s2Speed.textContent = String(displaySpeed).padStart(3, '0');
        if (DOM.s2Unit) DOM.s2Unit.textContent = unit;
        if (DOM.s2Fuel) DOM.s2Fuel.style.width = `${fuelPct}%`;
        if (DOM.s2Eng) DOM.s2Eng.style.width = `${engPct}%`;
        if (DOM.s2FuelTxt) DOM.s2FuelTxt.textContent = `${fuelPct}%`;
        if (DOM.s2EngTxt) DOM.s2EngTxt.textContent = `${engPct}%`;
        if (DOM.s2Rpm) {
            const litCount = Math.round(speedRatio * 14);
            Array.from(DOM.s2Rpm.children).forEach((seg, idx) => {
                seg.classList.toggle('is-lit', idx < litCount);
            });
        }

        // Style 3: Tuff Ticked Circle
        if (DOM.s3Speed) DOM.s3Speed.textContent = String(displaySpeed);
        if (DOM.s3Unit) DOM.s3Unit.textContent = unit;
        if (DOM.s3Arc) DOM.s3Arc.style.strokeDashoffset = (364.42 * (1 - speedRatio)).toFixed(2);
        if (DOM.s3FuelRing) DOM.s3FuelRing.style.strokeDashoffset = (100.53 * (1 - fuelPct / 100)).toFixed(2);
        if (DOM.s3EngRing) DOM.s3EngRing.style.strokeDashoffset = (100.53 * (1 - engPct / 100)).toFixed(2);

        // Style 4: Tuff Minimal Digital
        if (DOM.s4Speed) DOM.s4Speed.textContent = String(displaySpeed).padStart(3, '0');
        if (DOM.s4Unit) DOM.s4Unit.textContent = unit;
        if (DOM.s4Fuel) DOM.s4Fuel.style.width = `${fuelPct}%`;
        if (DOM.s4Eng) DOM.s4Eng.style.width = `${engPct}%`;

        // Vehicle Status Chips
        if (DOM.indEngine) {
            DOM.indEngine.classList.toggle('is-on', vehicleState.engineOn);
            DOM.indEngine.classList.toggle('is-off', !vehicleState.engineOn);
            if (DOM.indEngineText) DOM.indEngineText.textContent = vehicleState.engineOn ? `MESIN ${engPct}%` : 'MESIN OFF';
        }
        if (DOM.indLights) {
            DOM.indLights.classList.toggle('is-lights-on', vehicleState.lightsOn);
            DOM.indLights.classList.toggle('is-off', !vehicleState.lightsOn);
            if (DOM.indLightsText) DOM.indLightsText.textContent = vehicleState.lightsOn ? 'LAMPU ON' : 'LAMPU';
        }
        if (DOM.indLock) {
            DOM.indLock.classList.toggle('is-locked', vehicleState.locked);
            DOM.indLock.classList.toggle('is-unlocked', !vehicleState.locked);
            if (DOM.indLockText) DOM.indLockText.textContent = vehicleState.locked ? 'KUNCI' : 'BUKA';
        }
        if (DOM.indSeatbelt) {
            DOM.indSeatbelt.classList.toggle('is-on', vehicleState.seatbelt);
            DOM.indSeatbelt.classList.toggle('is-warn', !vehicleState.seatbelt);
            if (DOM.indSeatbeltText) DOM.indSeatbeltText.textContent = vehicleState.seatbelt ? 'SABUK' : 'LEPAS';
        }

        // Peringatan suara ringan anti-spam (hanya saat berkendara nyata)
        const nowTs = Date.now();
        if (!settings.muteAlerts && vehicleState.show && vehicleState.engineOn) {
            if (settings.lowFuelAlert && fuelPct <= 20 && nowTs - lastLowFuelChimeAt > 15000) {
                lastLowFuelChimeAt = nowTs;
                playTuffCue(TUFF_AUDIO_LOWFUEL, 0.14);
            }
            if (settings.seatbeltAlert && !vehicleState.seatbelt && vehicleState.speed >= 35 && nowTs - lastSeatbeltChimeAt > 12000) {
                lastSeatbeltChimeAt = nowTs;
                playTuffCue(TUFF_AUDIO_CHIME, 0.12);
            }
        }
    }

    function updateVehicle(show, speed, fuel, engine, seatbelt, engineOn, lightsOn, locked) {
        const changed = vehicleState.show !== Boolean(show);
        vehicleState.show = Boolean(show);
        vehicleState.speed = Math.max(0, parseInt(speed, 10) || 0);
        vehicleState.fuel = parseInt(fuel, 10) || 0;
        vehicleState.engine = parseInt(engine, 10) || 0;
        vehicleState.seatbelt = Boolean(seatbelt);
        if (typeof engineOn !== 'undefined') vehicleState.engineOn = Boolean(engineOn);
        if (typeof lightsOn !== 'undefined') vehicleState.lightsOn = Boolean(lightsOn);
        if (typeof locked !== 'undefined') vehicleState.locked = Boolean(locked);
        const v = vehicleState;
        if (changed) sendPack('toggleSpeedometer', {visible:v.show, inVehicle:v.show});
        sendPack('updateSpeedometer', {speed:v.speed, fuel:v.fuel, engineHealth:v.engine,
            engineRunning:v.engineOn, seatbelt:v.seatbelt, lightsOn:v.lightsOn, doorLocked:v.locked});
        updateVehicleUI(changed);
    }

    // ==========================================
    // GF-UI Alerts, Progress Bar, Left Help Text, ID Card & Hotbar
    // ==========================================
    let sharedAudioCtx = null;
    function playAnnouncementChime() {
        try {
            const AudioCtx = window.AudioContext || window.webkitAudioContext;
            if (!AudioCtx) return;
            if (!sharedAudioCtx) sharedAudioCtx = new AudioCtx();
            if (sharedAudioCtx.state === 'suspended') sharedAudioCtx.resume().catch(() => {});
            const now = sharedAudioCtx.currentTime;
            const notes = [
                { freq: 783.99, start: 0.0, dur: 0.16, peak: 0.16 },
                { freq: 1046.5, start: 0.13, dur: 0.28, peak: 0.18 }
            ];
            for (const n of notes) {
                const osc = sharedAudioCtx.createOscillator();
                const gain = sharedAudioCtx.createGain();
                osc.type = 'sine';
                osc.frequency.setValueAtTime(n.freq, now + n.start);
                gain.gain.setValueAtTime(0.0001, now + n.start);
                gain.gain.exponentialRampToValueAtTime(n.peak, now + n.start + 0.025);
                gain.gain.exponentialRampToValueAtTime(0.0001, now + n.start + n.dur);
                osc.connect(gain);
                gain.connect(sharedAudioCtx.destination);
                osc.start(now + n.start);
                osc.stop(now + n.start + n.dur + 0.02);
            }
        } catch {
            // Abaikan
        }
    }

    const GF_ICONS = {
        success: 'M20 6L9 17l-5-5',
        error: 'M18 6L6 18M6 6l12 12',
        danger: 'M18 6L6 18M6 6l12 12',
        warning: 'M12 9v4m0 4h.01M10.3 3.86L1.82 18a2 2 0 001.71 3h16.94a2 2 0 001.71-3L13.7 3.86a2 2 0 00-3.4 0z',
        gold: 'M12 2l2.9 6.26L22 9.27l-5 4.87 1.18 6.88L12 17.77l-6.18 3.25L7 14.14 2 9.27l7.1-1.01L12 2z',
        dm: 'M21 15a2 2 0 01-2 2H7l-4 4V5a2 2 0 012-2h14a2 2 0 012 2z',
        info: 'M12 16v-4m0-4h.01M22 12a10 10 0 11-20 0 10 10 0 0120 0z'
    };

    function createGfIconBadge(tone) {
        const badge = document.createElement('div');
        badge.className = 'gf-toast-icon';
        const svg = document.createElementNS(SVG_NS, 'svg');
        svg.setAttribute('viewBox', '0 0 24 24');
        svg.setAttribute('width', '18');
        svg.setAttribute('height', '18');
        svg.setAttribute('fill', 'none');
        svg.setAttribute('stroke', 'currentColor');
        svg.setAttribute('stroke-width', '2.4');
        svg.setAttribute('stroke-linecap', 'round');
        svg.setAttribute('stroke-linejoin', 'round');
        const p = document.createElementNS(SVG_NS, 'path');
        p.setAttribute('d', GF_ICONS[tone] || GF_ICONS.info);
        svg.appendChild(p);
        badge.appendChild(svg);
        return badge;
    }

    const ALLOWED_BANNER_TONES = new Set(['gold', 'warning', 'danger', 'dm', 'info', 'success']);
    function showBanner(tone, title, message, durationMs, withSound) {
        if (!DOM.bannerStack) return;
        const safeTone = ALLOWED_BANNER_TONES.has(tone) ? tone : 'gold';
        const duration = Math.max(2500, Math.min(12000, parseInt(durationMs, 10) || 7500));
        while (DOM.bannerStack.children.length >= 2) DOM.bannerStack.removeChild(DOM.bannerStack.firstElementChild);

        const bannerEl = document.createElement('div');
        bannerEl.className = `hud-banner hud-banner--${safeTone}`;
        bannerEl.appendChild(createGfIconBadge(safeTone));

        const textWrap = document.createElement('div');
        textWrap.className = 'gf-toast-text';
        const titleEl = document.createElement('div');
        titleEl.className = 'hud-banner__title';
        titleEl.textContent = String(title || 'PENGUMUMAN');
        const msgEl = document.createElement('div');
        msgEl.className = 'hud-banner__message';
        msgEl.textContent = String(message || '');
        textWrap.append(titleEl, msgEl);
        bannerEl.appendChild(textWrap);

        const barEl = document.createElement('div');
        barEl.className = 'gf-toast-bar';
        barEl.style.animationDuration = `${duration}ms`;
        bannerEl.appendChild(barEl);

        DOM.bannerStack.appendChild(bannerEl);
        requestAnimationFrame(() => bannerEl.classList.add('is-visible'));
        if (Boolean(withSound)) playAnnouncementChime();

        setTimeout(() => {
            bannerEl.classList.remove('is-visible');
            setTimeout(() => {
                if (bannerEl.parentNode === DOM.bannerStack) DOM.bannerStack.removeChild(bannerEl);
            }, 240);
        }, duration);
    }

    const ALLOWED_TOAST_TONES = new Set(['success', 'gold', 'warning', 'error', 'danger', 'info']);
    function showToast(tone, title, message, durationMs) {
        if (!DOM.toastStack) return;
        const safeTone = ALLOWED_TOAST_TONES.has(tone) ? tone : 'info';
        const duration = Math.max(1500, Math.min(10000, parseInt(durationMs, 10) || 4200));
        while (DOM.toastStack.children.length >= 4) DOM.toastStack.removeChild(DOM.toastStack.firstElementChild);

        const toastEl = document.createElement('div');
        toastEl.className = `hud-toast hud-toast--${safeTone}`;
        toastEl.appendChild(createGfIconBadge(safeTone));

        const textWrap = document.createElement('div');
        textWrap.className = 'gf-toast-text';
        const titleEl = document.createElement('div');
        titleEl.className = 'hud-toast__title';
        titleEl.textContent = String(title || 'Notifikasi');
        const msgEl = document.createElement('div');
        msgEl.className = 'hud-toast__message';
        msgEl.textContent = String(message || '');
        textWrap.append(titleEl, msgEl);
        toastEl.appendChild(textWrap);

        const barEl = document.createElement('div');
        barEl.className = 'gf-toast-bar';
        barEl.style.animationDuration = `${duration}ms`;
        toastEl.appendChild(barEl);

        DOM.toastStack.appendChild(toastEl);
        requestAnimationFrame(() => toastEl.classList.add('is-visible'));

        setTimeout(() => {
            toastEl.classList.remove('is-visible');
            setTimeout(() => {
                if (toastEl.parentNode === DOM.toastStack) DOM.toastStack.removeChild(toastEl);
            }, 220);
        }, duration);
    }

    let progressRaf = 0;
    let progressHideTimer = 0;
    function startProgress(label, durationMs, canCancel) {
        if (!DOM.gfProgress) return;
        cancelAnimationFrame(progressRaf);
        clearTimeout(progressHideTimer);
        const duration = Math.max(250, Math.min(60000, parseInt(durationMs, 10) || 3000));
        DOM.gfProgress.classList.remove('cancelled');
        DOM.gfProgressLabel.textContent = String(label || 'Memproses...');
        DOM.gfProgressPercent.textContent = '0%';
        DOM.gfProgressFill.style.width = '0%';
        if (DOM.gfProgressCancel) DOM.gfProgressCancel.hidden = !Boolean(canCancel);
        DOM.gfProgress.classList.add('show');

        const startedAt = performance.now();
        const step = (now) => {
            const p = Math.min(1, (now - startedAt) / duration);
            DOM.gfProgressFill.style.width = `${(p * 100).toFixed(2)}%`;
            DOM.gfProgressPercent.textContent = `${Math.round(p * 100)}%`;
            if (p < 1) {
                progressRaf = requestAnimationFrame(step);
            } else {
                progressRaf = 0;
                progressHideTimer = setTimeout(() => DOM.gfProgress.classList.remove('show'), 180);
            }
        };
        progressRaf = requestAnimationFrame(step);
    }

    function endProgress(cancelled) {
        if (!DOM.gfProgress) return;
        cancelAnimationFrame(progressRaf);
        clearTimeout(progressHideTimer);
        progressRaf = 0;
        if (cancelled) {
            DOM.gfProgress.classList.add('cancelled');
            DOM.gfProgressLabel.textContent = 'Dibatalkan';
            progressHideTimer = setTimeout(() => DOM.gfProgress.classList.remove('show', 'cancelled'), 420);
        } else {
            DOM.gfProgressFill.style.width = '100%';
            DOM.gfProgressPercent.textContent = '100%';
            progressHideTimer = setTimeout(() => DOM.gfProgress.classList.remove('show'), 150);
        }
    }

    function renderInlineKeys(container, rawText) {
        container.textContent = '';
        const text = String(rawText || '');
        const regex = /\[([^\]]+)\]/g;
        let lastIndex = 0;
        let match;
        while ((match = regex.exec(text)) !== null) {
            if (match.index > lastIndex) container.appendChild(document.createTextNode(text.slice(lastIndex, match.index)));
            const kbd = document.createElement('kbd');
            kbd.className = 'inline';
            kbd.textContent = match[1];
            container.appendChild(kbd);
            lastIndex = regex.lastIndex;
        }
        if (lastIndex < text.length) container.appendChild(document.createTextNode(text.slice(lastIndex)));
    }

    let helpTextHideGuardUntil = 0;
    function showHelpText(show, key, text) {
        if (!DOM.gfTextUi) return;
        const isShow = (show === true || show === 1 || show === '1' || show === 'true');
        if (!isShow || !text) {
            helpTextHideGuardUntil = Date.now() + 300;
            DOM.gfTextUi.classList.remove('show');
            if (DOM.gfTextUiKey) DOM.gfTextUiKey.textContent = '';
            if (DOM.gfTextUiText) DOM.gfTextUiText.textContent = '';
            return;
        }
        if (Date.now() < helpTextHideGuardUntil) return;
        const safeKey = String(key || '').trim();
        DOM.gfTextUiKey.textContent = safeKey;
        DOM.gfTextUi.classList.toggle('no-key', !safeKey);
        renderInlineKeys(DOM.gfTextUiText, text);
        DOM.gfTextUi.classList.add('show');
    }

    let idCardTimer = null;
    function showIdCard(rawJson) {
        const cardEl = $('ki-idcard');
        if (!cardEl) return;
        let d = null;
        try {
            d = typeof rawJson === 'string' ? JSON.parse(rawJson) : rawJson;
        } catch {
            return;
        }
        if (!d || typeof d !== 'object') return;
        const kind = ['ktp', 'sim', 'bpjs', 'hunt'].includes(String(d.kind || '').toLowerCase()) ? String(d.kind).toLowerCase() : 'ktp';
        if (presentDocument(d)) {
            cardEl.classList.remove('show');
            return;
        }
        cardEl.setAttribute('data-kind', kind);
        const holder = String(d.holder || 'Warga Kota Impian');
        const initials = holder.split(/\s+/).filter(Boolean).slice(0, 2).map((w) => w.charAt(0).toUpperCase()).join('') || 'KI';
        const setTxt = (id, val) => { const el = $(id); if (el) el.textContent = String(val || '-'); };
        setTxt('ki-idcard-issuer', d.issuer || 'PEMERINTAH KOTA IMPIAN');
        setTxt('ki-idcard-title', d.title || 'KARTU IDENTITAS');
        setTxt('ki-idcard-badge', d.badgeNo || 'KI-000001');
        setTxt('ki-idcard-avatar', initials);
        setTxt('ki-idcard-holder', holder);
        setTxt('ki-idcard-dob', `${d.gender || 'Laki-laki'} · ${d.dob || '-'}`);
        setTxt('ki-idcard-origin', d.origin || 'Los Santos');
        setTxt('ki-idcard-phone', d.phone || '-');
        setTxt('ki-idcard-faction', d.faction || 'Warga Sipil');
        setTxt('ki-idcard-status', d.status || 'RESMI · AKTIF');
        cardEl.classList.add('show');
        clearTimeout(idCardTimer);
        idCardTimer = setTimeout(() => cardEl.classList.remove('show'), 7500);
    }

    // Hotbar Slot 1-5 Overlay (TAB Toggle — 0 innerHTML)
    const HOTBAR_AUTO_HIDE_MS = 3000;
    const HOTBAR_ICON_MAP = Object.freeze({
        water: '../inventory/images/water.png',
        burger: '../inventory/images/burger.png',
        medikit: '../inventory/images/medikit.png',
        armour: '../inventory/images/armour.png',
        sprunk: '../inventory/images/sprunk.png',
        burger_chicken: '../inventory/images/burger_chicken.png',
        bandage: '../inventory/images/bandage.png',
        advancedkit: '../inventory/images/advancedkit.png',
        money: '../inventory/images/money.png',
        black_money: '../inventory/images/black_money.png',
        card_id: '../inventory/images/card_id.png',
        driver_license: '../inventory/images/driver_license.png',
        healt_license: '../inventory/images/healt_license.png',
        hunting_license: '../inventory/images/hunting_license.png',
        weed: '../inventory/images/weed.png',
        meth: '../inventory/images/meth.png',
        cocaine: '../inventory/images/cocaine.png',
        scrapmetal: '../inventory/images/scrapmetal.png',
        garbage: '../inventory/images/garbage.png',
        paperbag: '../inventory/images/paperbag.png',
        weapon_wrench: '../inventory/images/WEAPON_WRENCH.png',
        phone: '../inventory/images/phone.png',
        radio: '../inventory/images/radio.png',
        lockpick: '../inventory/images/lockpick.png',
        carkey: '../inventory/images/carkey.png',
        crushed_stone: '../inventory/images/crushed_stone.png',
        furnace_stone: '../inventory/images/furnace_stone.png',
        iron_ingot: '../inventory/images/iron_ingot.png',
        gold_ingot: '../inventory/images/gold_ingot.png',
        wood_log: '../inventory/images/wood_log.png',
        wood_plank: '../inventory/images/wood_plank.png',
        uranium_ore: '../inventory/images/uranium_ore.png',
        uranium: '../inventory/images/uranium.png',
        venison: '../inventory/images/venison.png',
        deer_pelt: '../inventory/images/deer_pelt.png'
    });

    const HOTBAR_CODE_ICON_FALLBACK = Object.freeze({
        water_bottle: 'water',
        fried_rice: 'burger',
        medkit: 'medikit',
        kevlar_vest: 'armour',
        sprunk_can: 'sprunk',
        chicken_burger: 'burger_chicken',
        bandage: 'bandage',
        repair_kit: 'advancedkit',
        batu_kotor: 'crushed_stone',
        batu_bersih: 'furnace_stone',
        bijih_besi: 'iron_ingot',
        bijih_emas: 'gold_ingot',
        kayu_log: 'wood_log',
        kayu_kemas: 'wood_plank',
        kanabis_mentah: 'weed',
        kanabis_olah: 'paperbag',
        uranium_mentah: 'uranium_ore',
        uranium_olah: 'uranium',
        daging_rusa: 'venison',
        kulit_rusa: 'deer_pelt',
        komponen_bengkel: 'scrapmetal',
        card_ktp: 'card_id',
        card_sim: 'driver_license',
        card_bpjs: 'healt_license',
        card_hunt: 'hunting_license',
        jerigen_kosong: 'advancedkit',
        jerigen_bensin: 'advancedkit'
    });

    function resolveHotbarIconSrc(iconFile, itemCode) {
        const rawIcon = String(iconFile || '').trim().toLowerCase();
        if (rawIcon && !/[\\/:]|\.\./.test(rawIcon)) {
            const stem = rawIcon.endsWith('.png') ? rawIcon.slice(0, -4) : rawIcon;
            if (Object.prototype.hasOwnProperty.call(HOTBAR_ICON_MAP, stem)) return HOTBAR_ICON_MAP[stem];
        }
        const rawCode = String(itemCode || '').trim().toLowerCase();
        if (rawCode && Object.prototype.hasOwnProperty.call(HOTBAR_CODE_ICON_FALLBACK, rawCode)) {
            const fbKey = HOTBAR_CODE_ICON_FALLBACK[rawCode];
            if (Object.prototype.hasOwnProperty.call(HOTBAR_ICON_MAP, fbKey)) return HOTBAR_ICON_MAP[fbKey];
        }
        return '';
    }

    let hotbarVisible = false;
    let hotbarHideTimer = null;
    let hotbarActiveSlot = 0;
    let hotbarSlots = [1, 2, 3, 4, 5].map((slot) => ({ slot, itemId: 0, name: '', qty: 0, iconFile: '', code: '' }));

    function clearHotbarTimer() {
        if (hotbarHideTimer !== null) {
            clearTimeout(hotbarHideTimer);
            hotbarHideTimer = null;
        }
    }

    function hideHotbarNow() {
        clearHotbarTimer();
        hotbarVisible = false;
        hotbarActiveSlot = 0;
        renderHotbar();
    }

    function showHotbarAutoHide(activeSlot = 0) {
        clearHotbarTimer();
        hotbarVisible = true;
        hotbarActiveSlot = activeSlot;
        renderHotbar();
        hotbarHideTimer = setTimeout(() => {
            hotbarHideTimer = null;
            hotbarVisible = false;
            hotbarActiveSlot = 0;
            renderHotbar();
        }, HOTBAR_AUTO_HIDE_MS);
    }

    function createHotbarFallbackGlyph(name) {
        const initials = String(name || '').split(/\s+/).filter(Boolean).slice(0, 2).map((w) => w.charAt(0).toUpperCase()).join('') || 'IT';
        const glyph = document.createElement('div');
        glyph.className = 'ki-hotbar-glyph';
        glyph.textContent = initials;
        return glyph;
    }

    function renderHotbar() {
        const barEl = $('ki-hotbar');
        if (!barEl) return;
        barEl.textContent = '';
        for (const s of hotbarSlots) {
            const card = document.createElement('div');
            let cls = s.itemId > 0 ? 'ki-hotbar-slot has-item' : 'ki-hotbar-slot';
            if (hotbarActiveSlot === s.slot) cls += ' is-active';
            card.className = cls;

            const keyBadge = document.createElement('span');
            keyBadge.className = 'ki-hotbar-key';
            keyBadge.textContent = String(s.slot);
            card.appendChild(keyBadge);

            if (s.itemId > 0 && s.name) {
                const iconWrap = document.createElement('div');
                iconWrap.className = 'ki-hotbar-icon-wrap';
                const iconSrc = resolveHotbarIconSrc(s.iconFile, s.code);
                if (iconSrc) {
                    const img = document.createElement('img');
                    img.className = 'ki-hotbar-img';
                    img.src = iconSrc;
                    img.alt = s.name;
                    img.draggable = false;
                    img.addEventListener('error', () => {
                        iconWrap.textContent = '';
                        iconWrap.appendChild(createHotbarFallbackGlyph(s.name));
                    });
                    iconWrap.appendChild(img);
                } else {
                    iconWrap.appendChild(createHotbarFallbackGlyph(s.name));
                }
                const nameEl = document.createElement('div');
                nameEl.className = 'ki-hotbar-name';
                nameEl.textContent = s.name;
                const qtyEl = document.createElement('span');
                qtyEl.className = 'ki-hotbar-qty';
                qtyEl.textContent = `x${s.qty}`;
                card.append(iconWrap, nameEl, qtyEl);
            } else {
                const emptyEl = document.createElement('div');
                emptyEl.className = 'ki-hotbar-empty';
                emptyEl.textContent = 'Kosong';
                card.appendChild(emptyEl);
            }
            barEl.appendChild(card);
        }
        barEl.classList.toggle('show', hotbarVisible);
    }

    function updateHotbarData(rawPayload) {
        const text = String(rawPayload || '');
        const parts = text ? text.split('|') : [];
        const parsed = [];
        for (let i = 0; i < 5; i++) {
            const seg = parts[i] ? parts[i].split('~') : [];
            parsed.push({
                slot: parseInt(seg[0], 10) || (i + 1),
                itemId: parseInt(seg[1], 10) || 0,
                name: seg[2] ? String(seg[2]) : '',
                qty: parseInt(seg[3], 10) || 0,
                iconFile: seg[4] ? String(seg[4]) : '',
                code: seg[5] ? String(seg[5]) : ''
            });
        }
        hotbarSlots = parsed;
        renderHotbar();
    }

    // ==========================================
    // Settings Modal & Editor Mode Controllers
    // ==========================================
    function toggleHud(visible) {
        if (!DOM.hudContainer) return;
        DOM.hudContainer.style.opacity = visible ? '1' : '0';
        if (visible && !editorActive && !DOM.settingsMenu.classList.contains('visible')) {
            DOM.hudContainer.style.pointerEvents = 'none';
        }
    }

    function setEditorMode(active) {
        editorActive = Boolean(active);
        document.body.classList.toggle('tuff-editor-active', editorActive);
        if (DOM.editorBar) DOM.editorBar.classList.toggle('hidden', !editorActive);
        if (DOM.editorGrid) DOM.editorGrid.classList.toggle('hidden', !editorActive || !editorGridOn);

        if (editorActive) {
            if (settings.hudStyle === 'gta6') {
                // Editor mode hanya untuk Tuff HUD; pastikan preview Tuff HUD tampil sementara
                document.body.classList.remove('hud-style-gta6');
                if (DOM.gta6Root) DOM.gta6Root.hidden = true;
            }
            if (DOM.settingsMenu) DOM.settingsMenu.classList.remove('visible');
            if (DOM.hudContainer) DOM.hudContainer.style.pointerEvents = 'auto';
        } else {
            saveSettings();
            if (DOM.settingsMenu) DOM.settingsMenu.classList.add('visible');
        }
        applySettings();
    }

    function toggleSettings(visible) {
        if (packReady && !packOpen && !DOM.settingsMenu.classList.contains('visible') && !visible) return;
        if (packOpen || (packReady && settings.hudStyle !== 'gta6' && visible)) {
            if (visible) setPackFocus(true);
            else sendPack('escape');
            return;
        }
        const isVisible = Boolean(visible);
        document.querySelector('.hud-detail[open]')?.close();
        showStyleOptions(false);
        if (!isVisible && !editorActive && !DOM.settingsMenu.classList.contains('visible')) return;
        if (editorActive && !isVisible) {
            saveSettings();
            editorActive = false;
            document.body.classList.remove('tuff-editor-active');
            if (DOM.editorBar) DOM.editorBar.classList.add('hidden');
            if (DOM.editorGrid) DOM.editorGrid.classList.add('hidden');
        }
        if (isVisible) {
            DOM.settingsMenu.classList.add('visible');
            DOM.closeBtn.focus({ preventScroll: true });
            DOM.hudContainer.style.pointerEvents = 'auto';
            syncSettingsControlsUI();
        } else {
            DOM.settingsMenu.classList.remove('visible');
            DOM.hudContainer.style.pointerEvents = 'none';
            document.activeElement?.blur();
            lastSettingsClose = performance.now();
            emitCef('hud:closeSettings');
        }
        applySettings();
    }

    function setupEditorDragAndResize() {
        let dragKey = null;
        let startX = 0;
        let startY = 0;
        let origDx = 0;
        let origDy = 0;

        document.querySelectorAll('.tuff-drag-group').forEach((el) => {
            const key = el.getAttribute('data-tuff-group');
            if (!key) return;

            el.addEventListener('mousedown', (ev) => {
                if (!editorActive || ev.button !== 0) return;
                ev.preventDefault();
                dragKey = key;
                startX = ev.clientX;
                startY = ev.clientY;
                origDx = settings.layout[key]?.dx || 0;
                origDy = settings.layout[key]?.dy || 0;
            });

            el.addEventListener('wheel', (ev) => {
                if (!editorActive) return;
                ev.preventDefault();
                const delta = ev.deltaY < 0 ? 0.05 : -0.05;
                const cur = settings.layout[key]?.scale || 1;
                settings.layout[key].scale = Math.max(0.75, Math.min(1.45, Math.round((cur + delta) * 100) / 100));
                applyGroupTransforms();
            }, { passive: false });
        });

        window.addEventListener('mousemove', (ev) => {
            if (!editorActive || !dragKey) return;
            let nextDx = origDx + (ev.clientX - startX);
            let nextDy = origDy + (ev.clientY - startY);
            if (editorSnapOn) {
                nextDx = Math.round(nextDx / 16) * 16;
                nextDy = Math.round(nextDy / 16) * 16;
            }
            settings.layout[dragKey].dx = nextDx;
            settings.layout[dragKey].dy = nextDy;
            applyGroupTransforms();
        });

        window.addEventListener('mouseup', () => {
            if (dragKey) {
                dragKey = null;
                saveSettings();
            }
        });

        if (DOM.btnEditorGrid) {
            DOM.btnEditorGrid.addEventListener('click', () => {
                editorGridOn = !editorGridOn;
                DOM.btnEditorGrid.classList.toggle('is-active', editorGridOn);
                if (DOM.editorGrid) DOM.editorGrid.classList.toggle('hidden', !editorActive || !editorGridOn);
            });
        }
        if (DOM.btnEditorSnap) {
            DOM.btnEditorSnap.addEventListener('click', () => {
                editorSnapOn = !editorSnapOn;
                DOM.btnEditorSnap.classList.toggle('is-active', editorSnapOn);
            });
        }
        if (DOM.btnEditorReset) {
            DOM.btnEditorReset.addEventListener('click', () => {
                settings.layout = cloneDefaults().layout;
                saveSettings();
                applyGroupTransforms();
            });
        }
        if (DOM.btnEditorExit) {
            DOM.btnEditorExit.addEventListener('click', () => setEditorMode(false));
        }
    }

    function showStyleOptions(open) {
        document.querySelector('.status-options').hidden = open;
        document.querySelector('.style-options').hidden = !open;
        $('chooseStatus').textContent = open ? 'Go Back' : 'Choose';
        document.querySelector('.tuff-set-body').scrollTop = 0;
        if (!open) return;
        for (const btn of document.querySelectorAll('[data-status-pick]')) {
            const style = Number(btn.dataset.statusPick);
            const row = document.createElement('span');
            row.className = 'tuff-status-group sample-row';
            row.dataset.statusStyle = style;
            const samples = {};
            for (const key of ['health','armor','hunger','thirst','oxygen','stress','stamina']) {
                const el = DOM.stats[key].el.cloneNode(true);
                el.className = 'tuff-stat';
                el.dataset.value = '100%';
                el.removeAttribute('id');
                for (const child of el.querySelectorAll('[id]')) {
                    const old = child.id;
                    child.id = 'sample-' + style + '-' + old;
                    for (const use of el.querySelectorAll('[filter],[mask],[clip-path],[fill]')) {
                        for (const attr of ['filter','mask','clip-path','fill']) {
                            if (use.getAttribute(attr) === 'url(#' + old + ')') {
                                use.setAttribute(attr, 'url(#' + child.id + ')');
                            }
                        }
                    }
                }
                el.querySelector('.tuff-stat-bar-fill').style.width = '100%';
                el.querySelector('.tuff-stat-vfill').style.height = '100%';
                row.append(el);
                samples[key] = {el};
            }
            rebuildStatusRingGeometry(style, samples);
            btn.replaceChildren(row);
            btn.setAttribute('aria-label', 'Style ' + style);
        }
    }

    function setupStatusDialogs() {
        $('chooseStatus').onclick = () => showStyleOptions(document.querySelector('.style-options').hidden);
        for (const [trigger, id] of [['editInfo','infoDetails'], ['editVisibility','visibilityDetails']]) {
            const dialog = $(id);
            $(trigger).onclick = () => dialog.showModal();
            dialog.querySelector('button.tuff-set-close').onclick = () => dialog.close();
        }
    }

    function setupSettingsEvents() {
        setupStatusDialogs();
        // 3 Tuff Settings Tabs
        document.querySelectorAll('.tuff-set-tab').forEach((tab) => {
            tab.addEventListener('click', () => {
                showStyleOptions(false);
                const target = tab.getAttribute('data-tab');
                document.querySelectorAll('.tuff-set-tab').forEach((t) => {
                    const act = t === tab;
                    t.classList.toggle('is-active', act);
                    t.setAttribute('aria-selected', act ? 'true' : 'false');
                });
                document.querySelectorAll('.tuff-set-pane').forEach((p) => {
                    p.classList.toggle('is-active', p.id === `tab-${target}`);
                });
            });
        });

        // HUD Model Style Switcher (Tuff HUD 'classic' vs GTA VI 'gta6')
        document.querySelectorAll('.hud-model-btn').forEach((btn) => {
            btn.addEventListener('click', () => {
                const chosen = btn.getAttribute('data-hud-style') === 'gta6' ? 'gta6' : 'classic';
                settings.hudStyle = chosen;
                saveSettings();
                applySettings();
                emitCef('hud:setStyle', chosen);
            });
        });

        // Editor Mode buttons
        if (DOM.btnOpenEditor) DOM.btnOpenEditor.addEventListener('click', () => setEditorMode(true));
        if (DOM.btnResetLayout) {
            DOM.btnResetLayout.addEventListener('click', () => {
                settings.layout = cloneDefaults().layout;
                saveSettings();
                applyGroupTransforms();
            });
        }

        // Segmented controls (mapMode, mapShape, mapStyle, compassMode, postalMode, speedUnit, pinfoStyle)
        document.querySelectorAll('.tuff-seg-group').forEach((grp) => {
            const key = grp.getAttribute('data-seg');
            grp.querySelectorAll('.tuff-seg-btn').forEach((btn) => {
                btn.addEventListener('click', () => {
                    const rawVal = btn.getAttribute('data-val');
                    if (key === 'mapStyle') {
                        applyMinimapStyle(rawVal, true);
                        saveSettings();
                        syncSettingsControlsUI();
                        return;
                    }
                    settings[key] = key === 'pinfoStyle' ? parseInt(rawVal, 10) || 1 : rawVal;
                    saveSettings();
                    applySettings();
                });
            });
        });

        // Speedometer Style Picker (1..4)
        document.querySelectorAll('[data-speedo-pick]').forEach((btn) => {
            btn.addEventListener('click', () => {
                settings.speedoStyle = parseInt(btn.getAttribute('data-speedo-pick'), 10) || 1;
                saveSettings();
                applySettings();
            });
        });

        // Status Icons Style Picker (1..6)
        document.querySelectorAll('[data-status-pick]').forEach((btn) => {
            btn.addEventListener('click', () => {
                settings.statusStyle = parseInt(btn.getAttribute('data-status-pick'), 10) || 1;
                saveSettings();
                applySettings();
            });
        });

        // Switches
        if (DOM.toggleCinematic) DOM.toggleCinematic.addEventListener('change', (e) => { settings.cinematic = e.target.checked; saveSettings(); applySettings(); });
        if (DOM.toggleHideSpeedo) DOM.toggleHideSpeedo.addEventListener('change', (e) => { settings.hideSpeedo = e.target.checked; saveSettings(); applySettings(); });
        if (DOM.toggleSeatbeltAlert) DOM.toggleSeatbeltAlert.addEventListener('change', (e) => { settings.seatbeltAlert = e.target.checked; saveSettings(); });
        if (DOM.toggleLowFuelAlert) DOM.toggleLowFuelAlert.addEventListener('change', (e) => { settings.lowFuelAlert = e.target.checked; saveSettings(); });
        if (DOM.toggleShowPinfo) DOM.toggleShowPinfo.addEventListener('change', (e) => { settings.showPlayerInfo = e.target.checked; saveSettings(); applySettings(); });
        if (DOM.toggleHideStatus) DOM.toggleHideStatus.addEventListener('change', (e) => { settings.hideStatus = e.target.checked; saveSettings(); applySettings(); });

        // Edit Player Info Checkboxes
        document.querySelectorAll('[data-pinfo-key]').forEach((inp) => {
            inp.addEventListener('change', () => {
                const k = inp.getAttribute('data-pinfo-key');
                if (k && k in settings.pinfo) {
                    settings.pinfo[k] = inp.checked;
                    saveSettings();
                    applySettings();
                }
            });
        });
        if (DOM.btnResetPinfo) {
            DOM.btnResetPinfo.addEventListener('click', () => {
                settings.pinfo = cloneDefaults().pinfo;
                saveSettings();
                applySettings();
            });
        }

        // Visibility Threshold Sliders
        document.querySelectorAll('[data-th-key]').forEach((inp) => {
            inp.addEventListener('input', () => {
                const k = inp.getAttribute('data-th-key');
                const v = Math.max(0, Math.min(100, parseInt(inp.value, 10) || 0));
                if (k && k in settings.thresholds) {
                    settings.thresholds[k] = v;
                    const lbl = document.querySelector(`[data-th-val="${k}"]`);
                    if (lbl) lbl.textContent = `${v}%`;
                    saveSettings();
                    updateStatusUI();
                }
            });
        });
        if (DOM.btnResetThresholds) {
            DOM.btnResetThresholds.addEventListener('click', () => {
                settings.thresholds = cloneDefaults().thresholds;
                saveSettings();
                applySettings();
            });
        }

        // Custom Colors
        document.querySelectorAll('[data-color-key]').forEach((inp) => {
            inp.addEventListener('input', () => {
                const k = inp.getAttribute('data-color-key');
                if (k && k in settings.colors) {
                    settings.colors[k] = inp.value;
                    saveSettings();
                    applySettings();
                }
            });
        });
        if (DOM.btnResetColors) {
            DOM.btnResetColors.addEventListener('click', () => {
                settings.colors = cloneDefaults().colors;
                saveSettings();
                applySettings();
            });
        }

        // Close / Save / Reset
        for (const [id, key] of [['hud-mute', 'muteAlerts'], ['hud-hide', 'hideOverlay']]) {
            $(id).addEventListener('click', () => {
                settings[key] = !settings[key];
                saveSettings();
                applySettings();
            });
        }
        if (DOM.closeBtn) DOM.closeBtn.addEventListener('click', () => toggleSettings(false));
        if (DOM.saveBtn) {
            DOM.saveBtn.addEventListener('click', () => {
                saveSettings();
                emitCef('hud:saveSettings', JSON.stringify({ hudStyle: settings.hudStyle }));
                toggleSettings(false);
            });
        }
        if (DOM.resetBtn) {
            DOM.resetBtn.addEventListener('click', () => {
                settings = cloneDefaults();
                saveSettings();
                applySettings();
                emitCef('hud:resetSettings');
            });
        }

        window.addEventListener('keydown', (e) => {
            if (e.key === 'Escape' || e.keyCode === 27) {
                if (editorActive || DOM.settingsMenu.classList.contains('visible')) {
                    e.preventDefault();
                    toggleSettings(false);
                }
            }
        });
    }

    // ==========================================
    // CEF Listeners (100% Kompatibel dengan Server Pawn)
    // ==========================================
    onCef('hud:update', (h, a, hu, th, st, ox, sr) => updateStatus(h, a, hu, th, st, ox, sr));
    onCef('hud:updateInfo', (name, id, cash, bank) => updateInfo(name, id, cash, bank));
    onCef('hud:telemetry', updateTelemetry);
    onCef('hud:updateMeta', (job, dir, zone, street, postal) => updateMeta(job, dir, zone, street, postal));
    onCef('hud:updateVehicle', (show, sp, fuel, eng, belt, engOn, lights, locked) => updateVehicle(show, sp, fuel, eng, belt, engOn, lights, locked));
    onCef('hud:toggle', (visible) => toggleHud(visible));
    onCef('hud:toggleSettings', (visible) => toggleSettings(visible));
    onCef('hud:setLogo', (url) => { if (DOM.serverLogo && url) DOM.serverLogo.src = url; });
    onCef('hud:toast', (tone, title, msg, dur) => showToast(tone, title, msg, dur));
    onCef('hud:banner', (tone, title, msg, dur, snd) => showBanner(tone, title, msg, dur, snd));
    onCef('hud:setStyle', (style) => {
        settings.hudStyle = style === 'gta6' ? 'gta6' : 'classic';
        saveSettings();
        applySettings();
    });
    onCef('hud:progressStart', (label, dur, canCancel) => startProgress(label, dur, canCancel));
    onCef('hud:progressEnd', (cancelled) => endProgress(cancelled));
    onCef('hud:helpText', (show, key, text) => showHelpText(show, key, text));
    onCef('hud:voiceState', (rawJson) => {
        try {
            const st = typeof rawJson === 'string' ? JSON.parse(rawJson) : rawJson;
            const pill = document.getElementById('kirp-voice-pill');
            const rangeEl = document.getElementById('kirp-voice-range');
            const radioEl = document.getElementById('kirp-voice-radio');
            if (!pill || !rangeEl || !radioEl || !st) return;
            pill.classList.remove('hidden');
            sendPack('player', {fields:{Speaking:!!st.talking && !st.muted, Proximity:st.muted ? 0 : Number(st.range) + 1}});
            const radio = $('pack-radio');
            radio.hidden = !st.radioOn || !(Number(st.freq) > 0);
            radio.textContent = radio.hidden ? '' : 'HT ' + Number(st.freq) + ' MHz';
            pill.dataset.range = st.muted ? '0' : String(Math.min(3, Math.max(1, (Number(st.range) || 0) + 1)));
            pill.classList.toggle('is-muted', Boolean(st.muted));
            pill.classList.toggle('is-talking', Boolean(st.talking) && !st.muted);
            rangeEl.textContent = st.muted ? 'Mic Muted' : String(st.rangeLabel || 'Normal (15m)');
            if (st.radioOn && Number(st.freq) > 0) {
                radioEl.textContent = `HT ${Number(st.freq)} MHz`;
                radioEl.classList.remove('hidden');
            } else {
                radioEl.classList.add('hidden');
            }
        } catch {
            // Abaikan JSON voiceState cacat
        }
    });
    onCef('hud:idCard', (rawJson) => showIdCard(rawJson));
    onCef('hud:item_delta', (label, icon, code, n) => {
        showItemDelta({ label, image: resolveHotbarIconSrc(icon, code) }, Number(n));
    });
    onCef('hud:hotbarData', (rawPayload) => updateHotbarData(rawPayload));
    onCef('hud:hotbarToggle', () => { if (hotbarVisible) hideHotbarNow(); else showHotbarAutoHide(0); });
    onCef('hud:hotbarPulse', (slotNum) => showHotbarAutoHide(parseInt(slotNum, 10) || 0));
    onCef('hud:hotbarHide', () => { if (hotbarVisible || hotbarHideTimer !== null) hideHotbarNow(); });
    onCef('hud:minimapTick', (rawPayload) => handleMinimapTick(rawPayload));
    onCef('hud:minimapJobCp', (rawPayload) => handleMinimapJobCp(rawPayload));
    onCef('hud:minimapWaypoint', (rawPayload) => handleMinimapWaypoint(rawPayload));
    onCef('hud:minimapCheckpoint', (rawPayload) => handleMinimapCheckpoint(rawPayload));
    onCef('gps:nativeRoute', (rawPayload) => handleNativeGpsRoute(rawPayload));
    onCef('map:style', (style) => {
        applyMinimapStyle(style, false);
        saveSettings();
        syncSettingsControlsUI();
    });

    window.addEventListener('storage', (ev) => {
        if (ev && ev.key === MAP_STYLE_KEY && ev.newValue) {
            applyMinimapStyle(ev.newValue, false);
            syncSettingsControlsUI();
        }
    });

    window.addEventListener('resize', () => {
        renderMinimapFrame();
    });

    let lastSettingsClose = -Infinity;
    onCef('cef:escape_menu', () => {
        if (packOpen) {
            sendPack('escape');
            return;
        }
        if (performance.now() - lastSettingsClose < 350) return;
        if (editorActive || DOM.settingsMenu.classList.contains('visible')) {
            toggleSettings(false);
            return;
        }
        if (isCefAvailable) {
            emitCef('pause:esc_pressed');
        }
    });

    // ==========================================
    // Init
    // ==========================================
    function init() {
        DOM.vehicleGroup.addEventListener('animationend', (event) => {
            if (event.animationName === 'evo-leave' && DOM.vehicleGroup.classList.contains('evo-leaving')) {
                DOM.vehicleGroup.classList.add('hidden');
                DOM.vehicleGroup.classList.remove('evo-leaving');
            }
        });
        frame.src = './tuff/index.html';
        DOM.hudContainer.append(frame);
        buildRpmSegments();
        buildMinimapLandmarks();
        loadSettings();
        setupSettingsEvents();
        setupEditorDragAndResize();
        applySettings();

        updateLocalClock();
        setInterval(updateLocalClock, 15000);
        if (!isCefAvailable) {
            updateStatus(92, 50, 88, 76, 100, 100, 0);
            updateInfo('EVOSTATE ROLEPLAY', '0', 5000, 25000);
            updateMeta('Warga Sipil', 'N', 'Los Santos', 'Bandara Internasional LS', '10175');
            let mockSpeed = 40;
            let mockDir = 1;
            let mockAngle = 0;
            handleMinimapCheckpoint('1|1554.95|-1675.66|1');
            setInterval(() => {
                mockSpeed += mockDir * 3;
                if (mockSpeed >= 185) mockDir = -1;
                if (mockSpeed <= 8) mockDir = 1;
                mockAngle = (mockAngle + 6) % 360;
                const rad = (mockAngle * Math.PI) / 180;
                const mx = 1481.03 + Math.sin(rad) * 180;
                const my = -1772.31 + Math.cos(rad) * 180;
                const heading = (mockAngle + 90) % 360;
                updateVehicle(true, mockSpeed, 78, 94, true, true, true, false);
                handleMinimapTick(`${mx.toFixed(2)}|${my.toFixed(2)}|${heading.toFixed(1)}|${heading.toFixed(1)}|1|${mockSpeed}`);
            }, 450);
        } else {
            emitCef('hud:pageReady');
            let lastBubbleResync = 0;
            const triggerBubbleResync = () => {
                const now = Date.now();
                if (now - lastBubbleResync < 800) return;
                lastBubbleResync = now;
                emitCef('rpbubble:resync');
            };
            window.addEventListener('focus', triggerBubbleResync);
            document.addEventListener('visibilitychange', () => {
                if (!document.hidden) triggerBubbleResync();
            });
        }
    }

    if (document.readyState === 'loading') {
        document.addEventListener('DOMContentLoaded', init);
    } else {
        init();
    }
})();
