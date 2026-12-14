#!/usr/bin/env python3
"""The Echo Show face, live in a browser: runs build/facelive (make build/facelive) and serves http://127.0.0.1:8765.
   Fonts: argv[1], else build/fonts, else the firmware's (firmware/<model>/rootfs/system/fonts), then Nix's Roboto."""
import glob, http.server, os, subprocess, sys, threading, urllib.parse

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 960, 470

def _fonts():
    if len(sys.argv) > 1:
        cands = [sys.argv[1]]
    else:
        cands = [os.path.join(ROOT, "build", "fonts")]
        cands += sorted(glob.glob(os.path.join(ROOT, "firmware", "*", "rootfs", "system", "fonts")))
        cands += [os.path.join(p, "share/fonts/truetype") for p in os.environ.get("buildInputs", "").split()]
        cands += sorted(glob.glob("/nix/store/*-roboto-*/share/fonts/truetype"))
    for d in cands:
        if all(os.path.isfile(os.path.join(d, f"Roboto-{weight}.ttf")) for weight in ("Regular", "Bold")):
            return d
    where = f" in {sys.argv[1]}" if len(sys.argv) > 1 else ""
    raise SystemExit(f"facelive: need Roboto-Regular.ttf and Roboto-Bold.ttf{where}; pass a font directory or add roboto to nix-shell")

