(function (global) {
  'use strict';

  var NS = (global.SAMPPhone = global.SAMPPhone || {});

  function escapeHtml(str) {
    if (str === null || str === undefined) return '';
    return String(str)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#39;');
  }

  function formatCurrency(amount) {
    var num = Number(amount) || 0;
    var sign = num < 0 ? '-' : '';
    var abs = Math.abs(Math.round(num));
    return sign + '$' + abs.toString().replace(/\B(?=(\d{3})+(?!\d))/g, ',');
  }

  function formatSignedCurrency(amount) {
    var num = Number(amount) || 0;
    if (num > 0) return '+' + formatCurrency(num);
    return formatCurrency(num);
  }

  function formatDuration(totalSeconds) {
    var sec = Math.max(0, Math.floor(Number(totalSeconds) || 0));
    var m = Math.floor(sec / 60);
    var s = sec % 60;
    return m + ':' + (s < 10 ? '0' : '') + s;
  }

  function formatClock(date) {
    var d = date || new Date();
    var hh = d.getHours();
    var mm = d.getMinutes();
    return (hh < 10 ? '0' : '') + hh + ':' + (mm < 10 ? '0' : '') + mm;
  }

  function formatLockDate(date) {
    var d = date || new Date();
    var days = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
    return days[d.getDay()] + ' ' + d.getDate();
  }

  function linkify(text) {
    var safe = escapeHtml(text);
    return safe
      .replace(/(https?:\/\/[^\s<]+)/g, '<a href="$1" target="_blank" rel="noopener noreferrer">$1</a>')
      .replace(/\n/g, '<br>');
  }

  function uid(prefix) {
    return (prefix || 'id') + '-' + Date.now().toString(36) + '-' + Math.random().toString(36).slice(2, 6);
  }

  function initials(name) {
    var parts = String(name || '?').trim().split(/\s+/);
    return parts.slice(0, 2).map(function (p) { return p.charAt(0).toUpperCase(); }).join('');
  }

  NS.Format = {
    escapeHtml: escapeHtml,
    formatCurrency: formatCurrency,
    formatSignedCurrency: formatSignedCurrency,
    formatDuration: formatDuration,
    formatClock: formatClock,
    formatLockDate: formatLockDate,
    linkify: linkify,
    uid: uid,
    initials: initials
  };
})(window);
