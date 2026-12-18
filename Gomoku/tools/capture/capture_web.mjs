// Web (WASM) UI screenshot tool. Two modes:
//   * plain  : headless screenshot of the page at a given window size (empty board)
//   * moves  : dispatch real canvas clicks to build a mid-game position, then snap
// Does NOT rely on page-internal function scope (page runs as a module): it uses
// CDP Input.dispatchMouseEvent at computed grid coordinates, like a real user.
//
// Requires Node 22+ (global WebSocket + fetch). No npm dependencies.
// Usage:
//   node tools/capture/capture_web.mjs --html release/Gomoku.web.html --out shots --size 930,720
//   node tools/capture/capture_web.mjs --html ... --out shots --size 1000,700 --name web_midgame --moves "6,7 6,6 5,6 5,5 7,5 7,7 5,7 7,7 7,5 7,6 6,7"
import fs from 'node:fs';
import path from 'node:path';
import { spawn } from 'node:child_process';

function parseArgs() {
  const a = process.argv.slice(2);
  const o = { html: '', out: '.', size: '930,720', name: 'web', moves: '', edge: '' };
  for (let i = 0; i < a.length; i++) {
    if (a[i] === '--html') o.html = a[++i];
    else if (a[i] === '--out') o.out = a[++i];
    else if (a[i] === '--size') o.size = a[++i];
    else if (a[i] === '--name') o.name = a[++i];
    else if (a[i] === '--moves') o.moves = a[++i];
    else if (a[i] === '--edge') o.edge = a[++i];
  }
  if (!o.html) { console.error('--html is required'); process.exit(2); }
  o.html = path.resolve(o.html);
  o.out = path.resolve(o.out);
  const [w, h] = o.size.split(/[x,]/).map(Number);
  o.w = w || 930; o.h = h || 720;
  return o;
}

const sleep = (ms) => new Promise(r => setTimeout(r, ms));
const EDGE_CANDIDATES = [
  'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',
  'C:/Program Files/Google/Chrome/Application/chrome.exe',
];
function findEdge(given) {
  if (given && fs.existsSync(given)) return given;
  for (const p of EDGE_CANDIDATES) if (fs.existsSync(p)) return p;
  throw new Error('找不到 Edge/Chrome，请用 --edge 指定路径');
}

async function withCdp(opt, fn) {
  const edge = findEdge(opt.edge);
  const port = 9333 + Math.floor(Math.random() * 500);
  const userDir = path.join(process.env.TEMP || '/tmp', 'gomoku_shot_' + port);
  const proc = spawn(edge, [
    '--headless=new', '--disable-gpu', '--no-sandbox', '--hide-scrollbars',
    '--force-device-scale-factor=1', `--window-size=${opt.w},${opt.h}`,
    `--remote-debugging-port=${port}`, `--user-data-dir=${userDir}`,
    'about:blank',
  ], { stdio: 'ignore' });
  try {
    let ver = null;
    for (let i = 0; i < 50; i++) {
      try {
        const r = await fetch(`http://127.0.0.1:${port}/json/version`);
        if (r.ok) { ver = await r.json(); break; }
      } catch (_) {}
      await sleep(100);
    }
    if (!ver) throw new Error('CDP 端口未就绪');
    // open the page in a fresh tab
    const newTab = await fetch(
      `http://127.0.0.1:${port}/json/new?${encodeURIComponent('file:///' + opt.html.replace(/\\/g, '/'))}`,
      { method: 'PUT' });
    const tab = await newTab.json();
    const ws = new WebSocket(tab.webSocketDebuggerUrl);
    await new Promise((res, rej) => { ws.onopen = res; ws.onerror = rej; });
    let seq = 0;
    const pending = new Map();
    ws.onmessage = (ev) => {
      const m = JSON.parse(ev.data);
      if (m.id && pending.has(m.id)) { pending.get(m.id)(m); pending.delete(m.id); }
    };
    const send = (method, params = {}) => new Promise((res) => {
      const id = ++seq;
      pending.set(id, res);
      ws.send(JSON.stringify({ id, method, params }));
    });
    await send('Page.enable');
    await sleep(1800); // let WASM boot + first render

    const result = await fn(send);
    ws.close();
    return result;
  } finally {
    proc.kill();
    await sleep(200);
    fs.rmSync(userDir, { recursive: true, force: true });
  }
}

async function evaluate(send, expression) {
  const r = await send('Runtime.evaluate', { expression, returnByValue: true });
  return r.result?.result?.value;
}

(async () => {
  const opt = parseArgs();
  fs.mkdirSync(opt.out, { recursive: true });
  const outFile = path.join(opt.out, opt.name + '.png');

  const shot = await withCdp(opt, async (send) => {
    if (opt.moves) {
      // measure canvas box (DOM API is always global)
      const g = await evaluate(send, `(()=>{const c=document.querySelector('canvas');const r=c.getBoundingClientRect();return {x:r.x,y:r.y,w:r.width,h:r.height,cssW:c.width,cssH:c.height};})()`);
      if (!g) throw new Error('找不到 canvas');
      // read layout constants if reachable, else use known defaults (15-road, 602 logical)
      const k = await evaluate(send, `(()=>{try{return {OFFSET,CELL,LOGICAL,SIZE};}catch(e){return {};}})()`) || {};
      const OFFSET = k.OFFSET ?? 35, CELL = k.CELL ?? 38, LOGICAL = k.LOGICAL ?? 602;
      const pairs = opt.moves.trim().split(/\s+/).map(s => s.split(',').map(Number));
      for (const [x, y] of pairs) {
        const cx = g.x + (OFFSET + x * CELL) / LOGICAL * g.w;
        const cy = g.y + (OFFSET + y * CELL) / LOGICAL * g.h;
        await send('Input.dispatchMouseEvent', { type: 'mousePressed', x: cx, y: cy, button: 'left', clickCount: 1 });
        await send('Input.dispatchMouseEvent', { type: 'mouseReleased', x: cx, y: cy, button: 'left', clickCount: 1 });
        await sleep(50);
      }
      await sleep(300);
    }
    const r = await send('Page.captureScreenshot', { format: 'png', captureBeyondViewport: false });
    return r.result?.data;
  });

  fs.writeFileSync(outFile, Buffer.from(shot, 'base64'));
  console.log(`saved ${outFile} (${opt.w}x${opt.h}, moves=${opt.moves ? 'yes' : 'no'})`);
})().catch(e => { console.error('ERR', e.stack || e.message); process.exit(1); });
