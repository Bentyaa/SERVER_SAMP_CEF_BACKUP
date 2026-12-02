/**
 * ASYRAFI HUD - SAMP/open.mp CEF Integration Script
 * Kredit asli: ASYRAFI STUDIOS (asyrafi-dev) — ASYRAFI HUD
 * Diadaptasi ke bridge omp-cef (ui/src/bridge/cef-bridge.js) dengan izin pemilik.
 */
import { emitCef, isCefRuntime, onCef } from '../../bridge/cef-bridge.js';

(function () {
    'use strict';

    // ==========================================
    // 1. CEF Runtime Detection (via cef-bridge.js)
    // ==========================================
    const isCefAvailable = isCefRuntime();

    // ==========================================
    // 2. Default Settings State
    // ==========================================
    const DEFAULT_SETTINGS = {
        hudStyle: 'classic',
        position: 'bottom-center',
        theme: 'clean',
        shape: 'square',
        statusSize: 44,
        speedoStyle: 'minimal',
        statusStyle: 'shadow',
        logoAnim: 'none',
        border: true,
        background: true,
        kmh: true,
        hideFuelFull: false,
        hideEngineFull: false,
        toggles: {
            minimap: true,
            hunger: true,
            thirst: true,
            oxygen: false, // Default hidden unless underwater
            vehicle: true,
            statusbar: true,
            servername: true,
            playerid: true,
            cash: true,
            bank: true
        },
        colors: {
            health: '#ffffff',
            armor: '#ffffff',
            hunger: '#ffffff',
            thirst: '#ffffff',
            stamina: '#ffffff',
            oxygen: '#ffffff',
            speed: '#ffffff',
            fuel: '#ffffff',
            engine: '#ffffff'
        }
    };

    let settings = JSON.parse(JSON.stringify(DEFAULT_SETTINGS));

    // Vehicle State
    let vehicleState = {
        show: false,
        speed: 0,
        fuel: 100,
        engine: 100,
        seatbelt: false,
        engineOn: false,
        lightsOn: false,
        locked: false
    };

    // Geometries for SVG rings according to selected Icon Shape
    const SHAPE_GEOMETRIES = {
        square: {
            bg: '<path class="ring-bg" d="M 20 4 L 32 4 A 4 4 0 0 1 36 8 L 36 32 A 4 4 0 0 1 32 36 L 8 36 A 4 4 0 0 1 4 32 L 4 8 A 4 4 0 0 1 8 4 Z"/>',
            fill: (id) => `<path class="ring-fill" id="${id}" d="M 20 4 L 32 4 A 4 4 0 0 1 36 8 L 36 32 A 4 4 0 0 1 32 36 L 8 36 A 4 4 0 0 1 4 32 L 4 8 A 4 4 0 0 1 8 4 Z"/>`
        },
        rounded: {
            bg: '<path class="ring-bg" d="M 20 4 L 26 4 A 10 10 0 0 1 36 14 L 36 26 A 10 10 0 0 1 26 36 L 14 36 A 10 10 0 0 1 4 26 L 4 14 A 10 10 0 0 1 14 4 Z"/>',
            fill: (id) => `<path class="ring-fill" id="${id}" d="M 20 4 L 26 4 A 10 10 0 0 1 36 14 L 36 26 A 10 10 0 0 1 26 36 L 14 36 A 10 10 0 0 1 4 26 L 4 14 A 10 10 0 0 1 14 4 Z"/>`
        },
        circle: {
            bg: '<circle class="ring-bg" cx="20" cy="20" r="16"/>',
            fill: (id) => `<circle class="ring-fill" id="${id}" cx="20" cy="20" r="16"/>`
        },
        diamond: {
            bg: '<path class="ring-bg" d="M 20 4 L 36 20 L 20 36 L 4 20 Z" stroke-linejoin="round"/>',
            fill: (id) => `<path class="ring-fill" id="${id}" d="M 20 4 L 36 20 L 20 36 L 4 20 Z" stroke-linejoin="round"/>`
        },
        hexagon: {
            bg: '<path class="ring-bg" d="M 20 4 L 30 4 L 38 20 L 30 36 L 10 36 L 2 20 L 10 4 Z" stroke-linejoin="round"/>',
            fill: (id) => `<path class="ring-fill" id="${id}" d="M 20 4 L 30 4 L 38 20 L 30 36 L 10 36 L 2 20 L 10 4 Z" stroke-linejoin="round"/>`
        }
    };

    let statusState = {
        health: 85,
        armor: 60,
        hunger: 90,
        thirst: 75,
        stamina: 100,
        oxygen: 100,
        stress: 0
    };

    function updateElementShapes(shape) {
        const shapeKey = SHAPE_GEOMETRIES[shape] ? shape : 'square';
        const geom = SHAPE_GEOMETRIES[shapeKey];
        const statusKeys = ['health', 'armor', 'hunger', 'thirst', 'stress', 'stamina', 'oxygen'];

        statusKeys.forEach(key => {
            const container = DOM.elements[key];
            if (!container) return;
            const svgRing = container.querySelector('.ring');
            if (!svgRing) return;
            const ringId = `${key}-ring`;
            svgRing.innerHTML = geom.bg + geom.fill(ringId);
            DOM.elements[`${key}Ring`] = document.getElementById(ringId);
            if (DOM.elements[`${key}Ring`] && settings.colors[key]) {
                DOM.elements[`${key}Ring`].style.stroke = settings.colors[key];
            }
        });

        // Re-apply current status progress values to update strokeDasharray & strokeDashoffset
        updateStatus(
            statusState.health,
            statusState.armor,
            statusState.hunger,
            statusState.thirst,
            statusState.stamina,
            statusState.oxygen,
            statusState.stress
        );
    }

    // Preset Color Palettes for Color Themes
    const THEME_PALETTES = {
        clean: {
            health: '#ffffff',
            armor: '#ffffff',
            hunger: '#ffffff',
            thirst: '#ffffff',
            stamina: '#ffffff',
            oxygen: '#ffffff',
            speed: '#ffffff',
            fuel: '#ffffff',
            engine: '#ffffff'
        },
        darkness: {
            health: '#ef4444',
            armor: '#64748b',
            hunger: '#f59e0b',
            thirst: '#0284c7',
            stamina: '#10b981',
            oxygen: '#475569',
            speed: '#94a3b8',
            fuel: '#f59e0b',
            engine: '#ef4444'
        },
        neon: {
            health: '#ff2a6d',
            armor: '#05d9e8',
            hunger: '#ffb400',
            thirst: '#00f5d4',
            stamina: '#7b2cbf',
            oxygen: '#00f5ff',
            speed: '#05d9e8',
            fuel: '#ffb400',
            engine: '#ff2a6d'
        },
        ocean: {
            health: '#00b4d8',
            armor: '#0077b6',
            hunger: '#90e0ef',
            thirst: '#48cae4',
            stamina: '#5390d9',
            oxygen: '#ade8f4',
            speed: '#90e0ef',
            fuel: '#00b4d8',
            engine: '#0077b6'
        },
        sunset: {
            health: '#ff6b6b',
            armor: '#ff9ff3',
            hunger: '#feca57',
            thirst: '#ff9f43',
            stamina: '#ff6b81',
            oxygen: '#54a0ff',
            speed: '#feca57',
            fuel: '#ff9f43',
            engine: '#ee5253'
        },
        forest: {
            health: '#2ecc71',
            armor: '#27ae60',
            hunger: '#f1c40f',
            thirst: '#1abc9c',
            stamina: '#a8e6cf',
            oxygen: '#3498db',
            speed: '#2ecc71',
            fuel: '#f1c40f',
            engine: '#e74c3c'
        },
        blood: {
            health: '#e74c3c',
            armor: '#c0392b',
            hunger: '#d35400',
            thirst: '#e67e22',
            stamina: '#ff7675',
            oxygen: '#95a5a6',
            speed: '#ff7675',
            fuel: '#d35400',
            engine: '#962d2d'
        },
        royal: {
            health: '#9b59b6',
            armor: '#8e44ad',
            hunger: '#f39c12',
            thirst: '#3498db',
            stamina: '#d4a5ff',
            oxygen: '#a29bfe',
            speed: '#d4a5ff',
            fuel: '#f39c12',
            engine: '#e74c3c'
        }
    };

    function applyTheme(themeName) {
        if (!THEME_PALETTES[themeName]) return;
        settings.theme = themeName;
        settings.colors = Object.assign({}, settings.colors, THEME_PALETTES[themeName]);
        applySettings();
    }

    // ==========================================
    // 3. DOM Cache
    // ==========================================
    const DOM = {
        hudContainer: document.getElementById('hud-container'),
        topRightContainer: document.getElementById('top-right-container'),
        watermark: document.getElementById('watermark'),
        serverLogo: document.getElementById('server-logo'),
        serverNameRow: document.getElementById('server-info-row'),
        serverName: document.getElementById('server-name'),
        serverIdItem: document.getElementById('player-id-item'),
        serverId: document.getElementById('server-id'),
        moneyRow: document.getElementById('money-row'),
        cashItem: document.getElementById('cash-item'),
        cashValue: document.getElementById('cash-value'),
        bankItem: document.getElementById('bank-item'),
        bankValue: document.getElementById('bank-value'),
        discordBtn: document.getElementById('discord-btn'),
        discordText: document.getElementById('discord-text'),
        bannerStack: document.getElementById('hud-banner-stack'),
        toastStack: document.getElementById('hud-toast-stack'),
        statusRow: document.getElementById('status-row'),
        elements: {
            health: document.getElementById('health-element'),
            healthRing: document.getElementById('health-ring'),
            armor: document.getElementById('armor-element'),
            armorRing: document.getElementById('armor-ring'),
            hunger: document.getElementById('hunger-element'),
            hungerRing: document.getElementById('hunger-ring'),
            thirst: document.getElementById('thirst-element'),
            thirstRing: document.getElementById('thirst-ring'),
            stress: document.getElementById('stress-element'),
            stressRing: document.getElementById('stress-ring'),
            stamina: document.getElementById('stamina-element'),
            staminaRing: document.getElementById('stamina-ring'),
            oxygen: document.getElementById('oxygen-element'),
            oxygenRing: document.getElementById('oxygen-ring')
        },
        vehicleBox: document.getElementById('vehicle-box'),
        vehicleMinimal: document.querySelector('.speedo-minimal'),
        vehicleCircle: document.querySelector('.speedo-circle'),
        vehicleDigital: document.querySelector('.speedo-digital'),
        fuelStat: document.getElementById('fuel-stat'),
        fuelBar: document.getElementById('fuel-bar'),
        engineStat: document.getElementById('engine-stat'),
        engineBar: document.getElementById('engine-bar'),
        speedValue: document.getElementById('speed-value'),
        speedUnit: document.getElementById('speed-unit'),
        seatbelt: document.getElementById('seatbelt'),
        speedGauge: document.getElementById('speed-gauge'),
        speedValueCircle: document.getElementById('speed-value-circle'),
        speedUnitCircle: document.getElementById('speed-unit-circle'),
        fuelGauge: document.getElementById('fuel-gauge'),
        engineGauge: document.getElementById('engine-gauge'),
        speedValueDigital: document.getElementById('speed-value-digital'),
        speedUnitDigital: document.getElementById('speed-unit-digital'),
        fuelDigital: document.getElementById('fuel-digital'),
        engineDigital: document.getElementById('engine-digital'),
        indEngine: document.getElementById('veh-ind-engine'),
        indEngineText: document.getElementById('veh-ind-engine-text'),
        indLights: document.getElementById('veh-ind-lights'),
        indLightsText: document.getElementById('veh-ind-lights-text'),
        indLock: document.getElementById('veh-ind-lock'),
        indLockIcon: document.getElementById('veh-ind-lock-icon'),
        indLockText: document.getElementById('veh-ind-lock-text'),
        indSeatbelt: document.getElementById('veh-ind-seatbelt'),
        indSeatbeltText: document.getElementById('veh-ind-seatbelt-text'),

        // GF-UI Left Help Text & Progress Bar
        gfTextUi: document.getElementById('gf-textui'),
        gfTextUiKey: document.getElementById('gf-textui-key'),
        gfTextUiText: document.getElementById('gf-textui-text'),
        gfProgress: document.getElementById('gf-progress'),
        gfProgressLabel: document.getElementById('gf-progress-label'),
        gfProgressPercent: document.getElementById('gf-progress-percent'),
        gfProgressFill: document.getElementById('gf-progress-fill'),
        gfProgressCancel: document.getElementById('gf-progress-cancel'),

        // GTA VI HUD Style Elements
        gta6Root: document.getElementById('gta6-hud-root'),
        gta6ServerName: document.getElementById('g6-server-name'),
        gta6ServerId: document.getElementById('g6-server-id'),
        gta6MoneyBank: document.getElementById('g6-money-bank'),
        gta6MoneyCash: document.getElementById('g6-money-cash'),
        gta6Bank: document.getElementById('g6-bank'),
        gta6Cash: document.getElementById('g6-cash'),
        gta6RowHealth: document.getElementById('g6-row-health'),
        gta6FillHealth: document.getElementById('g6-fill-health'),
        gta6RowArmor: document.getElementById('g6-row-armor'),
        gta6FillArmor: document.getElementById('g6-fill-armor'),
        gta6RowHunger: document.getElementById('g6-row-hunger'),
        gta6FillHunger: document.getElementById('g6-fill-hunger'),
        gta6RowThirst: document.getElementById('g6-row-thirst'),
        gta6FillThirst: document.getElementById('g6-fill-thirst'),
        gta6RowStress: document.getElementById('g6-row-stress'),
        gta6FillStress: document.getElementById('g6-fill-stress'),
        gta6Vehicle: document.getElementById('g6-vehicle'),
        gta6Speed: document.getElementById('g6-speed'),
        gta6SpeedUnit: document.getElementById('g6-speed-unit'),
        gta6ChipEngine: document.getElementById('g6-chip-engine'),
        gta6RingEngine: document.getElementById('g6-ring-engine'),
        gta6ChipFuel: document.getElementById('g6-chip-fuel'),
        gta6RingFuel: document.getElementById('g6-ring-fuel'),
        gta6ChipBelt: document.getElementById('g6-chip-belt'),
        gta6IndEngine: document.getElementById('g6-ind-engine'),
        gta6IndLights: document.getElementById('g6-ind-lights'),
        gta6IndLock: document.getElementById('g6-ind-lock'),

        // Settings Menu Elements
        settingsMenu: document.getElementById('settings-menu'),
        closeBtn: document.getElementById('close-btn'),
        saveBtn: document.getElementById('save-btn'),
        resetBtn: document.getElementById('reset-btn'),
        statusSizeSlider: document.getElementById('status-size-slider'),
        statusSizeValueText: document.getElementById('status-size-value'),
        toggles: {
            minimap: document.getElementById('toggle-minimap'),
            hunger: document.getElementById('toggle-hunger'),
            thirst: document.getElementById('toggle-thirst'),
            oxygen: document.getElementById('toggle-oxygen'),
            vehicle: document.getElementById('toggle-vehicle'),
            statusbar: document.getElementById('toggle-statusbar'),
            servername: document.getElementById('toggle-servername'),
            playerid: document.getElementById('toggle-playerid'),
            cash: document.getElementById('toggle-cash'),
            bank: document.getElementById('toggle-bank'),
            border: document.getElementById('toggle-border'),
            background: document.getElementById('toggle-background'),
            hideFuel: document.getElementById('toggle-hide-fuel'),
            hideEngine: document.getElementById('toggle-hide-engine'),
            kmh: document.getElementById('toggle-kmh')
        },
        colors: {
            health: document.getElementById('color-health'),
            armor: document.getElementById('color-armor'),
            hunger: document.getElementById('color-hunger'),
            thirst: document.getElementById('color-thirst'),
            stamina: document.getElementById('color-stamina'),
            oxygen: document.getElementById('color-oxygen'),
            speed: document.getElementById('color-speed'),
            fuel: document.getElementById('color-fuel'),
            engine: document.getElementById('color-engine')
        }
    };

    // ==========================================
    // 4. Utility & Helper Functions
    // ==========================================
    function formatCurrency(amount) {
        const number = parseInt(amount, 10) || 0;
        return '$' + number.toLocaleString('en-US');
    }

    function setRingProgress(ringElement, percentage) {
        if (!ringElement) return;
        const pct = Math.max(0, Math.min(100, percentage));
        let totalLength = 128;
        try {
            if (ringElement.getTotalLength && ringElement.getTotalLength() > 0) {
                totalLength = ringElement.getTotalLength();
            }
        } catch {
            totalLength = 128;
        }

        ringElement.style.strokeDasharray = totalLength;
        const offset = totalLength * (1 - pct / 100);
        ringElement.style.strokeDashoffset = offset;
    }

    function setGaugeProgress(gaugeElement, percentage, maxDash = 326.73) {
        if (!gaugeElement) return;
        const pct = Math.max(0, Math.min(100, percentage));
        const offset = maxDash * (1 - pct / 100);
        gaugeElement.style.strokeDashoffset = offset;
    }

    // Load & Save LocalStorage
    function loadSettingsFromStorage() {
        try {
            const stored = localStorage.getItem('sync_hud_settings');
            if (stored) {
                const parsed = JSON.parse(stored);
                settings = Object.assign({}, DEFAULT_SETTINGS, parsed);
                settings.toggles = Object.assign({}, DEFAULT_SETTINGS.toggles, parsed.toggles || {});
                settings.colors = Object.assign({}, DEFAULT_SETTINGS.colors, parsed.colors || {});
            }
        } catch (e) {
            console.error('Failed to load HUD settings from localStorage:', e);
        }
    }

    function saveSettingsToStorage() {
        try {
            localStorage.setItem('sync_hud_settings', JSON.stringify(settings));
        } catch (e) {
            console.error('Failed to save HUD settings to localStorage:', e);
        }
    }

    // ==========================================
    // 5. UI Updating & Apply Settings
    // ==========================================
    function applySettings() {
        // 0. HUD Model Style (classic = default | gta6 = GTA VI Style)
        const isGta6 = settings.hudStyle === 'gta6';
        document.body.classList.toggle('hud-style-gta6', isGta6);
        if (DOM.gta6Root) {
            DOM.gta6Root.hidden = !isGta6;
        }
        document.querySelectorAll('.hud-model-btn').forEach(btn => {
            btn.classList.toggle('active', btn.getAttribute('data-hud-style') === (isGta6 ? 'gta6' : 'classic'));
        });

        // 1. Position
        DOM.statusRow.className = `bottom-center ${settings.position}`;
        DOM.vehicleBox.className = `bottom-center ${settings.position} ${vehicleState.show ? '' : 'hidden'}`;
        DOM.vehicleBox.setAttribute('data-speedo', settings.speedoStyle);

        // Update active position buttons
        document.querySelectorAll('.position-btn').forEach(btn => {
            btn.classList.toggle('active', btn.getAttribute('data-pos') === settings.position);
        });

        // 2. Theme
        if (DOM.hudContainer) {
            DOM.hudContainer.setAttribute('data-theme', settings.theme);
        }
        document.querySelectorAll('.theme-btn').forEach(btn => {
            btn.classList.toggle('active', btn.getAttribute('data-theme') === settings.theme);
        });

        // 3. Shape
        updateElementShapes(settings.shape);
        Object.keys(DOM.elements).forEach(key => {
            if (key.endsWith('Ring')) return;
            const el = DOM.elements[key];
            if (el) {
                el.setAttribute('data-shape', settings.shape);
                el.classList.toggle('no-border', !settings.border);
                el.classList.toggle('no-bg', !settings.background);
            }
        });
        document.querySelectorAll('.shape-btn').forEach(btn => {
            btn.classList.toggle('active', btn.getAttribute('data-shape') === settings.shape);
        });

        // 4. Player Status Row Size
        const statusSize = parseInt(settings.statusSize, 10) || 44;
        DOM.statusRow.style.gap = `${Math.max(4, Math.round(statusSize * 0.18))}px`;
        Object.keys(DOM.elements).forEach(key => {
            if (key.endsWith('Ring')) return;
            const el = DOM.elements[key];
            if (el) {
                el.style.width = `${statusSize}px`;
                el.style.height = `${statusSize}px`;
            }
        });
        if (DOM.statusSizeSlider) DOM.statusSizeSlider.value = statusSize;
        if (DOM.statusSizeValueText) DOM.statusSizeValueText.textContent = `${statusSize}px`;

        // 5. Speedometer Style
        DOM.vehicleMinimal.classList.toggle('hidden', settings.speedoStyle !== 'minimal');
        DOM.vehicleCircle.classList.toggle('hidden', settings.speedoStyle !== 'circle');
        DOM.vehicleDigital.classList.toggle('hidden', settings.speedoStyle !== 'digital');
        document.querySelectorAll('.speedo-btn').forEach(btn => {
            btn.classList.toggle('active', btn.getAttribute('data-speedo') === settings.speedoStyle);
        });

        // 6. Status Bar Style
        DOM.topRightContainer.className = `style-${settings.statusStyle} anim-${settings.logoAnim}`;
        if (!settings.toggles.statusbar) {
            DOM.topRightContainer.classList.add('hidden');
        }
        document.querySelectorAll('.style-btn').forEach(btn => {
            btn.classList.toggle('active', btn.getAttribute('data-style') === settings.statusStyle);
        });

        // 7. Logo Animation
        DOM.watermark.className = `anim-${settings.logoAnim}`;
        document.querySelectorAll('.anim-btn').forEach(btn => {
            btn.classList.toggle('active', btn.getAttribute('data-anim') === settings.logoAnim);
        });

        // 8. Toggles
        DOM.serverNameRow.classList.toggle('hidden', !settings.toggles.servername);
        DOM.serverIdItem.classList.toggle('hidden', !settings.toggles.playerid);
        DOM.cashItem.classList.toggle('hidden', !settings.toggles.cash);
        DOM.bankItem.classList.toggle('hidden', !settings.toggles.bank);
        DOM.elements.hunger.classList.toggle('disabled', !settings.toggles.hunger);
        DOM.elements.thirst.classList.toggle('disabled', !settings.toggles.thirst);
        DOM.elements.oxygen.classList.toggle('disabled', !settings.toggles.oxygen);

        // Update checkbox UI state
        Object.keys(DOM.toggles).forEach(key => {
            const toggleEl = DOM.toggles[key];
            if (toggleEl) {
                if (key in settings.toggles) {
                    toggleEl.checked = settings.toggles[key];
                } else if (key === 'border') {
                    toggleEl.checked = settings.border;
                } else if (key === 'background') {
                    toggleEl.checked = settings.background;
                } else if (key === 'hideFuel') {
                    toggleEl.checked = settings.hideFuelFull;
                } else if (key === 'hideEngine') {
                    toggleEl.checked = settings.hideEngineFull;
                } else if (key === 'kmh') {
                    toggleEl.checked = settings.kmh;
                }
            }
        });

        // 9. Custom Colors
        Object.keys(DOM.colors).forEach(key => {
            const colorEl = DOM.colors[key];
            if (colorEl && settings.colors[key]) {
                colorEl.value = settings.colors[key];
            }
        });

        // Apply ring fill stroke colors
        if (DOM.elements.healthRing) DOM.elements.healthRing.style.stroke = settings.colors.health;
        if (DOM.elements.armorRing) DOM.elements.armorRing.style.stroke = settings.colors.armor;
        if (DOM.elements.hungerRing) DOM.elements.hungerRing.style.stroke = settings.colors.hunger;
        if (DOM.elements.thirstRing) DOM.elements.thirstRing.style.stroke = settings.colors.thirst;
        if (DOM.elements.stressRing) DOM.elements.stressRing.style.stroke = settings.colors.stress || '#f43f5e';
        if (DOM.elements.staminaRing) DOM.elements.staminaRing.style.stroke = settings.colors.stamina;
        if (DOM.elements.oxygenRing) DOM.elements.oxygenRing.style.stroke = settings.colors.oxygen;

        // Apply speedo colors
        const speedColor = settings.colors.speed;
        if (DOM.speedValue) DOM.speedValue.style.color = speedColor;
        if (DOM.speedGauge) DOM.speedGauge.style.stroke = speedColor;
        if (DOM.speedValueCircle) DOM.speedValueCircle.style.color = speedColor;
        if (DOM.speedValueDigital) DOM.speedValueDigital.style.color = speedColor;

        const fuelColor = settings.colors.fuel;
        if (DOM.fuelBar) DOM.fuelBar.style.background = fuelColor;
        if (DOM.fuelGauge) DOM.fuelGauge.style.stroke = fuelColor;
        if (DOM.fuelDigital) DOM.fuelDigital.style.background = fuelColor;

        const engineColor = settings.colors.engine;
        if (DOM.engineBar) DOM.engineBar.style.background = engineColor;
        if (DOM.engineGauge) DOM.engineGauge.style.stroke = engineColor;
        if (DOM.engineDigital) DOM.engineDigital.style.background = engineColor;

        // Refresh vehicle & status HUD view (Classic + GTA VI)
        updateStatus(
            statusState.health,
            statusState.armor,
            statusState.hunger,
            statusState.thirst,
            statusState.stamina,
            statusState.oxygen,
            statusState.stress
        );
        if (DOM.gta6MoneyCash) DOM.gta6MoneyCash.hidden = !settings.toggles.cash;
        if (DOM.gta6MoneyBank) DOM.gta6MoneyBank.hidden = !settings.toggles.bank;
        updateVehicleUI();
    }

    // ==========================================
    // 6. Event Handlers & Core Methods
    // ==========================================

    // Update Player Status (Health, Armor, Hunger, Thirst, Stamina, Oxygen, Stress)
    function updateStatus(health, armor, hunger, thirst, stamina, oxygen, stress) {
        if (typeof health !== 'undefined' && health !== null) statusState.health = parseInt(health, 10) || 0;
        if (typeof armor !== 'undefined' && armor !== null) statusState.armor = parseInt(armor, 10) || 0;
        if (typeof hunger !== 'undefined' && hunger !== null) statusState.hunger = parseInt(hunger, 10) || 0;
        if (typeof thirst !== 'undefined' && thirst !== null) statusState.thirst = parseInt(thirst, 10) || 0;
        if (typeof stamina !== 'undefined' && stamina !== null) statusState.stamina = parseInt(stamina, 10);
        if (typeof oxygen !== 'undefined' && oxygen !== null) statusState.oxygen = parseInt(oxygen, 10);
        if (typeof stress !== 'undefined' && stress !== null) statusState.stress = parseInt(stress, 10) || 0;

        health = statusState.health;
        armor = statusState.armor;
        hunger = statusState.hunger;
        thirst = statusState.thirst;
        stamina = statusState.stamina;
        oxygen = statusState.oxygen;
        stress = statusState.stress;

        // Health
        setRingProgress(DOM.elements.healthRing, health);
        DOM.elements.health.classList.toggle('low', health > 0 && health <= 20);
        DOM.elements.health.classList.toggle('dead', health <= 0);

        // Armor
        setRingProgress(DOM.elements.armorRing, armor);
        DOM.elements.armor.classList.toggle('hidden', armor <= 0);

        // Hunger
        setRingProgress(DOM.elements.hungerRing, hunger);
        DOM.elements.hunger.classList.toggle('low', hunger <= 20);

        // Thirst
        setRingProgress(DOM.elements.thirstRing, thirst);
        DOM.elements.thirst.classList.toggle('low', thirst <= 20);

        // Stress (tampil saat stres > 0, berkedip merah saat >= 70)
        if (DOM.elements.stressRing) {
            setRingProgress(DOM.elements.stressRing, stress);
            DOM.elements.stress.classList.toggle('hidden', stress <= 0);
            DOM.elements.stress.classList.toggle('low', stress >= 70);
        }

        // Stamina
        if (DOM.elements.staminaRing) {
            setRingProgress(DOM.elements.staminaRing, stamina);
            DOM.elements.stamina.classList.toggle('hidden', stamina >= 100);
        }

        // Oxygen
        if (DOM.elements.oxygenRing) {
            setRingProgress(DOM.elements.oxygenRing, oxygen);
            DOM.elements.oxygen.classList.toggle('hidden', oxygen >= 100 || !settings.toggles.oxygen);
        }

        // Sync GTA VI HUD Status Bars
        const clampPct = (v) => Math.max(0, Math.min(100, Number(v) || 0));
        if (DOM.gta6FillHealth) {
            DOM.gta6FillHealth.style.width = `${clampPct(health)}%`;
            DOM.gta6RowHealth.classList.toggle('low', health <= 25);
        }
        if (DOM.gta6RowArmor && DOM.gta6FillArmor) {
            DOM.gta6RowArmor.hidden = armor <= 0;
            DOM.gta6FillArmor.style.width = `${clampPct(armor)}%`;
        }
        if (DOM.gta6RowHunger && DOM.gta6FillHunger) {
            DOM.gta6RowHunger.hidden = !settings.toggles.hunger;
            DOM.gta6FillHunger.style.width = `${clampPct(hunger)}%`;
            DOM.gta6RowHunger.classList.toggle('low', hunger <= 25);
        }
        if (DOM.gta6RowThirst && DOM.gta6FillThirst) {
            DOM.gta6RowThirst.hidden = !settings.toggles.thirst;
            DOM.gta6FillThirst.style.width = `${clampPct(thirst)}%`;
            DOM.gta6RowThirst.classList.toggle('low', thirst <= 25);
        }
        if (DOM.gta6RowStress && DOM.gta6FillStress) {
            DOM.gta6RowStress.hidden = stress <= 0;
            DOM.gta6FillStress.style.width = `${clampPct(stress)}%`;
            DOM.gta6RowStress.classList.toggle('low', stress >= 70);
        }
    }

    // Update Server & Player Information
    function updateInfo(name, id, cash, bank, discord) {
        if (typeof name !== 'undefined' && name !== null) {
            DOM.serverName.textContent = name;
            if (DOM.gta6ServerName) DOM.gta6ServerName.textContent = String(name).toUpperCase();
        }
        if (typeof id !== 'undefined' && id !== null) {
            const idNum = String(id).replace(/^ID:\s*/i, '').trim();
            DOM.serverId.textContent = `ID: ${idNum}`;
            if (DOM.gta6ServerId) DOM.gta6ServerId.textContent = idNum;
        }
        if (typeof cash !== 'undefined' && cash !== null) {
            const fmtCash = formatCurrency(cash);
            DOM.cashValue.textContent = fmtCash;
            if (DOM.gta6Cash) DOM.gta6Cash.textContent = fmtCash;
        }
        if (typeof bank !== 'undefined' && bank !== null) {
            const fmtBank = formatCurrency(bank);
            DOM.bankValue.textContent = fmtBank;
            if (DOM.gta6Bank) DOM.gta6Bank.textContent = fmtBank;
        }
        if (typeof discord !== 'undefined' && discord !== null) {
            if (discord.trim() === '') {
                DOM.discordBtn.classList.add('hidden');
            } else {
                DOM.discordBtn.classList.remove('hidden');
                DOM.discordText.textContent = discord;
                DOM.discordBtn.href = discord.startsWith('http') ? discord : `https://${discord}`;
            }
        }
    }

    // Update Vehicle HUD
    function updateVehicle(show, speed, fuel, engine, seatbelt, engineOn, lightsOn, locked) {
        vehicleState.show = Boolean(show);
        vehicleState.speed = parseInt(speed, 10) || 0;
        vehicleState.fuel = parseInt(fuel, 10) || 0;
        vehicleState.engine = parseInt(engine, 10) || 0;
        vehicleState.seatbelt = Boolean(seatbelt);
        if (typeof engineOn !== 'undefined') vehicleState.engineOn = Boolean(engineOn);
        if (typeof lightsOn !== 'undefined') vehicleState.lightsOn = Boolean(lightsOn);
        if (typeof locked !== 'undefined') vehicleState.locked = Boolean(locked);

        updateVehicleUI();
    }

    function updateVehicleUI() {
        const showVeh = Boolean(settings.toggles.vehicle && vehicleState.show);
        if (DOM.gta6Vehicle) {
            DOM.gta6Vehicle.hidden = !showVeh;
        }
        if (!showVeh) {
            DOM.vehicleBox.classList.add('hidden');
            return;
        }

        DOM.vehicleBox.classList.remove('hidden');

        // Speed conversion
        const unit = settings.kmh ? 'KM/H' : 'MPH';
        const displaySpeed = settings.kmh ? vehicleState.speed : Math.round(vehicleState.speed * 0.621371);

        // Sync GTA VI Vehicle HUD
        if (DOM.gta6Speed) DOM.gta6Speed.textContent = String(displaySpeed);
        if (DOM.gta6SpeedUnit) DOM.gta6SpeedUnit.textContent = settings.kmh ? 'KMH' : 'MPH';
        if (DOM.gta6RingEngine && DOM.gta6ChipEngine) {
            const engPct = Math.max(0, Math.min(100, vehicleState.engine));
            DOM.gta6RingEngine.style.strokeDashoffset = (62.83 * (1 - engPct / 100)).toFixed(2);
            DOM.gta6ChipEngine.classList.toggle('warn', engPct <= 70 && engPct > 40);
            DOM.gta6ChipEngine.classList.toggle('low', engPct <= 40);
        }
        if (DOM.gta6RingFuel && DOM.gta6ChipFuel) {
            const fuelPct = Math.max(0, Math.min(100, vehicleState.fuel));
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

        // 1. Minimal Style Update
        if (DOM.speedValue) DOM.speedValue.textContent = displaySpeed;
        if (DOM.speedUnit) DOM.speedUnit.textContent = unit;

        const hideFuel = settings.hideFuelFull && vehicleState.fuel >= 100;
        DOM.fuelStat.classList.toggle('hidden', hideFuel);
        if (DOM.fuelBar) DOM.fuelBar.style.width = `${vehicleState.fuel}%`;

        const hideEngine = settings.hideEngineFull && vehicleState.engine >= 100;
        DOM.engineStat.classList.toggle('hidden', hideEngine);
        if (DOM.engineBar) DOM.engineBar.style.width = `${vehicleState.engine}%`;

        if (DOM.seatbelt) {
            DOM.seatbelt.classList.toggle('hidden', vehicleState.seatbelt);
            DOM.seatbelt.classList.toggle('on', vehicleState.seatbelt);
        }

        // 4. Indikator Status Live (Mesin / Lampu / Kunci / Sabuk — tampil di semua gaya speedo)
        if (DOM.indEngine) {
            DOM.indEngine.classList.toggle('is-on', vehicleState.engineOn);
            DOM.indEngine.classList.toggle('is-off', !vehicleState.engineOn);
            if (DOM.indEngineText) DOM.indEngineText.textContent = vehicleState.engineOn ? 'MESIN ON' : 'MESIN OFF';
        }
        if (DOM.indLights) {
            DOM.indLights.classList.toggle('is-lights-on', vehicleState.lightsOn);
            DOM.indLights.classList.toggle('is-off', !vehicleState.lightsOn);
            if (DOM.indLightsText) DOM.indLightsText.textContent = vehicleState.lightsOn ? 'LAMPU ON' : 'LAMPU';
        }
        if (DOM.indLock) {
            DOM.indLock.classList.toggle('is-locked', vehicleState.locked);
            DOM.indLock.classList.toggle('is-unlocked', !vehicleState.locked);
            if (DOM.indLockIcon) {
                DOM.indLockIcon.className = vehicleState.locked ? 'fas fa-lock' : 'fas fa-unlock';
            }
            if (DOM.indLockText) DOM.indLockText.textContent = vehicleState.locked ? 'KUNCI' : 'BUKA';
        }
        if (DOM.indSeatbelt) {
            DOM.indSeatbelt.classList.toggle('is-on', vehicleState.seatbelt);
            DOM.indSeatbelt.classList.toggle('is-warn', !vehicleState.seatbelt);
            if (DOM.indSeatbeltText) DOM.indSeatbeltText.textContent = vehicleState.seatbelt ? 'SABUK' : 'LEPAS';
        }

        // 2. Circle Style Update
        if (DOM.speedValueCircle) DOM.speedValueCircle.textContent = displaySpeed;
        if (DOM.speedUnitCircle) DOM.speedUnitCircle.textContent = unit;

        // Max speed for circle gauge full circle = 240
        const speedPct = Math.min(100, (displaySpeed / 240) * 100);
        setGaugeProgress(DOM.speedGauge, speedPct, 326.73);
        setGaugeProgress(DOM.fuelGauge, vehicleState.fuel, 100.53);
        setGaugeProgress(DOM.engineGauge, vehicleState.engine, 100.53);

        // 3. Digital Style Update
        if (DOM.speedValueDigital) DOM.speedValueDigital.textContent = String(displaySpeed).padStart(3, '0');
        if (DOM.speedUnitDigital) DOM.speedUnitDigital.textContent = unit;
        if (DOM.fuelDigital) DOM.fuelDigital.style.width = `${vehicleState.fuel}%`;
        if (DOM.engineDigital) DOM.engineDigital.style.width = `${vehicleState.engine}%`;
    }

    // Suara chime ringan Web Audio API (khusus Pengumuman Server withSound=true; Admin DM hening)
    let sharedAudioCtx = null;
    function playAnnouncementChime() {
        try {
            const AudioCtx = window.AudioContext || window.webkitAudioContext;
            if (!AudioCtx) return;
            if (!sharedAudioCtx) {
                sharedAudioCtx = new AudioCtx();
            }
            if (sharedAudioCtx.state === 'suspended') {
                sharedAudioCtx.resume().catch(() => {});
            }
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
            // Abaikan bila perangkat tidak memiliki audio output
        }
    }

    // Helper SVG ikon GF-UI (100% createElementNS — 0 innerHTML)
    const SVG_NS = 'http://www.w3.org/2000/svg';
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

    // Banner Atas-Tengah (POSISI TETAP Top-Center, Gaya GF-UI — 100% textContent)
    const ALLOWED_BANNER_TONES = new Set(['gold', 'warning', 'danger', 'dm', 'info', 'success']);
    function showBanner(tone, title, message, durationMs, withSound) {
        if (!DOM.bannerStack) return;
        const safeTone = ALLOWED_BANNER_TONES.has(tone) ? tone : 'gold';
        const duration = Math.max(2500, Math.min(12000, parseInt(durationMs, 10) || 7500));

        while (DOM.bannerStack.children.length >= 2) {
            DOM.bannerStack.removeChild(DOM.bannerStack.firstElementChild);
        }

        const bannerEl = document.createElement('div');
        bannerEl.className = `hud-banner hud-banner--${safeTone}`;

        bannerEl.appendChild(createGfIconBadge(safeTone));

        const textWrap = document.createElement('div');
        textWrap.className = 'gf-toast-text';

        const titleEl = document.createElement('div');
        titleEl.className = 'hud-banner__title';
        titleEl.textContent = String(title || 'PENGUMUMAN');
        textWrap.appendChild(titleEl);

        const msgEl = document.createElement('div');
        msgEl.className = 'hud-banner__message';
        msgEl.textContent = String(message || '');
        textWrap.appendChild(msgEl);

        bannerEl.appendChild(textWrap);

        const barEl = document.createElement('div');
        barEl.className = 'gf-toast-bar';
        barEl.style.animationDuration = `${duration}ms`;
        bannerEl.appendChild(barEl);

        DOM.bannerStack.appendChild(bannerEl);
        requestAnimationFrame(() => {
            bannerEl.classList.add('is-visible');
        });

        if (Boolean(withSound)) {
            playAnnouncementChime();
        }

        setTimeout(() => {
            bannerEl.classList.remove('is-visible');
            setTimeout(() => {
                if (bannerEl.parentNode === DOM.bannerStack) {
                    DOM.bannerStack.removeChild(bannerEl);
                }
            }, 240);
        }, duration);
    }

    // Toast Tengah-Kanan (POSISI TETAP Center-Right, Gaya GF-UI, 0 backdrop-filter, 100% textContent)
    const ALLOWED_TOAST_TONES = new Set(['success', 'gold', 'warning', 'error', 'danger', 'info']);
    function showToast(tone, title, message, durationMs) {
        if (!DOM.toastStack) return;
        const safeTone = ALLOWED_TOAST_TONES.has(tone) ? tone : 'info';
        const duration = Math.max(1500, Math.min(10000, parseInt(durationMs, 10) || 4200));

        while (DOM.toastStack.children.length >= 4) {
            DOM.toastStack.removeChild(DOM.toastStack.firstElementChild);
        }

        const toastEl = document.createElement('div');
        toastEl.className = `hud-toast hud-toast--${safeTone}`;

        toastEl.appendChild(createGfIconBadge(safeTone));

        const textWrap = document.createElement('div');
        textWrap.className = 'gf-toast-text';

        const titleEl = document.createElement('div');
        titleEl.className = 'hud-toast__title';
        titleEl.textContent = String(title || 'Notifikasi');
        textWrap.appendChild(titleEl);

        const msgEl = document.createElement('div');
        msgEl.className = 'hud-toast__message';
        msgEl.textContent = String(message || '');
        textWrap.appendChild(msgEl);

        toastEl.appendChild(textWrap);

        const barEl = document.createElement('div');
        barEl.className = 'gf-toast-bar';
        barEl.style.animationDuration = `${duration}ms`;
        toastEl.appendChild(barEl);

        DOM.toastStack.appendChild(toastEl);
        requestAnimationFrame(() => {
            toastEl.classList.add('is-visible');
        });

        setTimeout(() => {
            toastEl.classList.remove('is-visible');
            setTimeout(() => {
                if (toastEl.parentNode === DOM.toastStack) {
                    DOM.toastStack.removeChild(toastEl);
                }
            }, 220);
        }, duration);
    }

    // ==========================================
    // GF-UI Progress Bar (Aktivitas pergerakan)
    // ==========================================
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
        if (DOM.gfProgressCancel) {
            DOM.gfProgressCancel.hidden = !Boolean(canCancel);
        }
        DOM.gfProgress.classList.add('show');

        const startedAt = performance.now();
        const step = (now) => {
            const p = Math.min(1, (now - startedAt) / duration);
            const pct = Math.round(p * 100);
            DOM.gfProgressFill.style.width = `${(p * 100).toFixed(2)}%`;
            DOM.gfProgressPercent.textContent = `${pct}%`;
            if (p < 1) {
                progressRaf = requestAnimationFrame(step);
            } else {
                progressRaf = 0;
                progressHideTimer = setTimeout(() => {
                    DOM.gfProgress.classList.remove('show');
                }, 180);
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
            progressHideTimer = setTimeout(() => {
                DOM.gfProgress.classList.remove('show', 'cancelled');
            }, 420);
        } else {
            DOM.gfProgressFill.style.width = '100%';
            DOM.gfProgressPercent.textContent = '100%';
            progressHideTimer = setTimeout(() => {
                DOM.gfProgress.classList.remove('show');
            }, 150);
        }
    }

    // ==========================================
    // GF-UI Left Help Text (Petunjuk tombol kiri layar — 0 innerHTML)
    // ==========================================
    function renderInlineKeys(container, rawText) {
        container.textContent = '';
        const text = String(rawText || '');
        const regex = /\[([^\]]+)\]/g;
        let lastIndex = 0;
        let match;
        while ((match = regex.exec(text)) !== null) {
            if (match.index > lastIndex) {
                container.appendChild(document.createTextNode(text.slice(lastIndex, match.index)));
            }
            const kbd = document.createElement('kbd');
            kbd.className = 'inline';
            kbd.textContent = match[1];
            container.appendChild(kbd);
            lastIndex = regex.lastIndex;
        }
        if (lastIndex < text.length) {
            container.appendChild(document.createTextNode(text.slice(lastIndex)));
        }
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
        if (Date.now() < helpTextHideGuardUntil) {
            return;
        }
        const safeKey = String(key || '').trim();
        DOM.gfTextUiKey.textContent = safeKey;
        DOM.gfTextUi.classList.toggle('no-key', !safeKey);
        renderInlineKeys(DOM.gfTextUiText, text);
        DOM.gfTextUi.classList.add('show');
    }

    // ==========================================
    // Kartu Identitas Fisik Overlay (KTP / SIM / BPJS / Lisensi — 0 innerHTML)
    // ==========================================
    let idCardTimer = null;
    function showIdCard(rawJson) {
        const cardEl = document.getElementById('ki-idcard');
        if (!cardEl) return;
        let d = null;
        try {
            d = typeof rawJson === 'string' ? JSON.parse(rawJson) : rawJson;
        } catch (_e) {
            return;
        }
        if (!d || typeof d !== 'object') return;

        const kind = ['ktp', 'sim', 'bpjs', 'hunt'].includes(String(d.kind || '').toLowerCase())
            ? String(d.kind).toLowerCase()
            : 'ktp';
        cardEl.setAttribute('data-kind', kind);

        const holder = String(d.holder || 'Warga Kota Impian');
        const initials = holder
            .split(/\s+/)
            .filter(Boolean)
            .slice(0, 2)
            .map(w => w.charAt(0).toUpperCase())
            .join('') || 'KI';

        const setTxt = (id, val) => {
            const el = document.getElementById(id);
            if (el) el.textContent = String(val || '-');
        };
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
        idCardTimer = setTimeout(() => {
            cardEl.classList.remove('show');
        }, 7500);
    }

    // Toggle Overall HUD Visibility
    function toggleHud(visible) {
        if (visible) {
            DOM.hudContainer.style.opacity = '1';
            DOM.hudContainer.style.pointerEvents = 'none';
        } else {
            DOM.hudContainer.style.opacity = '0';
        }
    }

    // Toggle Settings Menu
    function toggleSettings(visible) {
        const isVisible = typeof visible === 'boolean' ? visible : !DOM.settingsMenu.classList.contains('visible');
        if (isVisible) {
            DOM.settingsMenu.classList.add('visible');
            DOM.hudContainer.style.pointerEvents = 'auto';
        } else {
            DOM.settingsMenu.classList.remove('visible');
            DOM.hudContainer.style.pointerEvents = 'none';
            emitCef('hud:closeSettings');
        }
    }

    // ==========================================
    // 7. Attach SAMP CEF Listeners (via cef-bridge.js)
    // ==========================================
    onCef('hud:update', function (health, armor, hunger, thirst, stamina, oxygen, stress) {
        updateStatus(health, armor, hunger, thirst, stamina, oxygen, stress);
    });

    onCef('hud:updateInfo', function (name, id, cash, bank, discord) {
        updateInfo(name, id, cash, bank, discord);
    });

    onCef('hud:updateVehicle', function (show, speed, fuel, engine, seatbelt, engineOn, lightsOn, locked) {
        updateVehicle(show, speed, fuel, engine, seatbelt, engineOn, lightsOn, locked);
    });

    onCef('hud:toggle', function (visible) {
        toggleHud(visible);
    });

    onCef('hud:toggleSettings', function (visible) {
        toggleSettings(visible);
    });

    onCef('hud:setLogo', function (url) {
        if (DOM.serverLogo && url) {
            DOM.serverLogo.src = url;
        }
    });

    onCef('hud:toast', function (tone, title, message, durationMs) {
        showToast(tone, title, message, durationMs);
    });

    onCef('hud:banner', function (tone, title, message, durationMs, withSound) {
        showBanner(tone, title, message, durationMs, withSound);
    });

    onCef('hud:setStyle', function (style) {
        settings.hudStyle = style === 'gta6' ? 'gta6' : 'classic';
        saveSettingsToStorage();
        applySettings();
    });

    onCef('hud:progressStart', function (label, durationMs, canCancel) {
        startProgress(label, durationMs, canCancel);
    });

    onCef('hud:progressEnd', function (cancelled) {
        endProgress(cancelled);
    });

    onCef('hud:helpText', function (show, key, text) {
        showHelpText(show, key, text);
    });

    // ==========================================
    // Hotbar Slot 1-5 Overlay (Toggle TAB + Auto-Hide 3 detik + Ikon PNG — 0 innerHTML)
    // ==========================================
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
            if (Object.prototype.hasOwnProperty.call(HOTBAR_ICON_MAP, stem)) {
                return HOTBAR_ICON_MAP[stem];
            }
        }
        const rawCode = String(itemCode || '').trim().toLowerCase();
        if (rawCode && Object.prototype.hasOwnProperty.call(HOTBAR_CODE_ICON_FALLBACK, rawCode)) {
            const fbKey = HOTBAR_CODE_ICON_FALLBACK[rawCode];
            if (Object.prototype.hasOwnProperty.call(HOTBAR_ICON_MAP, fbKey)) {
                return HOTBAR_ICON_MAP[fbKey];
            }
        }
        return '';
    }

    let hotbarVisible = false;
    let hotbarHideTimer = null;
    let hotbarActiveSlot = 0;
    let hotbarSlots = [
        { slot: 1, itemId: 0, name: '', qty: 0, iconFile: '', code: '' },
        { slot: 2, itemId: 0, name: '', qty: 0, iconFile: '', code: '' },
        { slot: 3, itemId: 0, name: '', qty: 0, iconFile: '', code: '' },
        { slot: 4, itemId: 0, name: '', qty: 0, iconFile: '', code: '' },
        { slot: 5, itemId: 0, name: '', qty: 0, iconFile: '', code: '' }
    ];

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
        const initials = String(name || '').split(/\s+/).filter(Boolean).slice(0, 2).map(w => w.charAt(0).toUpperCase()).join('') || 'IT';
        const glyph = document.createElement('div');
        glyph.className = 'ki-hotbar-glyph';
        glyph.textContent = initials;
        return glyph;
    }

    function renderHotbar() {
        const barEl = document.getElementById('ki-hotbar');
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
        const parsed = [];
        const parts = text ? text.split('|') : [];
        for (let i = 0; i < 5; i++) {
            const seg = parts[i] ? parts[i].split('~') : [];
            const slotNum = parseInt(seg[0], 10) || (i + 1);
            const itemId = parseInt(seg[1], 10) || 0;
            const name = seg[2] ? String(seg[2]) : '';
            const qty = parseInt(seg[3], 10) || 0;
            const iconFile = seg[4] ? String(seg[4]) : '';
            const code = seg[5] ? String(seg[5]) : '';
            parsed.push({ slot: slotNum, itemId, name, qty, iconFile, code });
        }
        hotbarSlots = parsed;
        renderHotbar();
    }

    onCef('hud:hotbarData', function (rawPayload) {
        updateHotbarData(rawPayload);
    });

    onCef('hud:hotbarToggle', function () {
        if (hotbarVisible) {
            hideHotbarNow();
        } else {
            showHotbarAutoHide(0);
        }
    });

    onCef('hud:hotbarPulse', function (slotNum) {
        const num = parseInt(slotNum, 10) || 0;
        showHotbarAutoHide(num);
    });

    onCef('hud:hotbarHide', function () {
        if (!hotbarVisible && hotbarHideTimer === null) return;
        hideHotbarNow();
    });

    onCef('hud:idCard', function (rawJson) {
        showIdCard(rawJson);
    });

    // ESC handling when the server uses CEF_ESCAPE_MENU_CUSTOM.
    onCef('cef:escape_menu', function (visible) {
        if (DOM.settingsMenu.classList.contains('visible') && !visible) {
            toggleSettings(false);
        }
    });

    // ==========================================
    // 8. Interactive Settings Menu Setup
    // ==========================================
    function setupSettingsEvents() {
        // Tab switching
        document.querySelectorAll('.nav-tab').forEach(tab => {
            tab.addEventListener('click', function () {
                const targetTab = this.getAttribute('data-tab');
                document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
                document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));

                this.classList.add('active');
                const activeContent = document.getElementById(`tab-${targetTab}`);
                if (activeContent) activeContent.classList.add('active');
            });
        });

        // HUD Model Style buttons (Classic Default vs GTA VI)
        document.querySelectorAll('.hud-model-btn').forEach(btn => {
            btn.addEventListener('click', function () {
                const chosen = this.getAttribute('data-hud-style') === 'gta6' ? 'gta6' : 'classic';
                settings.hudStyle = chosen;
                saveSettingsToStorage();
                applySettings();
                emitCef('hud:setStyle', chosen);
            });
        });

        // Position grid buttons
        document.querySelectorAll('.position-btn').forEach(btn => {
            btn.addEventListener('click', function () {
                settings.position = this.getAttribute('data-pos');
                applySettings();
            });
        });

        // Theme grid buttons
        document.querySelectorAll('.theme-btn').forEach(btn => {
            btn.addEventListener('click', function () {
                const themeName = this.getAttribute('data-theme');
                applyTheme(themeName);
            });
        });

        // Shape grid buttons
        document.querySelectorAll('.shape-btn').forEach(btn => {
            btn.addEventListener('click', function () {
                settings.shape = this.getAttribute('data-shape');
                applySettings();
            });
        });

        // Status size slider
        if (DOM.statusSizeSlider) {
            DOM.statusSizeSlider.addEventListener('input', function () {
                settings.statusSize = parseInt(this.value, 10);
                applySettings();
            });
        }

        // Speedometer style buttons
        document.querySelectorAll('.speedo-btn').forEach(btn => {
            btn.addEventListener('click', function () {
                settings.speedoStyle = this.getAttribute('data-speedo');
                applySettings();
            });
        });

        // Status style buttons
        document.querySelectorAll('.style-btn').forEach(btn => {
            btn.addEventListener('click', function () {
                settings.statusStyle = this.getAttribute('data-style');
                applySettings();
            });
        });

        // Logo animation buttons
        document.querySelectorAll('.anim-btn').forEach(btn => {
            btn.addEventListener('click', function () {
                settings.logoAnim = this.getAttribute('data-anim');
                applySettings();
            });
        });

        // Checkboxes / Toggles
        if (DOM.toggles.minimap) DOM.toggles.minimap.addEventListener('change', e => { settings.toggles.minimap = e.target.checked; applySettings(); emitCef('hud:minimap', e.target.checked); });
        if (DOM.toggles.hunger) DOM.toggles.hunger.addEventListener('change', e => { settings.toggles.hunger = e.target.checked; applySettings(); });
        if (DOM.toggles.thirst) DOM.toggles.thirst.addEventListener('change', e => { settings.toggles.thirst = e.target.checked; applySettings(); });
        if (DOM.toggles.oxygen) DOM.toggles.oxygen.addEventListener('change', e => { settings.toggles.oxygen = e.target.checked; applySettings(); });
        if (DOM.toggles.vehicle) DOM.toggles.vehicle.addEventListener('change', e => { settings.toggles.vehicle = e.target.checked; applySettings(); });
        if (DOM.toggles.statusbar) DOM.toggles.statusbar.addEventListener('change', e => { settings.toggles.statusbar = e.target.checked; applySettings(); });
        if (DOM.toggles.servername) DOM.toggles.servername.addEventListener('change', e => { settings.toggles.servername = e.target.checked; applySettings(); });
        if (DOM.toggles.playerid) DOM.toggles.playerid.addEventListener('change', e => { settings.toggles.playerid = e.target.checked; applySettings(); });
        if (DOM.toggles.cash) DOM.toggles.cash.addEventListener('change', e => { settings.toggles.cash = e.target.checked; applySettings(); });
        if (DOM.toggles.bank) DOM.toggles.bank.addEventListener('change', e => { settings.toggles.bank = e.target.checked; applySettings(); });
        if (DOM.toggles.border) DOM.toggles.border.addEventListener('change', e => { settings.border = e.target.checked; applySettings(); });
        if (DOM.toggles.background) DOM.toggles.background.addEventListener('change', e => { settings.background = e.target.checked; applySettings(); });
        if (DOM.toggles.hideFuel) DOM.toggles.hideFuel.addEventListener('change', e => { settings.hideFuelFull = e.target.checked; applySettings(); });
        if (DOM.toggles.hideEngine) DOM.toggles.hideEngine.addEventListener('change', e => { settings.hideEngineFull = e.target.checked; applySettings(); });
        if (DOM.toggles.kmh) DOM.toggles.kmh.addEventListener('change', e => { settings.kmh = e.target.checked; applySettings(); });

        // Custom colors inputs
        Object.keys(DOM.colors).forEach(key => {
            const colorEl = DOM.colors[key];
            if (colorEl) {
                colorEl.addEventListener('input', function () {
                    settings.colors[key] = this.value;
                    applySettings();
                });
            }
        });

        // Close button
        if (DOM.closeBtn) {
            DOM.closeBtn.addEventListener('click', function () {
                toggleSettings(false);
            });
        }

        // Save button
        if (DOM.saveBtn) {
            DOM.saveBtn.addEventListener('click', function () {
                saveSettingsToStorage();
                emitCef('hud:saveSettings', JSON.stringify(settings));
                toggleSettings(false);
            });
        }

        // Reset button
        if (DOM.resetBtn) {
            DOM.resetBtn.addEventListener('click', function () {
                settings = JSON.parse(JSON.stringify(DEFAULT_SETTINGS));
                saveSettingsToStorage();
                applySettings();
                emitCef('hud:resetSettings');
            });
        }

        // ESC Key listener to close settings menu
        window.addEventListener('keydown', function (e) {
            if (e.key === 'Escape' || e.keyCode === 27) {
                if (DOM.settingsMenu.classList.contains('visible')) {
                    toggleSettings(false);
                }
            }
        });
    }

    // ==========================================
    // 9. Startup & Development Polyfill Data
    // ==========================================
    function init() {
        loadSettingsFromStorage();
        applySettings();
        setupSettingsEvents();

        // Initial default state setup
        updateStatus(85, 60, 90, 75, 100, 100);
        updateInfo('Kota Impian Roleplay', '0', 5000, 25000, '');

        // Development / Standalone Browser Mock Data Loop
        if (!isCefAvailable) {
            console.log('[ASYRAFI HUD] Running in Standalone Mock Mode.');
            let mockSpeed = 45;
            let mockSpeedDir = 1;

            setInterval(() => {
                mockSpeed += mockSpeedDir * 2;
                if (mockSpeed >= 160) mockSpeedDir = -1;
                if (mockSpeed <= 10) mockSpeedDir = 1;

                updateVehicle(true, mockSpeed, 85, 95, true);
            }, 500);
        }

        // Notify the server that all listeners are registered
        if (isCefAvailable) {
            emitCef('hud:pageReady');
            emitCef('hud:minimap', settings.toggles.minimap);

            // Auto-recreate World2D RP bubble saat jendela klien kembali aktif/focus (Alt-Tab / 2 klien 1 PC)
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

    // Initialize when DOM is ready
    if (document.readyState === 'loading') {
        document.addEventListener('DOMContentLoaded', init);
    } else {
        init();
    }

})();
