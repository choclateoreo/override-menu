"""Tests the automatic update against a pretend GitHub on this PC, on a copy of the game: python -I test/update.py"""
import hashlib, http.server, json, os, re, shutil, subprocess, sys, threading, time
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(root); fails = 0
def check(ok, what):
    global fails; fails += not ok; print('ok  ' if ok else 'FAIL', what)
work = os.path.join(root, 'build', 'update test'); shutil.rmtree(work, ignore_errors=True); os.makedirs(work)
src = open('switch/Switch.cs', encoding='utf-8').read(); open(work + '/New.cs', 'w', encoding='utf-8').write(re.sub(r'AssemblyVersion\("[^"]+"\)', 'AssemblyVersion("9.9.0.0")', src))
csc = next(l for l in open('package.bat') if l.startswith('set CSC='))[8:].strip().replace('%SystemRoot%', os.environ['SystemRoot'])
subprocess.run(csc + f' /res:build\\share\\Override.asi,Override.asi "/out:{work}\\new.exe" "{work}\\New.cs"', check=True)
new = open(work + '/new.exe', 'rb').read(); state = {'tag': 'v9.9.0', 'digest': hashlib.sha256(new).hexdigest(), 'asked': 0}
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_GET(self):
        state['asked'] += 1
        body = new if self.path == '/new.exe' else json.dumps({'tag_name': state['tag'], 'assets': [{'name': 'x.exe', 'digest': 'sha256:' + state['digest'], 'browser_download_url': f'http://127.0.0.1:{port}/new.exe'}]}).encode()
        self.send_response(200); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), H); port = srv.server_port; threading.Thread(target=srv.serve_forever, daemon=True).start()
ver = lambda p: subprocess.run(['powershell', '-NoProfile', '-c', f"(Get-Item '{p}').VersionInfo.FileVersion"], capture_output=True, text=True).stdout.strip()
def go(name, on, tag='v9.9.0', digest=None):
    g = os.path.join(work, name); os.makedirs(g); shutil.copy(os.path.join(os.environ['GTA_DIR'], 'GTA5_Enhanced.exe'), g); app = g + '\\OVERRIDE On-Off.exe'
    exe = os.path.join(root, 'dist', 'OVERRIDE - DOUBLE CLICK ME.exe')
    subprocess.run([exe, 'on', '--game', g, '--saves', 'C:\\none'], capture_output=True, timeout=30)
    if not on: subprocess.run([app, 'off', '--game', g], capture_output=True, timeout=30)
    state.update(tag=tag, digest=digest or hashlib.sha256(new).hexdigest())
    p = subprocess.Popen([app, '--game', g, '--saves', 'C:\\none', '--feed', f'http://127.0.0.1:{port}/latest']); time.sleep(7)
    out = ver(app), os.path.exists(g + '/Override.asi'), p.poll() is None
    subprocess.run(['powershell', '-NoProfile', '-c', f"Get-Process | Where-Object {{ $_.Path -like '{work}*' }} | Stop-Process -Force"]); return out
v, on, _ = go('on', True); check(v == '9.9.0.0' and on, f'updates itself and keeps the menu on ({v})')
v, on, _ = go('off', False); check(v == '9.9.0.0' and not on, f'updates and stays off ({v})')
v, on, alive = go('same', True, tag='v1.0.0'); check(v != '9.9.0.0' and alive, 'an older release is ignored')
v, on, alive = go('bad', True, digest='0' * 64); check(v != '9.9.0.0' and alive and on, 'a damaged download is refused')
time.sleep(1); shutil.rmtree(work, ignore_errors=True); print(fails, 'failed'); sys.exit(fails > 0)
