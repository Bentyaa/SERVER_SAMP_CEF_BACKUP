/**
 * M-Banking, Garasi, Ojek & GoPay, Airdrop, dan Kontak+ — iPhone 14 Pro Max Native iOS Style
 * Merender aplikasi native lewat engine bersama KotaPhoneP2C dengan skin iOS (0 innerHTML, 0 floating dock).
 */
(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  function isIosLight() {
    var st = NS.State ? NS.State.get() : null;
    return Boolean(st && st.device && st.device.theme === 'light');
  }

  function registerIosNativeApp(routeId, p2cKey, title) {
    NS.Router.register(routeId, {
      darkHomeIndicator: false,
      render: function (container) {
        if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.renderNativeApp === 'function') {
          global.KotaPhoneP2C.renderNativeApp(container, p2cKey, {
            theme: 'ios',
            title: title,
            getIsLight: isIosLight,
            onBack: function () { NS.Router.home(); }
          });
        }
      }
    });
  }

  NS.BankingActions = { applyTransferResult: function () {}, receiveDeposit: function () {} };

  registerIosNativeApp('banking', 'bank', 'M-Banking');
  registerIosNativeApp('garage', 'garage', 'Garasi');
  registerIosNativeApp('ride', 'ride', 'Ojek & GoPay');
  registerIosNativeApp('airdrop', 'airdrop', 'Airdrop');
  registerIosNativeApp('contacts_plus', 'contacts', 'Kontak+');

  if (global.KotaPhoneP2C && typeof global.KotaPhoneP2C.mountAirdropHost === 'function') {
    global.KotaPhoneP2C.mountAirdropHost('ios', isIosLight);
  }
})(window);
