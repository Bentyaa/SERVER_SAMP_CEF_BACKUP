/* ==========================================================================
   Sky Series Native Apps: M-Banking, Garasi, Ojek & GoPay, Airdrop, Kontak+
   Merender aplikasi 100% menyatu dengan SkyOS (Dark & Light) via KotaPhoneP2C.
   ========================================================================== */
(function (global) {
  'use strict';

  var Sky = (global.SkyPhone = global.SkyPhone || {});

  function isSkyLight() {
    var s = Sky.State ? Sky.State.get() : null;
    return Boolean(s && s.settings && s.settings.theme === 'light');
  }

  function registerSkyNativeApp(appId, p2cKey, title, accent) {
    Sky.Router.register(appId, {
      title: title,
      accent: accent,
      render: function (container) {
        if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.renderNativeApp === 'function') {
          global.KotaPhoneP2C.renderNativeApp(container, p2cKey, {
            theme: 'sky',
            title: title,
            getIsLight: isSkyLight,
            onBack: function () { Sky.Router.goHome(); }
          });
        }
      },
      onDestroy: function () {
        if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.unmountNativeApp === 'function') {
          global.KotaPhoneP2C.unmountNativeApp();
        }
      }
    });
  }

  registerSkyNativeApp('banking', 'bank', 'M-Banking', '#64d2ff');
  registerSkyNativeApp('garage', 'garage', 'Garasi', '#5e5ce6');
  registerSkyNativeApp('ride', 'ride', 'Ojek & GoPay', '#30d158');
  registerSkyNativeApp('airdrop', 'airdrop', 'Airdrop', '#38bdf8');
  registerSkyNativeApp('contacts_plus', 'contacts', 'Kontak+', '#6366f1');

  if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.mountAirdropHost === 'function') {
    global.KotaPhoneP2C.mountAirdropHost('sky', isSkyLight);
  }
})(window);
