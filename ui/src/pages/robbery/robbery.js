// Vanilla CEF port of Karma Developments Skillchecks. See LICENSE.
import { emitCef, isCefRuntime, onCef } from "../../bridge/cef-bridge.js";
import { drawLock, untangle } from "./canvas.js";
import words from "./words.js";

const names = ["Alphabet", "direction", "words", "lockpicking", "untangle", "same", "flood", "flip"];
const letters = "qwerasd";
const game = document.querySelector("#game");
const bar = document.querySelector("footer div");
const angles = [0, 0, 0];
const queue = [];
let state, deadline, pending, finished, rotating, timer;
const button = (label, value, css = "") => '<button class="'+css+'" data-value="'+value+'">'+label+'</button>';
const row = (...items) => '<div class="row">'+items.join("")+'</div>';

function sound(win = false) {
  const file = state.mode === 1 ? (win ? "./assets/finish.wav" : "./assets/success.wav") : (win ? "./assets/finish1.wav" : "./assets/string.mp3");
  const audio = new Audio(file);
  audio.volume = win ? .1 : .05;
  audio.play().catch(() => {});
}

function submit(action) {
  if (finished || !state || rotating || performance.now() >= deadline) return;
  if (pending) {
    if (state.mode === 0 && queue.length < 15) queue.push(action);
    return;
  }
  pending = true;
  emitCef("robbery:input", state.attempt, state.revision, action);
}

function rotate(direction) {
  if (pending || rotating || finished) return;
  rotating = true;
  const level = state.round, start = performance.now(), initial = angles[level];
  function frame(now) {
    const t = Math.min(1, Math.max(0, (now - start) / 200));
    angles[level] = initial + t * direction;
    drawLock(game.querySelector("canvas"), state.board, level, angles);
    if (t < 1) requestAnimationFrame(frame);
    else rotating = false;
  }
  requestAnimationFrame(frame);
}

function lock(action) {
  if (action) rotate(action);
  else submit((angles[state.round] % 12 + 12) % 12);
}

function render() {
  const {mode, board, prompt, round, moves} = state;
  let html;
  if (mode === 0) {
    html = '<div class="pad"><div class="keys shade">' + board.map((id,i) =>
      '<div class="key center '+(i < round ? "ok" : "")+'">'+letters[id]+'</div>').join("")+'</div></div>';
  } else if (mode === 1) {
    const shift = () => round ? Math.floor(Math.random()*11)-5 : 0;
    html = '<div class="ocean"><div class="sea center"><div class="fish" style="grid-template-columns:repeat('+prompt+',1fr);transform:translate('+shift()+'rem,'+shift()+'rem)">' +
      board.slice(0,prompt*prompt).map(id => '<img src="'+(id === 2 ? "./assets/empty.png" : "./assets/fish.png")+'" style="transform:scaleX('+(id ? 1 : -1)+')">').join("") +
      '</div></div><div class="arrows">'+button("‹",0)+button("›",1)+'</div>'+(round+1)+' / 2</div>';
  } else if (mode === 2) {
    html = '<div class="narrow pad">'+round+'/5<div class="word center shade"></div>'+
      row(button("Seen",1),button("New",0,"green"))+'</div>';
  } else if (mode === 3) {
    html = '<div class="narrow pad"><div class="lock center shade"><canvas width="1000" height="800"></canvas></div>'+
      row(button("Rotate Left",1),button("Rotate Right",-1))+row(button("Unlock",0,"green"))+'</div>';
  } else if (mode === 4) {
    html = '<canvas class="net" width="640" height="640"></canvas>';
  } else {
    const colors = mode === 7 ? ["./assets/square-green.png","./assets/square-orange.png"] : mode === 5 ? ["","./assets/square-red.png","./assets/square-green.png","./assets/square-blue.png"] :
      ["","./assets/square-red.png","./assets/square-green.png","./assets/square-orange.png","./assets/square-yellow.png","./assets/square-purple.png","./assets/square-blue.png"];
    html = '<div class="pad grid '+names[mode]+'">'+board.map((id,i) => colors[id] ?
      '<button data-value="'+i+'" style="background-image:url('+colors[id]+')"></button>' : '<div></div>').join("")+'</div>';
    if (mode === 6) html = '<div class="pad">'+html.replace("pad grid","grid")+'<div class="counter">'+moves+'/'+prompt+'</div></div>';
  }
  game.innerHTML = html;
  if (mode === 2) game.querySelector(".word").textContent = words[prompt];
  if (mode === 3) drawLock(game.querySelector("canvas"), board, round, angles);
  if (mode === 4) untangle(game.querySelector("canvas"), board, submit);
}

game.onmousedown = e => {
  if (state?.mode >= 5 && e.target.matches("button")) submit(Number(e.target.dataset.value));
};
game.onclick = e => {
  if (!e.target.matches("button") || state.mode >= 5) return;
  const action = Number(e.target.dataset.value);
  if (state.mode === 3) lock(action);
  else submit(action);
};
window.onwheel = e => {
  if (state?.mode === 3 && e.deltaY) rotate(Math.sign(e.deltaY));
};
document.onkeydown = e => {
  if (!state) return;
  e.preventDefault();
  if (e.key === "Escape") return emitCef("robbery:close", state.attempt);
  if (state.mode === 0) submit(letters.indexOf(e.key));
  if (state.mode === 1 && ["ArrowLeft","ArrowRight"].includes(e.key)) submit(Number(e.key === "ArrowRight"));
  if (state.mode === 3) {
    if (["KeyD","ArrowRight"].includes(e.code)) rotate(1);
    if (["KeyA","ArrowLeft"].includes(e.code)) rotate(-1);
    if (e.code === "Space") lock(0);
  }
};

onCef("robbery:state", payload => {
  const next = JSON.parse(payload);
  const first = state?.attempt !== next.attempt;
  if (!first && next.revision <= state.revision) return;
  state = next;
  if (first) {
    finished = false;
    angles.fill(0);
    queue.length = 0;
    document.querySelector("main").hidden = false;
    document.querySelector("strong").textContent = names[state.mode];
    document.querySelector("small").textContent = "This is the " + names[state.mode].toLowerCase();
  } else sound(state.mode === 3);
  pending = false;
  deadline = performance.now() + state.ms;
  cancelAnimationFrame(timer);
  function tick() {
    const left = Math.max(0, deadline - performance.now());
    bar.style.width = left / (state.mode === 0 ? 100 : 300) + "%";
    if (left) timer = requestAnimationFrame(tick);
  }
  tick();
  render();
  if (queue.length) submit(queue.shift());
});

onCef("robbery:result", value => {
  finished = true;
  const ok = Number(value) === 1;
  if (ok) sound(true);
  if (state.mode === 0) {
    game.querySelectorAll(".key")[state.round].classList.add(ok ? "ok" : "fail");
    const result = document.createElement("div");
    result.className = ok ? "result ok" : "result";
    result.textContent = ok ? "Success!" : "Failed!";
    game.firstElementChild.append(result);
  }
});
if (isCefRuntime()) emitCef("robbery:ready");
