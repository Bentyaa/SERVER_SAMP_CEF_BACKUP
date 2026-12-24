import { defaults, strings } from './defaults.js';

const storageKey = 'evostate.tuff.settings.v1';
defaults.SPEEDTYPE = 11;
defaults.DISABLEMILEAGE = true;
defaults.PLAYERINFO.STATUS.TYPE = 6;
defaults.PLAYERINFO.SPECIFIC.BLACKMONEY = false;
let config = defaults;
try {
    const saved = JSON.parse(localStorage.getItem(storageKey));
    if (saved?.PLAYERINFO?.STATUS) config = saved;
} catch {}
const notify = (name, data) => parent.postMessage({ name, data }, '*');
const dispatch = data => window.dispatchEvent(new MessageEvent('message', { data }));
let driving = false;
const player = { Health:100, Armor:0, Hunger:100, Thrist:100, Oxygen:100, Stamina:100, Stress:0, Proximity:2 };
function updatePlayer(fields) {
    Object.assign(player, fields);
    dispatch({type:'updatePlayerData', data:{...player}});
}
function configure() {
    dispatch({type:'setData', data:{...config, IN_VEHICLE:driving}});
    notify('preferences', config);
}
window.hudAction = (name, data) => {
    if (name === 'ApplySettings' || name === 'ResetEverything') {
        config = name === 'ResetEverything' ? defaults : {...config, ...data.data};
        config.PLAYERINFO.SPECIFIC.BLACKMONEY = false;
        config.DISABLEMILEAGE = true;
        localStorage.setItem(storageKey, JSON.stringify(config));
        configure();
    } else {
        if (name === 'ExitSettings') notify('preferences', config);
        notify(name, data);
    }
    return {};
};
window.hudReady = () => {
    dispatch({type:'setInitData', strings, logoSettings:{width:'5vh',height:'5vh',rounded:'100px'}});
    configure();
    dispatch({type:'playerLoaded'});
    dispatch({type:'setHudVisibility',visible:true});
    updatePlayer({});
    notify('ready');
};
window.addEventListener('message', event => {
    if (event.source !== parent) return;
    event.stopImmediatePropagation();
    const d = event.data;
    if (d.type === 'openSettings') window.hudEditing = false;
    if (d.type === 'player') updatePlayer(d.fields);
    else if (d.type === 'escape') window.dispatchEvent(new KeyboardEvent('keydown',{key:'Escape',bubbles:true,cancelable:true}));
    else {
        if (d.type === 'toggleSpeedometer') driving = d.inVehicle;
        if (d.type === 'updateSpeedometer' && config.SPEEDUNIT === 'mph' && d.speed != null) d.speed = Math.round(d.speed * .621371);
        dispatch(d);
    }
});
import('./renderer.js');
