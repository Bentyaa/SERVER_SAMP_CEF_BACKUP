const app = document.getElementById('ffd');
const card = document.getElementById('ffd-card');
const cardBg = document.getElementById('ffd-cardBg');
const fields = document.getElementById('ffd-fields');
const photo = document.getElementById('ffd-photo');

let closeTimer = null;
let lastLayout = null;
let lastPayload = null;

const CARD_LAYOUTS = {
    police: {
        ratio: 1576 / 998,
        image: new URL('./police_card.png', import.meta.url).href,
        photo: { x: 4.3, y: 36.0, w: 21.0, h: 38.0, radius: 0.9 },
        fields: [
            { key: 'dateOfBirth', x: 32.0, y: 42.6, w: 15.5, size: 0.85, spacing: '0.02em' },
            { key: 'rank', x: 32.0, y: 54.0, w: 17.0, size: 0.82, spacing: '0.01em' },
            { key: 'badgeNumber', x: 32.0, y: 65.4, w: 13.0, size: 0.86, spacing: '0.02em' },
            { key: 'bloodType', x: 32.0, y: 77.9, w: 10.0, size: 0.86, spacing: '0.02em' },
            { key: 'height', x: 60.8, y: 42.6, w: 11.0, size: 0.84, spacing: '0.02em' },
            { key: 'issueDate', x: 60.8, y: 54.0, w: 13.0, size: 0.84, spacing: '0.02em' },
            { key: 'expires', x: 60.8, y: 65.4, w: 13.0, size: 0.84, spacing: '0.02em' },
            { key: 'signature', x: 59.5, y: 77.2, w: 17.0, size: 1.35, className: 'signature' }
        ]
    },

    ambulance: {
        ratio: 1559 / 1009,
        image: new URL('./ambulance_card.png', import.meta.url).href,
        photo: { x: 3.0, y: 33.8, w: 16.0, h: 33.8, radius: 1.2 },
        fields: [
            { key: 'dateOfBirth', x: 30.5, y: 39.6, w: 17.0, size: 0.86, color: '#0f2541', spacing: '0.02em' },
            { key: 'position', x: 30.5, y: 51.6, w: 17.5, size: 0.86, color: '#0f2541', spacing: '0.01em' },
            { key: 'certification', x: 30.5, y: 63.7, w: 17.0, size: 0.86, color: '#0f2541', spacing: '0.02em' },
            { key: 'bloodType', x: 30.5, y: 75.7, w: 12.0, size: 0.86, color: '#0f2541', spacing: '0.02em' },
            { key: 'issueDate', x: 61.0, y: 39.6, w: 14.0, size: 0.86, color: '#0f2541', spacing: '0.02em' },
            { key: 'expires', x: 61.0, y: 51.6, w: 14.0, size: 0.86, color: '#0f2541', spacing: '0.02em' },
            { key: 'signature', x: 61.0, y: 66.4, w: 17.0, size: 1.35, className: 'signature dark' }
        ]
    },

    identity: {
        ratio: 1672 / 941,
        image: new URL('./identity_card.png', import.meta.url).href,
        photo: { x: 5.8, y: 31.8, w: 21.1, h: 43.6, radius: 2.0 },
        fields: [
            { key: 'dateOfBirth', x: 33.4, y: 42.7, w: 14.5, size: 0.95, spacing: '0.02em' },
            { key: 'gender', x: 52.1, y: 42.7, w: 5.0, size: 0.95, spacing: '0.02em' },
            { key: 'height', x: 66.5, y: 42.7, w: 10.5, size: 0.95, spacing: '0.02em' },
            { key: 'signature', x: 45.5, y: 55.2, w: 27.0, size: 1.75, className: 'signature' },
            { key: 'expires', x: 56.3, y: 76.0, w: 10.5, size: 0.92, spacing: '0.02em' },
            { key: 'identificationCode', x: 70.5, y: 76.0, w: 22.0, size: 0.88, spacing: '0.01em' }
        ]
    },

    driver: {
        ratio: 1665 / 944,
        image: new URL('./driver_card.png', import.meta.url).href,
        photo: { x: 5.4, y: 29.8, w: 21.7, h: 48.0, radius: 1.8 },
        fields: [
            { key: 'dateOfBirth', x: 31.2, y: 42.4, w: 14.5, size: 0.95, spacing: '0.02em' },
            { key: 'gender', x: 51.2, y: 42.4, w: 5.0, size: 0.95, spacing: '0.02em' },
            { key: 'height', x: 65.5, y: 42.4, w: 5.5, size: 0.95, spacing: '0.02em' },
            { key: 'driverLicenses', x: 81.7, y: 42.4, w: 13.0, size: 0.82, spacing: '0.01em' },
            { key: 'signature', x: 44.6, y: 50.8, w: 30.0, size: 1.75, className: 'signature' },
            { key: 'expires', x: 55.5, y: 75.1, w: 10.5, size: 0.92, spacing: '0.02em' },
            { key: 'identificationCode', x: 72.0, y: 75.1, w: 22.0, size: 0.88, spacing: '0.01em' }
        ]
    },

    hunting: {
        ratio: 1535 / 1024,
        image: new URL('./hunting_card.png', import.meta.url).href,
        photo: { x: 1.6, y: 31.9, w: 27.0, h: 43.7, radius: 1.2 },
        fields: [
            { key: 'dateOfBirth', x: 34.7, y: 40.2, w: 22.5, size: 0.98, spacing: '0.02em' },
            { key: 'signature', x: 34.7, y: 55.8, w: 26.5, size: 1.55, className: 'signature' },
            { key: 'expires', x: 31.8, y: 73.2, w: 13.5, size: 0.92, spacing: '0.02em' },
            { key: 'licenseClass', x: 51.5, y: 73.2, w: 18.0, size: 0.76, spacing: '0.01em' },
            { key: 'permitNumber', x: 72.7, y: 39.0, w: 21.0, size: 0.86, spacing: '0.01em' },
            { key: 'issued', x: 72.6, y: 75.2, w: 20.0, size: 0.86, spacing: '0.01em' }
        ]
    },

};

