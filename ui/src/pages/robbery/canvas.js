// Karma Developments Skillchecks, adapted to the server-owned CEF board. See LICENSE.
const palette = ["", "#FFC107", "#1E88E5", "#D81B60"];
const step = Math.PI / 6;

export function drawLock(canvas, board, level, angles) {
  const ctx = canvas.getContext("2d");
  ctx.clearRect(0, 0, 1000, 800);
  function arc(x, y, r, color, width, from = 0, to = Math.PI * 2) {
    ctx.beginPath();
    ctx.arc(x, y, r, from, to);
    if (width) {
      ctx.lineWidth = width;
      ctx.strokeStyle = color;
      ctx.stroke();
    } else {
      ctx.fillStyle = color;
      ctx.fill();
    }
  }
  for (let i = 0; i < 12; i++) {
    ctx.beginPath();
    ctx.moveTo(500, 400);
    ctx.lineTo(500 + 200 * Math.cos(i * step), 400 + 200 * Math.sin(i * step));
    ctx.strokeStyle = "gray";
    ctx.lineWidth = 2;
    ctx.stroke();
  }
  for (let ring = 0; ring < 3; ring++) {
    const radius = 45 + 60 * ring;
    arc(500, 400, radius, ring === level ? "yellow" : "white", 2);
    const color = id => ring < level ? "rgba(0,248,185,.55)" : palette[id];
    for (let i = 0; i < 12; i++) {
      const target = board[ring * 12 + i], orb = board[36 + ring * 12 + i];
      if (target) arc(500, 400, radius + 24, color(target), 5, (i - .5) * step, (i + .5) * step);
      const angle = (i + angles[ring]) * step;
      if (orb) arc(500 + radius * Math.cos(angle), 400 + radius * Math.sin(angle), 9, color(orb), 0);
    }
  }
}

export function untangle(canvas, board, submit) {
  const ctx = canvas.getContext("2d");
  const points = Array.from({length:6}, (_, i) => board.slice(i*2, i*2+2));
  const edges = Array.from({length:(board.length-12)/2}, (_, i) => board.slice(12+i*2, 14+i*2));
  const turn = ([x,y], [u,v], [a,b]) => (u-x)*(b-y) - (v-y)*(a-x);
  function draw() {
    ctx.clearRect(0, 0, 640, 640);
    for (const [i,j] of edges) {
      const a = points[i], b = points[j];
      const crossed = edges.some(([k,l]) => {
        if ([k,l].includes(i) || [k,l].includes(j)) return false;
        const c = points[k], d = points[l];
        return (turn(a,b,c)>0) !== (turn(a,b,d)>0) && (turn(c,d,a)>0) !== (turn(c,d,b)>0);
      }) || points.some((p,h) => h !== i && h !== j && !turn(a,b,p)
        && (p[0]-a[0])*(p[0]-b[0]) + (p[1]-a[1])*(p[1]-b[1]) <= 0);
      ctx.beginPath();
      ctx.moveTo(...a);
      ctx.lineTo(...b);
      ctx.lineWidth = crossed ? 5 : 1;
      ctx.strokeStyle = crossed ? "#ff2200" : "#00ff00";
      ctx.stroke();
    }
    for (const [x,y] of points) {
      const gradient = ctx.createRadialGradient(x-3,y-3,1,x,y,18);
      gradient.addColorStop(0,"#00ff00");
      gradient.addColorStop(1,"#00aa00");
      ctx.fillStyle = gradient;
      ctx.beginPath();
      ctx.arc(x,y,18,0,Math.PI*2);
      ctx.fill();
    }
  }
  let drag = -1;
  function position(e) {
    const rect = canvas.getBoundingClientRect();
    return [e.clientX - rect.left, e.clientY - rect.top].map(v =>
      Math.max(0, Math.min(640, Math.round(v * 640 / rect.width))));
  }
  canvas.onpointerdown = e => {
    const [x,y] = position(e);
    drag = points.findIndex(([u,v]) => Math.hypot(u-x,v-y) <= 18);
    if (drag >= 0) canvas.setPointerCapture(e.pointerId);
  };
  canvas.onpointermove = e => {
    if (drag < 0) return;
    points[drag] = position(e);
    draw();
  };
  canvas.onpointerup = e => {
    if (drag < 0) return;
    canvas.onpointermove(e);
    const [x,y] = points[drag];
    submit(drag * 1000000 + x * 1000 + y);
    drag = -1;
  };
  canvas.onpointercancel = () => { drag = -1; };
  draw();
}
