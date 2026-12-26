"""Tests both setup files on a copy of the game folder: set GTA_DIR to your game folder, then python -I test/switch.py. Never touches the real game or saves."""
import hashlib, os, shutil, subprocess, sys
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); GAME = os.path.join(os.environ['GTA_DIR'], 'GTA5_Enhanced.exe')
docs = subprocess.run(['powershell', '-NoProfile', '-c', "[Environment]::GetFolderPath('MyDocuments')"], capture_output=True, text=True).stdout.strip()
backups = os.path.join(docs, 'OVERRIDE save backups'); fails = 0
FILES = {'ScriptHookV.dll', 'dinput8.dll', 'NativeTranslation_CE_enhanced-1.0.1158.16.shce.bin', 'Override.asi'}
def check(ok, what):
    global fails; fails += not ok; print('ok  ' if ok else 'FAIL', what)
read = lambda p: open(p, 'rb').read()
for exe, asi in [e for e in (('OVERRIDE - DOUBLE CLICK ME.exe', 'build/share/Override.asi'), ('My OVERRIDE.exe', 'build/Override.asi')) if os.path.exists(os.path.join(root, 'dist', e[0]))]:
    print('==', exe); g = os.path.join(root, 'build', 'fake game'); sv = os.path.join(root, 'build', 'fake saves')
    for d in (g, sv): shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    shutil.copy(GAME, g); os.makedirs(sv + '/A1'); open(sv + '/A1/SGTA50000', 'wb').write(b'save'); start = set(os.listdir(g))
    def run(job, app=None):
        p = subprocess.run([app or os.path.join(root, 'dist', exe), job, '--game', g, '--saves', sv], capture_output=True, text=True, timeout=60); return p.returncode, p.stdout.strip()
    had = set(os.listdir(backups)) if os.path.isdir(backups) else None
    code, said = run('on'); check(code == 0 and FILES <= set(os.listdir(g)), 'on: ' + said)
    check(read(g + '/Override.asi') == read(os.path.join(root, asi)), 'has the right menu inside')
    new = set(os.listdir(backups)) - (had or set()) if os.path.isdir(backups) else set()
    check(len(new) == 1 and read(os.path.join(backups, *new, 'A1', 'SGTA50000')) == b'save', 'saves are backed up')
    for n in new: shutil.rmtree(os.path.join(backups, n))
    if had is None and os.path.isdir(backups): os.rmdir(backups)
    shutil.rmtree(sv)
    open(g + '/Override.ini', 'w').write('x'); app = os.path.join(g, 'OVERRIDE On-Off.exe')
    code, said = run('off', app); check(code == 0 and not FILES & set(os.listdir(g)) and os.path.exists(g + '/Override.ini'), 'off, settings kept: ' + said)
    check(run('status', app)[1].endswith('others:'), 'says safe when off')
    check(run('on', app)[0] == 0 and FILES <= set(os.listdir(g)), 'back on from the copy in the game folder')
    check(run('remove')[0] == 0 and set(os.listdir(g)) == start, 'remove leaves the folder as it was')
    open(g + '/dinput8.dll', 'w').write('other mod'); code, said = run('on')
    check(code == 1 and read(g + '/dinput8.dll') == b'other mod' and 'Override.asi' not in os.listdir(g), "won't overwrite another loader: " + said)
    run('remove'); check(os.path.exists(g + '/dinput8.dll'), "remove leaves another mod's loader")
    check('dinput8.dll' in run('status')[1], 'warns about other mods'); os.remove(g + '/dinput8.dll')
    open(g + '/GTA5_Enhanced.exe', 'ab').write(b'x'); code, said = run('on'); check(code == 1 and len(os.listdir(g)) == 1, 'other game version refused: ' + said)
    shutil.rmtree(g)
print(fails, 'failed'); sys.exit(fails > 0)
