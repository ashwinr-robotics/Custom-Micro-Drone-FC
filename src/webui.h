#pragma once

const char WEBUI_HTML[] PROGMEM = R"rawhtml(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover">
<title>Micro LiDAR Drone</title>
<style>
  :root { --bg: #0a0e1a; --card: #111827; --accent: #00d4ff; --warn: #ff4444; --ok: #00ff88; --muted: #4a5568; --text: #e2e8f0; }
  * { box-sizing: border-box; margin: 0; padding: 0; touch-action: none; user-select: none; -webkit-user-select: none; }
  body { background: var(--bg); color: var(--text); font-family: 'Courier New', monospace; height: 100dvh; display: flex; flex-direction: column; overflow: hidden; }
  header { display: flex; align-items: center; justify-content: space-between; padding: 8px 16px; background: var(--card); border-bottom: 1px solid #1e293b; flex-shrink: 0; }
  header h1 { font-size: 14px; letter-spacing: 3px; color: var(--accent); text-transform: uppercase; }
  #status-dot { width: 10px; height: 10px; border-radius: 50%; background: var(--warn); box-shadow: 0 0 8px var(--warn); transition: all 0.3s; }
  #status-dot.connected { background: var(--ok); box-shadow: 0 0 8px var(--ok); }
  #telemetry { display: flex; justify-content: space-around; padding: 6px 8px; background: #0d131f; border-bottom: 1px solid #1e293b; font-size: 11px; flex-shrink: 0; }
  .telem-item { text-align: center; width: 20%; }
  .telem-label { color: var(--muted); font-size: 9px; letter-spacing: 1px; text-transform: uppercase; }
  .telem-val { color: var(--accent); font-size: 13px; font-weight: bold; }
  #joystick-area { flex: 1; display: flex; align-items: center; justify-content: space-around; padding: 10px; }
  .joystick-container { display: flex; flex-direction: column; align-items: center; gap: 10px; }
  .joystick-label { font-size: 10px; color: var(--muted); letter-spacing: 2px; text-transform: uppercase; }
  .joystick-base { width: 160px; height: 160px; border-radius: 50%; background: radial-gradient(circle at center, #1a2035 0%, #0d1320 100%); border: 2px solid #1e3a5f; position: relative; box-shadow: 0 0 20px rgba(0, 212, 255, 0.08), inset 0 0 30px rgba(0,0,0,0.5); touch-action: none; }
  .joystick-base::before { content: ''; position: absolute; inset: 20px; border-radius: 50%; border: 1px dashed #1e3a5f; pointer-events: none; }
  .joystick-thumb { width: 56px; height: 56px; border-radius: 50%; background: radial-gradient(circle at 35% 35%, #00d4ff, #0066aa); position: absolute; top: 50%; left: 50%; transform: translate(-50%, -50%); box-shadow: 0 0 15px rgba(0, 212, 255, 0.6); pointer-events: none; transition: box-shadow 0.1s, background 0.1s; will-change: transform; }
  .joystick-thumb.active { box-shadow: 0 0 25px rgba(0, 212, 255, 1); background: radial-gradient(circle at 35% 35%, #fff, #00d4ff); }
  #kill-btn { position: fixed; bottom: 20px; left: 50%; transform: translateX(-50%); background: var(--warn); color: #fff; border: none; border-radius: 8px; padding: 12px 36px; font-size: 14px; letter-spacing: 3px; font-weight: bold; cursor: pointer; z-index: 100; }
  #kill-btn:active { filter: brightness(1.3); transform: translateX(-50%) scale(0.95); }
  #lidar-warn { display: none; background: rgba(255,68,68,0.15); border: 1px solid var(--warn); color: var(--warn); text-align: center; padding: 6px; font-size: 11px; letter-spacing: 2px; flex-shrink: 0; font-weight: bold; }
  #lidar-warn.visible { display: block; }
</style>
</head>
<body>
<header>
  <h1>&#9670; Micro LiDAR</h1>
  <div style="display:flex;align-items:center;gap:8px;font-size:10px;color:var(--muted);"><span id="status-text">DISCONNECTED</span><div id="status-dot"></div></div>
</header>
<div id="telemetry">
  <div class="telem-item"><div class="telem-label">Roll</div><div class="telem-val" id="t-roll">0.0°</div></div>
  <div class="telem-item"><div class="telem-label">Pitch</div><div class="telem-val" id="t-pitch">0.0°</div></div>
  <div class="telem-item"><div class="telem-label">Alt</div><div class="telem-val" id="t-alt">0.0m</div></div>
  <div class="telem-item"><div class="telem-label">LiDAR</div><div class="telem-val" id="t-lidar">---cm</div></div>
  <div class="telem-item"><div class="telem-label">Throttle</div><div class="telem-val" id="t-thr">0%</div></div>
</div>
<div id="lidar-warn">&#9888; OBSTACLE DETECTED</div>
<div id="joystick-area">
  <div class="joystick-container"><div class="joystick-label">Throttle / Yaw</div><div class="joystick-base" id="js-left"><div class="joystick-thumb" id="thumb-left"></div></div></div>
  <div class="joystick-container"><div class="joystick-label">Pitch / Roll</div><div class="joystick-base" id="js-right"><div class="joystick-thumb" id="thumb-right"></div></div></div>
</div>
<button id="kill-btn" onclick="emergencyKill()">&#9632; KILL</button>

<script>
let ws = null; let sendInterval = null;
const WS_URL = 'ws://192.168.4.1/ws';
const cmd = { throttle: 0, yaw: 0, pitch: 0, roll: 0, kill: false };

function connect() {
  ws = new WebSocket(WS_URL);
  ws.onopen = () => { document.getElementById('status-dot').classList.add('connected'); document.getElementById('status-text').textContent = 'LINKED'; sendInterval = setInterval(sendCmd, 50); };
  ws.onclose = () => { document.getElementById('status-dot').classList.remove('connected'); document.getElementById('status-text').textContent = 'DISCONNECTED'; clearInterval(sendInterval); setTimeout(connect, 1000); };
  ws.onerror = () => ws.close();
  ws.onmessage = (e) => {
    try {
      const d = JSON.parse(e.data);
      document.getElementById('t-roll').textContent  = d.roll.toFixed(1)  + '°'; document.getElementById('t-pitch').textContent = d.pitch.toFixed(1) + '°';
      document.getElementById('t-alt').textContent   = d.alt.toFixed(2)   + 'm'; document.getElementById('t-lidar').textContent = d.lidar + 'cm';
      document.getElementById('t-thr').textContent   = cmd.throttle + '%';
      const warn = document.getElementById('lidar-warn');
      if (d.lidar < 50 && d.lidar > 0) warn.classList.add('visible'); else warn.classList.remove('visible');
    } catch(err) {}
  };
}

function sendCmd() { if (ws && ws.readyState === WebSocket.OPEN) { ws.send(`${cmd.throttle},${cmd.yaw},${cmd.pitch},${cmd.roll},${cmd.kill ? 1 : 0}`); } }
function emergencyKill() { cmd.kill = true; sendCmd(); setTimeout(() => { cmd.kill = false; }, 100); }
connect();

class Joystick {
  constructor(baseId, thumbId, onUpdate) {
    this.base = document.getElementById(baseId); this.thumb = document.getElementById(thumbId); this.onUpdate = onUpdate;
    this.activePointerId = null; this.maxRadius = this.base.clientWidth / 2.5;
    this.base.addEventListener('pointerdown', this.handleDown.bind(this)); this.base.addEventListener('pointermove', this.handleMove.bind(this));
    this.base.addEventListener('pointerup', this.handleUp.bind(this)); this.base.addEventListener('pointercancel', this.handleUp.bind(this));
  }
  handleDown(e) { if (this.activePointerId !== null) return; this.activePointerId = e.pointerId; this.base.setPointerCapture(e.pointerId); this.thumb.classList.add('active'); this.updatePosition(e); }
  handleMove(e) { if (this.activePointerId !== e.pointerId) return; this.updatePosition(e); }
  handleUp(e) { if (this.activePointerId !== e.pointerId) return; this.activePointerId = null; this.base.releasePointerCapture(e.pointerId); this.thumb.classList.remove('active'); this.thumb.style.transform = `translate(-50%, -50%)`; this.onUpdate(0, 0); }
  updatePosition(e) {
    const rect = this.base.getBoundingClientRect(); const cx = rect.left + rect.width / 2; const cy = rect.top + rect.height / 2;
    let dx = e.clientX - cx; let dy = e.clientY - cy;
    const dist = Math.sqrt(dx * dx + dy * dy);
    if (dist > this.maxRadius) { dx = (dx / dist) * this.maxRadius; dy = (dy / dist) * this.maxRadius; }
    this.thumb.style.transform = `translate(calc(-50% + ${dx}px), calc(-50% + ${dy}px))`;
    this.onUpdate(Math.round((dx / this.maxRadius) * 100), Math.round((dy / this.maxRadius) * 100));
  }
}
new Joystick('js-left', 'thumb-left', (x, y) => { cmd.yaw = x; cmd.throttle = Math.max(0, Math.min(100, -y)); });
new Joystick('js-right', 'thumb-right', (x, y) => { cmd.roll = x; cmd.pitch = -y; });
</script>
</body>
</html>
)rawhtml";