function safeValue(payload, key) {
    const value = payload?.[key];
    if (value === undefined || value === null) return '';
    return String(value).trim();
}

function clamp(number, min, max) {
    return Math.max(min, Math.min(max, number));
}

function setCardImage(layout) {
    const image = layout.image;
    const src = image;

    card.style.setProperty('--ratio', String(layout.ratio || (16 / 9)));

    if (cardBg.getAttribute('src') !== src) {
        cardBg.setAttribute('src', src);
    }
}

function setPhoto(layout) {
    if (!photo) return;

    if (!layout.photo) {
        photo.classList.add('hidden');
        photo.removeAttribute('src');
        return;
    }

    const p = layout.photo;

    photo.style.setProperty('--photo-left', `${p.x}%`);
    photo.style.setProperty('--photo-top', `${p.y}%`);
    photo.style.setProperty('--photo-width', `${p.w}%`);
    photo.style.setProperty('--photo-height', `${p.h}%`);
    photo.style.setProperty('--photo-radius', `${p.radius || 1}%`);

    const photoUrl = new URL('../assets/emblem.jpg', import.meta.url).href;

    if (photoUrl) {
        photo.src = photoUrl;
        photo.classList.remove('hidden');
    } else {
        photo.classList.add('hidden');
        photo.removeAttribute('src');
    }
}

function getFontPx(def) {
    const rect = card.getBoundingClientRect();
    const cardWidth = rect.width || 520;
    const base = cardWidth / 100;
    const raw = (def.size || 0.9) * base * 2;
    const isSignature = String(def.className || '').includes('signature');

    if (isSignature) {
        return clamp(raw, 9, 24);
    }

    return clamp(raw, 6, 15);
}

function renderFields(layout, payload) {
    fields.replaceChildren();

    for (const def of layout.fields || []) {
        const value = safeValue(payload, def.key);
        if (!value) continue;

        const element = document.createElement('div');
        element.className = `field-value ${def.className || ''}`.trim();
        element.textContent = value;

        element.style.setProperty('--x', `${def.x}%`);
        element.style.setProperty('--y', `${def.y}%`);
        element.style.setProperty('--w', def.w ? `${def.w}%` : 'auto');
        element.style.setProperty('--h', def.h ? `${def.h}%` : 'auto');
        element.style.fontSize = `${getFontPx(def)}px`;

        if (def.color) element.style.setProperty('--color', def.color);
        if (def.weight) element.style.setProperty('--weight', def.weight);
        if (def.spacing) element.style.setProperty('--spacing', def.spacing);
        if (def.transform) element.style.setProperty('--transform', def.transform);

        fields.appendChild(element);
    }
}

function openCard(payload) {
    const type = payload?.type || 'identity';
    const layout = CARD_LAYOUTS[type] || CARD_LAYOUTS.identity;

    clearTimeout(closeTimer);
    lastLayout = layout;
    lastPayload = payload;

    setCardImage(layout);
    setPhoto(layout);

    app.classList.remove('hidden');
    app.setAttribute('aria-hidden', 'false');

    requestAnimationFrame(() => renderFields(layout, payload));

    if (payload.autoClose && Number(payload.autoCloseSeconds) > 0) {
        closeTimer = setTimeout(closeCard, Number(payload.autoCloseSeconds) * 1000);
    }
}

function closeCard() {
    clearTimeout(closeTimer);
    closeTimer = null;
    app.classList.add('hidden');
    app.setAttribute('aria-hidden', 'true');
    fields.replaceChildren();
}

window.addEventListener('resize', () => {
    if (!app.classList.contains('hidden') && lastLayout && lastPayload) {
        renderFields(lastLayout, lastPayload);
    }
});


export function presentDocument(data) {
    const types = {ktp:'identity',sim:'driver',hunt:'hunting',police:'police',ambulance:'ambulance'};
    const type = Object.hasOwn(types, data.kind) ? types[data.kind] : null;
    if (!type) {
        closeCard();
        return false;
    }
    document.getElementById('ffd-info').textContent =
        [data.holder, data.origin, data.phone, data.faction, data.status].filter(Boolean).join(' · ');
    openCard({
        type, dateOfBirth:data.dob, rank:data.rank, position:data.rank,
        badgeNumber:data.badgeNo, bloodType:'—', certification:'—',
        gender:String(data.gender || '—').slice(0,1), signature:data.holder, fullname:data.holder,
        identificationCode:data.badgeNo, driverId:data.badgeNo, permitNumber:data.badgeNo,
        licenseClass:'—', driverLicenses:data.status?.includes('A & C') ? 'A & C' : '—', height:'—', expires:'—', issued:'—', issueDate:'—',
        autoClose:true, autoCloseSeconds:7.5
    });
    return true;
}
