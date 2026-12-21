function formatNow() {
  return new Date().toISOString();
}

export const logger = {
  info(scope, msg, extra) {
    if (extra !== undefined) {
      console.log(`[${formatNow()}] [INFO] [${scope}] ${msg}`, extra);
    } else {
      console.log(`[${formatNow()}] [INFO] [${scope}] ${msg}`);
    }
  },
  warn(scope, msg, extra) {
    if (extra !== undefined) {
      console.warn(`[${formatNow()}] [WARN] [${scope}] ${msg}`, extra);
    } else {
      console.warn(`[${formatNow()}] [WARN] [${scope}] ${msg}`);
    }
  },
  error(scope, msg, err) {
    if (err !== undefined) {
      console.error(`[${formatNow()}] [ERROR] [${scope}] ${msg}`, err?.message || err);
    } else {
      console.error(`[${formatNow()}] [ERROR] [${scope}] ${msg}`);
    }
  },
};
