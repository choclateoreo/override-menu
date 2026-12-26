"""Writes src/data.h: every spawnable vehicle and usable weapon, from public game data dumps."""
import json, pathlib, unicodedata, urllib.request
root = pathlib.Path(__file__).resolve().parent.parent
get = lambda f: json.loads(urllib.request.urlopen('https://raw.githubusercontent.com/DurtyFree/gta-v-data-dumps/master/'+f).read().decode('utf-8-sig'))
fold = lambda s: ''.join(c for c in unicodedata.normalize('NFKD', s) if c.isascii()).lower()
q = lambda s: json.dumps(s, ensure_ascii=False)
en = lambda d: ((d or {}).get('English') or '').strip()
CLASSES = ['SUPER','SPORT','SPORT_CLASSIC','MUSCLE','COUPE','SEDAN','COMPACT','SUV','OFF_ROAD','OPEN_WHEEL','MOTORCYCLE','CYCLE',
           'VAN','EMERGENCY','MILITARY','PLANE','HELICOPTER','BOAT','COMMERCIAL','INDUSTRIAL','SERVICE','UTILITY']
cars = []
for v in get('vehicles.json'):
    if v['Class'] not in CLASSES: continue          # RAIL: trains crash the game when spawned like cars
    name = ' '.join(x for x in (en(v['ManufacturerDisplayName']), en(v['DisplayName'])) if x) or v['Name']
    cars.append([CLASSES.index(v['Class']), name, v['Name'].lower(), v['DlcName'].lower().startswith('mp')])
names = [c[1] for c in cars]
for c in cars:
    if names.count(c[1]) > 1: c[1] += f' ({c[2]})'   # tell variants with the same name apart
cars.sort(key=lambda c: (c[0], fold(c[1])))
SKIP = {'GROUP_UNARMED','GROUP_DIGISCANNER','GROUP_NIGHTVISION','GROUP_TRANQILIZER','GROUP_METALDETECTOR','GROUP_HACKINGDEVICE',None}
NOT_GUNS = {'WEAPON_PASSENGER_ROCKET','WEAPON_AIRSTRIKE_ROCKET','WEAPON_STINGER','WEAPON_VEHICLE_ROCKET','WEAPON_BIRD_CRAP',
            'WEAPON_GARBAGEBAG','WEAPON_HANDCUFFS','WEAPON_GRENADELAUNCHER_SMOKE','WEAPON_STUNGUN_MP','WEAPON_NEWSPAPER'}
guns = [(en(w['TranslatedLabel']) or w['Name'], w['Name'].lower()) for w in get('weapons.json')
        if (w['Category'] not in SKIP or w['Name'] == 'WEAPON_KNUCKLE') and w['Name'] not in NOT_GUNS]
guns.sort(key=lambda w: fold(w[0]))
lines = ['// Made by tools/data.py. Do not edit.', '#pragma once',
         'struct Car { int cls; const char *name, *model, *find; bool online; };', 'struct Gun { const char *name, *model; };',
         'inline const Car CARS[] = {'] + [f'{{{c},{q(n)},{q(m)},{q(fold(n)+" "+m)},{str(o).lower()}}},' for c,n,m,o in cars] + \
        ['};', 'inline const Gun GUNS[] = {'] + [f'{{{q(n)},{q(m)}}},' for n,m in guns] + ['};']
(root/'src/data.h').write_text('\n'.join(lines)+'\n', 'utf-8')
print(len(cars), 'vehicles,', sum(c[3] for c in cars), 'online,', len(guns), 'weapons')
