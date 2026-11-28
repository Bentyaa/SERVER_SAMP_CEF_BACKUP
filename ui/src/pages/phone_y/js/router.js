/**
 * Smartphone App Router & Registry
 * Manages launching apps, passing route params, recent apps stack, and home return.
 */
(function (global) {
    'use strict';

    const registry = new Map();

    function registerApp(appDef) {
        registry.set(appDef.id, appDef);
    }

    function getApp(appId) {
        return registry.get(appId) || null;
    }

    function getAllApps() {
        return Array.from(registry.values());
    }

    function openApp(appId, params) {
        const appDef = registry.get(appId);
        if (!appDef) {
            console.warn('[Router] Unknown app:', appId);
            return false;
        }
        const st = global.SDPhoneState.get();
        const recent = [appId].concat(st.recentApps.filter(function (id) { return id !== appId; })).slice(0, 6);

        global.SDPhoneState.set({
            locked: false,
            activeApp: appId,
            activeRouteParams: params || null,
            controlCenterOpen: false,
            notifCenterOpen: false,
            appSwitcherOpen: false,
            islandExpanded: false,
            recentApps: recent
        }, 'route');
        return true;
    }

    function goHome() {
        const st = global.SDPhoneState.get();
        if (st.controlCenterOpen || st.notifCenterOpen || st.appSwitcherOpen) {
            global.SDPhoneState.set({
                controlCenterOpen: false,
                notifCenterOpen: false,
                appSwitcherOpen: false,
                islandExpanded: false
            }, 'overlay');
            return;
        }
        if (st.activeApp) {
            global.SDPhoneState.set({
                activeApp: null,
                activeRouteParams: null,
                islandExpanded: false
            }, 'route');
        }
    }

    function closeRecentApp(appId) {
        const st = global.SDPhoneState.get();
        const recent = st.recentApps.filter(function (id) { return id !== appId; });
        const patch = { recentApps: recent };
        if (st.activeApp === appId) {
            patch.activeApp = null;
            patch.activeRouteParams = null;
        }
        global.SDPhoneState.set(patch, 'route');
    }

    global.SDPhoneRouter = {
        registerApp: registerApp,
        getApp: getApp,
        getAllApps: getAllApps,
        openApp: openApp,
        goHome: goHome,
        closeRecentApp: closeRecentApp
    };
})(window);