proc = subprocess.Popen([os.path.join(ROOT, "build", "facelive"), _fonts()],
                        stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
lock = threading.Lock()

class RendererStopped(Exception):
    pass

def write_line(line):
    try:
        proc.stdin.write((line + "\n").encode())
    except BrokenPipeError:
        raise RendererStopped from None

def send(line):
    with lock:
        write_line(line)

def frame():
    with lock:
        write_line("f")
        buf = bytearray()
        while len(buf) < W * H * 4:
            chunk = proc.stdout.read(W * H * 4 - len(buf))
            if not chunk:
                raise RendererStopped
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
20-second catch game (tap what falls). <b>Drag the treat</b> (when out) to the mouth: it eats it. <b>Drag</b> anywhere: the eyes follow.
<b>Magic dust</b> settles at the foot of the screen every hour or two by day and stays: <b>tap it</b> and a magic door rises out of it; <b>tap the door</b> and a princess (sometimes two) steps out, does her own little move, waves to the face (some blow it a kiss) and walks off. <b>Tap either visitor</b> for a wink and a heart. <b>A gentle tap</b>: content; <b>three jabs</b>: startled, then cross; <b>4 taps</b>: giggles; <b>9 times</b>: dizzy, for as long as you keep tapping. At night it sleeps and snores; tapped awake (or asked something) it stays drowsy, eyes heavy. <b>Feed it</b>: the hearts top left are its tummy. Hungry, a treat pops up (it eyes it and licks its lips); any time, <b>tap the hearts</b> for a snack; full, it turns away, and the
last one before full brings a burp. Its favourite treat twinkles. Left alone it gets bored (yawns, looks around, whistles, dozes);
back after a while it perks up, happier the more it was played with today. Mornings it stretches; evenings it gets sleepy. Alexa
done talking: a nod; a long think: "hmm". With <b>music playing</b> the eyes groove (a new way every 8 s) and it sings along now and then; the music bar slides up for 6 s on a new track or play/pause, <b>tap the clock</b> to bring it back. Treats are in the <b>pouch</b> on the right: hungry, one peeks out (drag it to the mouth); tap the top left for another snack. Four hearts means full. Meals no longer reset the tummy. Every second treat eaten, a <b>poop</b> follows a minute later: <b>drag a bag</b> from the green dispenser on the left onto it; until then it pulls faces and eats nothing. <b>Care</b>: the little faces beside the hearts are how happy it is. Grubby: scrub it with the sponge on the right. Poorly (a poop left 10 min, or filthy): medicine comes up in the pouch. Evenings: tap the moon to tuck it in; a princess tiptoes by to say goodnight. <b>Stroke above the eyes</b> slowly to pet it.</p>
<div class=row><b>Day</b>
 <button data-c="at 0">Today</button>
 <button data-c="at 2026 9 15 14 0">Ordinary day</button>
 <button data-c="at 2026 9 15 22 0">Night (asleep)</button>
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
 <button data-c="p- active-start|p- active-thinking|p- active-talking|p- active-end|p+ active-start 0|lv 60">Listening</button>
 <button data-c="p- active-start|p- active-thinking|p- active-talking|p- active-end|p+ active-thinking 0">Thinking</button>
 <button data-c="p- active-start|p- active-thinking|p- active-talking|p- active-end|p+ active-talking 0|lv 70">Talking</button>
 <button data-c="p- active-start|p- active-thinking|p- active-talking|p- active-end|p+ active-end 0|lv 0">Done</button>
 <button data-c="mute 1">Mic off</button><button data-c="mute 0">Mic on</button>
 <button data-c="dnd 1">Do not disturb</button><button data-c="dnd 0">DND off</button>
</div>
<div class=row><b>Music</b>
 <button data-c="mc 45 0 play,pause,next,previous all 0|mt Let It Go&#9;Idina Menzel&#9;Frozen|mp 1 0 225000 1000">Play a song</button>
 <button data-c="mp 2 60000 225000 1000">Pause</button>
 <button data-c="mp 1 60000 225000 1000">Resume</button>
 <button data-c="mx">Stop (gone)</button>
 <button data-c="mt Teardrop&#9;Massive Attack&#9;Mezzanine|mp 1 0 330000 1000">Next track (toast)</button>
</div>
<div class=row><b>Princesses</b>
 <button data-c="at 2026 9 15 14 0|ft door">Magic dust (tap it, then the door)</button>
 <button data-c="at 2026 9 15 14 0|ft visit">Surprise me</button>
 <button data-c="at 2026 9 15 14 0|ft visit 0 -1">Elsa</button>
 <button data-c="at 2026 9 15 14 0|ft visit 1 -1">Cinderella</button>
 <button data-c="at 2026 9 15 14 0|ft visit 2 -1">Ariel</button>
 <button data-c="at 2026 9 15 14 0|ft visit 3 -1">Belle</button>
 <button data-c="at 2026 9 15 14 0|ft visit 4 -1">Rapunzel</button>
 <button data-c="at 2026 9 15 14 0|ft visit 5 -1">Aurora</button>
 <button data-c="at 2026 9 15 14 0|ft visit 6 -1">Tiana</button>
 <button data-c="at 2026 9 15 14 0|ft visit 7 -1">Moana</button>
 <button data-c="at 2026 9 15 14 0|ft visit 8 -1">Merida</button>
 <button data-c="at 2026 9 15 14 0|ft visit 9 -1">Anna</button>
 <button data-c="at 2026 9 15 14 0|ft visit 10 -1">Mulan</button>
 <button data-c="at 2026 9 15 14 0|ft visit 11 -1">Jasmine</button>
 <button data-c="at 2026 9 15 14 0|ft visit 12 -1">Snow White</button>
 <button data-c="at 2026 9 15 14 0|ft visit 13 -1">Peach</button>
 <button data-c="at 2026 9 15 14 0|ft visit 14 -1">Daisy</button>
 <button data-c="at 2026 9 15 14 0|ft visit 15 -1">Rosalina</button>
</div>
<div class=row><b>Visits</b>
 <button data-c="at 2026 9 15 14 0|ft visit 0 9">Elsa &amp; Anna</button>
 <button data-c="at 2026 9 15 14 0|ft visit 12 3">Snow White &amp; Belle</button>
 <button data-c="at 2026 9 15 14 0|ft visit 4 -1 1">Skipping</button>
 <button data-c="at 2026 9 15 14 0|ft visit 1 -1 2">Tiptoe</button>
 <button data-c="at 2026 9 15 14 0|ft visit 5 -1 3">Twirling</button>
 <button data-c="at 2026 9 15 14 0|ft visit 2 -1 4">Dancing</button>
</div>
<div class=row><b>Pair</b>
 <select id=pk></select> with <select id=p2></select> walking <select id=pg>
  <option value=-1>her own way</option><option value=0>as usual</option><option value=1>skipping</option>
  <option value=2>on tiptoe</option><option value=3>twirling</option><option value=4>dancing</option></select>
 <button id=pgo>Visit</button>
</div>
<div class=row><b>Time of day</b>
 <button data-c="at 2026 9 15 8 0">Morning (bright-eyed)</button>
 <button data-c="at 2026 9 15 14 30">After lunch (lull)</button>
</div>
<div class=row><b>Tummy</b>
 <button data-c="at 2026 9 15 14 0|ft hungry">Hungry</button>
 <button data-c="at 2026 9 15 14 0|ft full">Full</button>
 <button data-c="ft fav">Make this treat its favourite</button>
 <button data-c="at 2026 9 15 14 0|ft poo">Poop now</button>
 <button data-c="at 2026 9 15 17 30|ft dinner">Hungry at dinner</button>
</div>
<div class=row><b>Care</b>
 <button data-c="at 2026 9 15 14 0|ft dirty">Grubby (drag or tap the sponge)</button>
 <button data-c="at 2026 9 15 14 0|ft sick">Poorly (medicine from the pouch)</button>
 <button data-c="ft sad">Sad</button>
 <button data-c="ft glad">Very happy</button>
 <button data-c="at 2026 9 15 14 0|mx|ft clean">Daytime play</button>
 <button data-c="at 2026 9 15 19 40">Evening (tap the moon: lights out)</button>
 <button data-c="mc 45 0 play,pause,next,previous all 0|mt Let It Go&#9;Idina Menzel&#9;Frozen|mp 1 0 225000 1000|at 2026 9 15 14 0|ft visit 3 -1">Princess dances to music</button>
 <button data-c="at 2026 9 15 14 0|mx|ft hungry|ft visit 6 -1">Princess brings a treat (maybe)</button>
</div>
<div class=row><b>Bedtime dreams</b>
 <button data-c="mx|at 2026 9 15 22 0|ft clean|ft dream 0">Counting sheep</button>
 <button data-c="mx|at 2026 9 15 22 0|ft clean|ft dream 1">Balloon ride</button>
 <button data-c="mx|at 2026 9 15 22 0|ft clean|ft dream 2">Shooting star</button>
</div>
<div class=row><b>Expressions</b>
 <button data-c="at 2026 9 15 14 0|mx|ft clean|ft mood 0">Puppy eyes</button>
 <button data-c="at 2026 9 15 14 0|mx|ft clean|ft mood 1">Mischief &amp; cheeky wink</button>
 <button data-c="at 2026 9 15 14 0|mx|ft clean|ft mood 2">Bliss</button>
 <button data-c="at 2026 9 15 14 0|mx|ft clean|ft mood 3">Puzzled</button>
 <button data-c="at 2026 9 15 14 0|mx|ft clean|ft mood 4">Overjoyed</button>
 <button data-c="at 2026 9 15 14 0|mx|ft clean|ft mood 5">Embarrassed</button>
 <button data-c="at 2026 9 15 14 0|mx|ft clean|ft mood 6">Butterfly</button>
 <button data-c="at 2026 9 15 19 50|mx|ft clean|ft mood 7">Nodding off</button>
</div>
<div class=row><b>Moods</b>
 <button data-c="at 2026 9 15 14 0|ft bored">Bored (nobody about)</button>
 <button data-c="ft away">Been away (tap for a hello)</button>
 <button data-c="ft plays 9|ft away">Played lots, been away</button>
 <button data-c="at 2026 9 15 22 0|at 2026 9 16 7 0">Good morning</button>
 <button data-c="at 2026 9 15 19 50">Evening (sleepy)</button>
</div>
<div class=row><b>Reset</b>
 <button data-c="p- active-start|p- active-thinking|p- active-talking|p- active-end|lv 0|mute 0|dnd 0|mx|at 0">Back to normal (now, no music, mic on)</button>
</div>
<script>
const c=document.getElementById('c'),g=c.getContext('2d'),img=g.createImageData(960,470);
function post(u){return fetch(u,{method:'POST'})}
// the pair picker: any princess, any friend (Merida and Jasmine ride: alone only, as on the Echo), any walk
{const names=['Elsa','Cinderella','Ariel','Belle','Rapunzel','Aurora','Tiana','Moana','Merida','Anna','Mulan','Jasmine','Snow White','Peach','Daisy','Rosalina'];
 const pk=document.getElementById('pk'),p2=document.getElementById('p2');
 names.forEach((n,i)=>pk.add(new Option(n,i)));
 const friends=()=>{const k=+pk.value,was=p2.value;p2.length=0;p2.add(new Option('nobody',-1));
  if(k!=8&&k!=11)names.forEach((n,i)=>{if(i!=k&&i!=8&&i!=11)p2.add(new Option(n,i))});
  p2.value=[...p2.options].some(o=>o.value==was)?was:-1};
 pk.onchange=friends;friends();pk.value=0;friends();p2.value=9;
 document.getElementById('pgo').onclick=async()=>{const g=document.getElementById('pg').value;
  for(const l of['at 2026 9 15 14 0','ft visit '+pk.value+' '+p2.value+(g>=0?' '+g:'')])await post('/cmd?l='+encodeURIComponent(l))}}
document.querySelectorAll('button[data-c]').forEach(b=>b.onclick=async()=>{for(const l of b.dataset.c.split('|'))await post('/cmd?l='+encodeURIComponent(l))});
function pos(e){const r=c.getBoundingClientRect();return[Math.round((e.clientX-r.left)*960/r.width),Math.round((e.clientY-r.top)*470/r.height)]}
let down=false;
c.onpointerdown=e=>{down=true;c.setPointerCapture(e.pointerId);const[x,y]=pos(e);post(`/t?e=d&x=${x}&y=${y}`)};
c.onpointermove=e=>{if(!down)return;const[x,y]=pos(e);post(`/t?e=m&x=${x}&y=${y}`)};
c.onpointerup=c.onpointercancel=e=>{if(!down)return;down=false;const[x,y]=pos(e);post(`/t?e=u&x=${x}&y=${y}`)};
async function loop(){try{const r=await fetch('/frame');if(!r.ok){c.replaceWith(await r.text());return}img.data.set(new Uint8Array(await r.arrayBuffer()));g.putImageData(img,0,0)}catch(e){}setTimeout(loop,30)}
loop();
</script></body></html>"""

class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass
    def handle(self):
        try:
            super().handle()
        except RendererStopped:
            self.reply(f"Face renderer stopped (status {proc.wait()}). Restart the preview.".encode(), "text/plain", 503)

    def reply(self, body, ctype, status=200):
        self.send_response(status)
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

try:
    frame()     # Don't advertise the preview until the renderer has loaded both fonts and drawn once.
    with http.server.ThreadingHTTPServer(("127.0.0.1", 8765), Handler) as srv:
        print("Echo Show face, live: open http://127.0.0.1:8765  (Ctrl-C to stop)", flush=True)
        srv.serve_forever()
except RendererStopped:
    raise SystemExit(f"facelive: renderer exited at startup (status {proc.wait()})")
except KeyboardInterrupt:
    pass
finally:
    proc.kill()
    proc.wait()
