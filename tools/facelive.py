#!/usr/bin/env python3
"""The Echo Show face, live in a browser: runs build/facelive (make build/facelive) and serves http://127.0.0.1:8765.
   Fonts: argv[1], else build/fonts, else the firmware's (firmware/<model>/rootfs/system/fonts)."""
import glob, http.server, os, subprocess, sys, threading, urllib.parse

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 960, 470

def _fonts():
    if len(sys.argv) > 1:
        return sys.argv[1]
    cands = [os.path.join(ROOT, "build", "fonts")] + sorted(glob.glob(os.path.join(ROOT, "firmware", "*", "rootfs", "system", "fonts")))
    for d in cands:
        if os.path.exists(os.path.join(d, "Roboto-Regular.ttf")):
            return d
    raise SystemExit("facelive: no Roboto fonts; pass a font dir (Roboto-Regular.ttf, Roboto-Bold.ttf)")

proc = subprocess.Popen([os.path.join(ROOT, "build", "facelive"), _fonts()],
                        stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
lock = threading.Lock()

def send(line):
    with lock:
        proc.stdin.write((line + "\n").encode())

def frame():
    with lock:
        proc.stdin.write(b"f\n")
        buf = bytearray()
        while len(buf) < W * H * 4:
            chunk = proc.stdout.read(W * H * 4 - len(buf))
            if not chunk:
                raise SystemExit("facelive stopped")
            buf += chunk
        return bytes(buf)

PAGE = """<!doctype html><html><head><meta charset=utf-8><title>Echo Show face, live</title>
<style>
 body{background:#15171b;color:#ddd;font:15px system-ui,sans-serif;margin:20px}
 canvas{width:960px;height:470px;border-radius:18px;border:10px solid #2a2d33;touch-action:none;cursor:pointer;display:block}
 .row{margin:12px 0}.row b{display:inline-block;width:90px;color:#9aa1ab}
 button{background:#2a2d33;color:#eee;border:0;border-radius:8px;padding:7px 11px;margin:3px;cursor:pointer;font-size:14px}
 button:hover{background:#3a3e46} p{color:#9aa1ab;max-width:980px}
</style></head><body>
<canvas id=c width=960 height=470></canvas>
<p>Use the mouse as a finger. <b>Tap an eye</b>: wink. <b>Hold an eye</b>: heart eyes. <b>Rub back and forth</b> over the face: tickles.
<b>Tap the nose</b> (between and below the eyes): boop, cross-eyed; every third boop it sneezes. <b>Tap above the eyes</b>: hello, then a
20-second catch game (tap what falls). <b>Drag the treat</b> (bottom left) to the mouth: it eats it. <b>Drag</b> anywhere: the eyes follow.
<b>Tap the mouth</b>: a princess walks by (only then). <b>Tap 4 times fast</b>: giggles; <b>9 times</b>: dizzy, for as long as you keep tapping. At night it sleeps and snores; a tap wakes it for a moment.</p>
<div class=row><b>Day</b>
 <button data-c="at 0">Today</button>
 <button data-c="at 2026 9 15 14 0">Ordinary day</button>
 <button data-c="at 2026 9 15 22 0">Night (asleep)</button>
 <button data-c="at 2026 9 15 14 0|d 480 329|u 480 329">Princesses (tap mouth)</button>
 <button data-c="at 2027 1 1 12 0">New Year</button>
 <button data-c="at 2027 1 6 12 0">Epiphany</button>
 <button data-c="at 2027 2 14 12 0">Valentine's</button>
 <button data-c="at 2027 3 17 12 0">St. Patrick's</button>
 <button data-c="at 2027 3 21 12 0">Palm Sunday</button>
 <button data-c="at 2027 3 28 9 0">Easter</button>
 <button data-c="at 2027 5 16 12 0">Pentecost</button>
 <button data-c="at 2027 7 4 12 0">Fourth of July</button>
 <button data-c="at 2026 10 31 12 0">Halloween</button>
 <button data-c="at 2026 11 26 12 0">Thanksgiving</button>
</div>
<div class=row><b>Advent</b>
 <button data-c="at 2026 11 29 14 0">Wk 1: the angel</button>
 <button data-c="at 2026 12 10 14 0">Wk 2: road to Bethlehem</button>
 <button data-c="at 2026 12 16 14 0">Wk 3: Bethlehem</button>
 <button data-c="at 2026 12 20 14 0">Wk 4: shepherds</button>
 <button data-c="at 2026 12 24 14 0">Christmas Eve: the star</button>
 <button data-c="at 2026 12 24 22 0">Christmas Eve night</button>
 <button data-c="at 2026 12 25 10 0">Christmas: the manger</button>
 <button data-c="at 2026 12 25 22 0">Christmas night</button>
</div>
<div class=row><b>Alexa</b>
 <button data-c="p+ active-start 0|lv 60">Listening</button>
 <button data-c="p- active-start|p+ active-thinking 0">Thinking</button>
 <button data-c="p- active-thinking|p+ active-talking 0|lv 70">Talking</button>
 <button data-c="p- active-start|p- active-thinking|p- active-talking|p+ active-end 0|lv 0">Done</button>
 <button data-c="mute 1">Mic off</button><button data-c="mute 0">Mic on</button>
 <button data-c="dnd 1">Do not disturb</button><button data-c="dnd 0">DND off</button>
</div>
<script>
const c=document.getElementById('c'),g=c.getContext('2d'),img=g.createImageData(960,470);
function post(u){return fetch(u,{method:'POST'})}
document.querySelectorAll('button[data-c]').forEach(b=>b.onclick=async()=>{for(const l of b.dataset.c.split('|'))await post('/cmd?l='+encodeURIComponent(l))});
function pos(e){const r=c.getBoundingClientRect();return[Math.round((e.clientX-r.left)*960/r.width),Math.round((e.clientY-r.top)*470/r.height)]}
let down=false;
c.onpointerdown=e=>{down=true;c.setPointerCapture(e.pointerId);const[x,y]=pos(e);post(`/t?e=d&x=${x}&y=${y}`)};
c.onpointermove=e=>{if(!down)return;const[x,y]=pos(e);post(`/t?e=m&x=${x}&y=${y}`)};
c.onpointerup=c.onpointercancel=e=>{if(!down)return;down=false;const[x,y]=pos(e);post(`/t?e=u&x=${x}&y=${y}`)};
async function loop(){try{const r=await fetch('/frame');img.data.set(new Uint8Array(await r.arrayBuffer()));g.putImageData(img,0,0)}catch(e){}setTimeout(loop,30)}
loop();
</script></body></html>"""

class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass
    def reply(self, body, ctype):
        self.send_response(200)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        try:
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass        # the browser gave up on this frame (a reload, a closed tab)
    def do_GET(self):
        if self.path == "/":
            self.reply(PAGE.encode(), "text/html; charset=utf-8")
        elif self.path == "/frame":
            self.reply(frame(), "application/octet-stream")
        else:
            self.send_error(404)
    def do_POST(self):
        u = urllib.parse.urlparse(self.path)
        q = {k: v[0] for k, v in urllib.parse.parse_qs(u.query).items()}
        if u.path == "/t" and q.get("e") in ("d", "m", "u"):
            send(f"{q['e']} {int(q['x'])} {int(q['y'])}")
        elif u.path == "/cmd" and "l" in q and "\n" not in q["l"]:
            send(q["l"])
        else:
            self.send_error(400)
            return
        self.reply(b"ok", "text/plain")

srv = http.server.ThreadingHTTPServer(("127.0.0.1", 8765), Handler)
print("Echo Show face, live: open http://127.0.0.1:8765  (Ctrl-C to stop)")
try:
    srv.serve_forever()
except KeyboardInterrupt:
    pass
finally:
    proc.kill()
