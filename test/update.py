"""Tests the automatic update against a pretend GitHub on this PC, on a copy of the game: python -I test/update.py"""
import concurrent.futures, ctypes, hashlib, http.server, json, os, re, shutil, subprocess, sys, threading, time
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(root); fails = 0
def check(ok, what):
    global fails; fails += not ok; print('ok  ' if ok else 'FAIL', what)
work = os.path.join(root, 'build', 'update test'); shutil.rmtree(work, ignore_errors=True); os.makedirs(work)
src = open('switch/Switch.cs', encoding='utf-8').read(); open(work + '/New.cs', 'w', encoding='utf-8').write(re.sub(r'AssemblyVersion\("[^"]+"\)', 'AssemblyVersion("9.9.0.0")', src))
csc = next(l for l in open('package.bat') if l.startswith('set CSC='))[8:].strip().replace('%SystemRoot%', os.environ['SystemRoot'])
subprocess.run(csc + f' /res:build\\share\\Override.asi,Override.asi "/out:{work}\\new.exe" "{work}\\New.cs"', check=True)
new = open(work + '/new.exe', 'rb').read(); good = hashlib.sha256(new).hexdigest()
class H(http.server.BaseHTTPRequestHandler):       # /<version>/<sha256>/latest
    def log_message(self, *a): pass
    def do_GET(self):
        p = self.path.split('/')
        body = new if p[-1] == 'new.exe' else json.dumps({'tag_name': p[1], 'assets': [{'name': 'x.exe', 'digest': 'sha256:' + p[2], 'browser_download_url': f'http://127.0.0.1:{port}/new.exe'}]}).encode()
        self.send_response(200); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), H); port = srv.server_port; threading.Thread(target=srv.serve_forever, daemon=True).start()
def ver(p):
    v = ctypes.windll.version; n = v.GetFileVersionInfoSizeW(p, None); b = ctypes.create_string_buffer(n); v.GetFileVersionInfoW(p, 0, n, b)
    at, size = ctypes.c_void_p(), ctypes.c_uint(); v.VerQueryValueW(b, '\\', ctypes.byref(at), ctypes.byref(size)); x = (ctypes.c_uint32 * 4).from_address(at.value)
    return f'{x[2] >> 16}.{x[2] & 65535}.{x[3] >> 16}.{x[3] & 65535}'
def make(name, on, exe='OVERRIDE - DOUBLE CLICK ME.exe'):
    g = os.path.join(work, name); os.makedirs(g); shutil.copy(os.path.join(os.environ['GTA_DIR'], 'GTA5_Enhanced.exe'), g); app = g + '\\OVERRIDE On-Off.exe'
    subprocess.run([os.path.join(root, 'dist', exe), 'on', '--game', g, '--saves', 'C:\\none'], capture_output=True, timeout=60)
    if not on: subprocess.run([app, 'off', '--game', g], capture_output=True, timeout=60)
    return g, app
def feed(tag, digest): return ['--saves', 'C:\\none', '--feed', f'http://127.0.0.1:{port}/{tag}/{digest}/latest']
def until(what, seconds):
    end = time.time() + seconds
    while time.time() < end and not what(): time.sleep(.3)
    time.sleep(1); return what()
def asi(g): return os.path.exists(g + '/Override.asi')
def opened(name, on, works, tag='v9.9.0', digest=good):      # opening the app
    g, app = make(name, on); p = subprocess.Popen([app, '--game', g] + feed(tag, digest))
    if works: ok = until(lambda: ver(app) == '9.9.0.0', 20) and asi(g) == on
    else: time.sleep(6); ok = ver(app) != '9.9.0.0' and p.poll() is None and asi(g) == on
    return ok
def playing(name, on, works, tag='v9.9.0', digest=good):     # while the game runs, then after it closes
    g, app = make(name, on); game = subprocess.Popen([sys.executable, '-c', 'import time; time.sleep(60)'])
    p = subprocess.Popen([app, 'autoupdate', '--game', g, '--until', str(game.pid)] + feed(tag, digest)); time.sleep(5)
    quiet = ver(app) != '9.9.0.0' and (p.poll() is None) == works; game.kill(); game.wait()
    if works: return quiet and until(lambda: ver(app) == '9.9.0.0', 20) and asi(g) == on
    time.sleep(4); return quiet and ver(app) != '9.9.0.0' and asi(g) == on
cases = {'opening the app updates it and keeps the menu on': (opened, 'a', True, True), 'opening it updates and stays off': (opened, 'b', False, True),
    'an older release is ignored': (opened, 'c', True, False, 'v1.0.0'), 'a damaged download is refused': (opened, 'd', True, False, 'v9.9.0', '0' * 64),
    'playing: waits for the game to close, then updates': (playing, 'e', True, True), 'playing: updates and stays off': (playing, 'f', False, True),
    'playing: an older release is ignored': (playing, 'g', True, False, 'v1.0.0'), 'playing: a damaged download is refused': (playing, 'h', True, False, 'v9.9.0', '0' * 64)}
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    jobs = {what: pool.submit(c[0], *c[1:]) for what, c in cases.items()}
    for what, j in jobs.items():
        try: check(j.result(), what)
        except Exception as e: check(False, f'{what}: {e!r}')
subprocess.run(['powershell', '-NoProfile', '-c', f"Get-Process | Where-Object {{ $_.Path -like '{work}*' }} | Stop-Process -Force"])
time.sleep(1); shutil.rmtree(work, ignore_errors=True); print(fails, 'failed'); sys.exit(fails > 0)
