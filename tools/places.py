"""Checks map spots against GTA V's own road map. python tools/places.py            every spot in src/
python tools/places.py 126 -1278 29     what is there: the nearest roads, the area, rooms you can walk into. Heights here are the ground, a person's coordinate is 1 higher."""
import json, math, pathlib, re, sys, urllib.request, zipfile
root = pathlib.Path(__file__).resolve().parent.parent; ref = root/'build/ref'
if not ref.exists() and (root.parent/'ref').exists(): ref = root.parent/'ref'
def got(f):
    p = ref/f
    if not p.exists(): ref.mkdir(parents=True, exist_ok=True); p.write_bytes(urllib.request.urlopen('https://raw.githubusercontent.com/DurtyFree/gta-v-data-dumps/master/'+f).read())
    return p
small = ref/'roads.json'
if not small.exists():
    d = json.loads(zipfile.ZipFile(got('nodes.zip')).read('nodes.json').decode('utf-8-sig'))
    small.write_text(json.dumps([[round(n['Position'][k], 1) for k in 'XYZ'] + [int(n['IsOnWater']), int(n['IsPedCrossway'])] for a in d for n in a['Nodes']]))
roads = json.loads(small.read_text()); land = [r for r in roads if not r[3]]; water = [r for r in roads if r[3]]
zones = [(z['DisplayName'], b) for z in json.loads(got('zones.json').read_text('utf-8-sig')) for b in z['Bounds']]
rooms = [(m['Name'], l['Position']) for m in json.loads(got('mloInteriors.json').read_text('utf-8-sig')) for l in m['Locations']]
def area(x, y, z):
    hit = [((b['Maximum']['X']-b['Minimum']['X'])*(b['Maximum']['Y']-b['Minimum']['Y']), n) for n, b in zones if all(b['Minimum'][k] <= v <= b['Maximum'][k] for k, v in zip('XY', (x, y)))]
    return min(hit)[1] if hit else 'open sea'
near = lambda s, x, y: min(s, key=lambda r: (r[0]-x)**2 + (r[1]-y)**2)
def look(x, y, z):
    r = near(land, x, y); w = near(water, x, y)
    return math.hypot(r[0]-x, r[1]-y), z - r[2], r, math.hypot(w[0]-x, w[1]-y)
a = sys.argv[1:]
if len(a) == 3:
    x, y, z = map(float, a); d, up, r, w = look(x, y, z)
    print(f'{area(x, y, z)}: road {d:.0f} m away at {r[:3]}, this is {up:+.1f} m from its height, boat route {w:.0f} m away')
    for r in sorted(land, key=lambda r: (r[0]-x)**2 + (r[1]-y)**2)[:5]: print('  road', r[:3])
    for n, p in rooms:
        if math.hypot(p['X']-x, p['Y']-y) < 40: print(f"  room {n} at {p['X']:.1f}, {p['Y']:.1f}, {p['Z']:.1f}")
    sys.exit()
num = r'(-?\d+(?:\.\d+)?)f?'
for f in ([pathlib.Path(x) for x in a] or sorted((root/'src').glob('*.cpp'))):
    for n, l in enumerate(f.read_text('utf-8').splitlines(), 1):
        for m in re.finditer(r'(?:"([^"]*)",\s*|[({]\s*)' + num + r',\s*' + num + r',\s*' + num, l):
            x, y, z = map(float, m.groups()[1:])
            if max(abs(x), abs(y)) < 120 or max(abs(x), abs(y)) > 9000 or abs(z) > 900 or all(v == int(v) and 0 <= v <= 255 for v in (x, y, z)): continue
            d, up, r, w = look(x, y, z)
            odd = [t for t in (d > 80 and w > 80 and f'{d:.0f} m from any road', d < 40 and not -4 < up < 9 and f'{up:+.0f} m from the road height') if t]
            print(f'{"CHECK" if odd else "ok   "} {f.name}:{n} {m[1] or ""} ({x:g}, {y:g}, {z:g}) {area(x, y, z)}, road {d:.0f} m, {up:+.1f} m', '|', ', '.join(odd))
