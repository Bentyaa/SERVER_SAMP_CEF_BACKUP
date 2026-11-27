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

        // Refresh vehicle HUD view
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
    }

    // Update Server & Player Information
    function updateInfo(name, id, cash, bank, discord) {
        if (typeof name !== 'undefined' && name !== null) DOM.serverName.textContent = name;
        if (typeof id !== 'undefined' && id !== null) DOM.serverId.textContent = id;
        if (typeof cash !== 'undefined' && cash !== null) DOM.cashValue.textContent = formatCurrency(cash);
        if (typeof bank !== 'undefined' && bank !== null) DOM.bankValue.textContent = formatCurrency(bank);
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
        if (!settings.toggles.vehicle || !vehicleState.show) {
            DOM.vehicleBox.classList.add('hidden');
            return;
        }

        DOM.vehicleBox.classList.remove('hidden');

        // Speed conversion
        const unit = settings.kmh ? 'KM/H' : 'MPH';
        const displaySpeed = settings.kmh ? vehicleState.speed : Math.round(vehicleState.speed * 0.621371);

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

    // Banner Atas-Tengah: Pengumuman Server (+suara) & Admin DM (hening) — 100% textContent
    const ALLOWED_BANNER_TONES = new Set(['gold', 'warning', 'danger', 'dm']);
    function showBanner(tone, title, message, durationMs, withSound) {
        if (!DOM.bannerStack) return;
        const safeTone = ALLOWED_BANNER_TONES.has(tone) ? tone : 'gold';
        const duration = Math.max(2500, Math.min(12000, parseInt(durationMs, 10) || 7500));

        while (DOM.bannerStack.children.length >= 2) {
            DOM.bannerStack.removeChild(DOM.bannerStack.firstElementChild);
        }

        const bannerEl = document.createElement('div');
        bannerEl.className = `hud-banner hud-banner--${safeTone}`;

        const titleEl = document.createElement('div');
        titleEl.className = 'hud-banner__title';
        titleEl.textContent = String(title || 'PENGUMUMAN');
        bannerEl.appendChild(titleEl);

        const msgEl = document.createElement('div');
        msgEl.className = 'hud-banner__message';
        msgEl.textContent = String(message || '');
        bannerEl.appendChild(msgEl);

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

    // Toast Tengah-Kanan (0 backdrop-filter, XSS-safe via textContent)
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

        const titleEl = document.createElement('div');
        titleEl.className = 'hud-toast__title';
        titleEl.textContent = String(title || 'Notifikasi');
        toastEl.appendChild(titleEl);

        const msgEl = document.createElement('div');
        msgEl.className = 'hud-toast__message';
        msgEl.textContent = String(message || '');
        toastEl.appendChild(msgEl);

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
        }
    }

    // Initialize when DOM is ready
    if (document.readyState === 'loading') {
        document.addEventListener('DOMContentLoaded', init);
    } else {
        init();
    }

})();
