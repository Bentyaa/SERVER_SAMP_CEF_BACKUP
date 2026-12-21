import { fork } from 'node:child_process';

// Keep one Gateway client running in this tmux session. Never restart on an intentional stop.
let worker;
let timer;
let stopping = false;
let delay = 5000;

function start() {
  const started = Date.now();
  worker = fork(new URL('./gateway.js', import.meta.url), [], {
    stdio: ['ignore', 'inherit', 'inherit', 'ipc'],
  });
  worker.on('error', () => console.error('EVOSTATE worker error'));
  worker.once('close', () => {
    worker = undefined;
    if (stopping) return;
    if (Date.now() - started > 300000) delay = 5000;
    console.error('EVOSTATE worker retry in', delay, 'ms');
    timer = setTimeout(start, delay);
    delay = Math.min(300000, delay * 2);
  });
}

for (const signal of ['SIGINT', 'SIGTERM', 'SIGHUP']) {
  process.on(signal, () => {
    stopping = true;
    clearTimeout(timer);
    worker?.kill('SIGTERM');
  });
}
start();
