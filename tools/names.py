"""Checks every game name in src/ against GTA V's own data: models, animations, scenarios, walks, filters, sounds, effects. python tools/names.py [file.cpp ...]
The data (github.com/DurtyFree/gta-v-data-dumps) is kept in build/ref. Exit code 1 when something doesn't exist."""
import json, pathlib, re, sys, urllib.request
root = pathlib.Path(__file__).resolve().parent.parent; ref = root/'build/ref'
if not ref.exists() and (root.parent/'ref').exists(): ref = root.parent/'ref'
def raw(f):
    p = ref/f
    if not p.exists(): ref.mkdir(parents=True, exist_ok=True); p.write_bytes(urllib.request.urlopen('https://raw.githubusercontent.com/DurtyFree/gta-v-data-dumps/master/'+f).read())
    return p.read_text('utf-8-sig')
js = lambda f: json.loads(raw(f)); low = lambda xs: {x.split('=')[0].strip().lower() for x in xs if x.strip()}
props, peds, cars, guns = (low(raw(f).splitlines()) for f in ('ObjectList.ini', 'PedList.ini', 'VehicleList.ini', 'WeaponList.ini'))
anims = {d['DictionaryName'].lower(): low(d['Animations']) for d in js('animDictsCompact.json')}
clips = low(d['Name'] for d in js('movementClipsetsCompact.json')) | low(d['Name'] if isinstance(d, dict) else d for d in js('movementClipsetsWalkingCompact.json'))
scen, shakes, post = low(js('scenariosCompact.json')), low(js('camShakeTypesCompact.json')), low(js('animPostFxNamesCompact.json'))
filters = low(d['Name'] for d in js('timecycleModifiers.json')); fx = {d['DictionaryName'].lower(): low(d['EffectNames']) for d in js('particleEffectsCompact.json')}
sounds = {(d['AudioName'].lower(), d['AudioRef'].lower()) for d in js('soundNames.json')}; soundish = {x for s in sounds for x in s}; radio = low(d['RadioName'] for d in js('radioStations.json'))
talk = {x['Name'].lower() for v in js('speeches.json') for x in v['Speeches']}
allfx = set().union(*fx.values()); allanims = set().union(*anims.values())
KNOWN = props | peds | cars | guns | set(anims) | clips | scen | shakes | post | filters | set(fx) | allfx | soundish | radio
bad = 0
def no(f, line, what):
    global bad; bad += 1; print(f'{f.name}:{line}: {what}')
files = [pathlib.Path(a) for a in sys.argv[1:]] or [f for f in sorted((root/'src').glob('*.cpp')) if f.name != 'platform.cpp']
for f in files:
    for n, l in enumerate(f.read_text('utf-8').splitlines(), 1):
        l = re.sub(r'(?<!:)//.*', '', l)
        # animations: "dict", "name" next to each other
        for d, a in re.findall(r'"([^"\s]+)",\s*"([^"\s]+)"', l):
            if d.lower() in anims and re.search('[@_]', d) and d.lower() not in clips and '@' not in a and a.lower() not in anims[d.lower()]: no(f, n, f'animation {a} is not in {d}. Some that are: {", ".join(sorted(anims[d.lower()])[:8])}')
        for a, s in re.findall(r'PLAY_SOUND\w*\([^"]*"([^"]+)",\s*"([^"]+)"', l):
            if (a.lower(), s.lower()) not in sounds: no(f, n, f'sound {a} is not in {s}')
        for s in re.findall(r'"([^"\s]*)"', l):
            k = s.lower()
            if re.search(r'\b(say|SPEECH)', l) and re.fullmatch('[A-Z_]{6,}', s) and not s.startswith(('SPEECH_', 'WORLD_', 'CODE_')) and k not in talk: no(f, n, f'no voice line called {s}')
            if k in KNOWN or len(k) < 5 or k.startswith(('mod', 'override', 'car')) and '@' not in k and '_' not in k or k == 'weapon_': continue
            if '@' in k: no(f, n, f'no animation or walk called {s}')
            elif re.match(r'(a|s|g|u|ig|csb|cs|mp)_[a-z]_', k) or re.match(r'(ig|csb|a_c|prop|p|v|hei|apa|vw|ex|w)_\w+$', k): no(f, n, f'no model called {s}')
            elif re.match(r'(world|code|prop)_human', k): no(f, n, f'no scenario called {s}')
            elif k.startswith(('weapon_', 'gadget_')): no(f, n, f'no weapon called {s}')
            elif 'TIMECYCLE' in l and re.fullmatch(r'\w+', s): no(f, n, f'no filter called {s}')
            elif 'SHAKE' in l and 'SHAKE' in s: no(f, n, f'no camera shake called {s}')
            elif re.search(r'(\.|->|\b)(car|prop|ped|loadModel|joaat)\(\s*"' + re.escape(s), l) and re.fullmatch(r'[a-z0-9_]+', s): no(f, n, f'no model called {s}')
print(bad, 'names that GTA V does not have'); sys.exit(bool(bad))
