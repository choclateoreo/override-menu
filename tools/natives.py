"""Finds every GTA native used in src/, checks it against the hook's table, writes src/natives.h. Fails on any it can't call."""
import json, pathlib, re, struct, sys, urllib.request
root = pathlib.Path(__file__).resolve().parent.parent
blob = (root/'vendor/shv-ce/enhanced/game-root/NativeTranslation_CE_enhanced-1.0.1158.16.shce.bin').read_bytes()
table = {}
for i in range(struct.unpack_from('<I', blob, 16)[0]):
    h, _, lo, hi = struct.unpack_from('<QQBB', blob, 96 + i*24)
    table[h] = (lo, hi)
db = json.load(urllib.request.urlopen('https://raw.githubusercontent.com/alloc8or/gta5-nativedb-data/master/natives.json'))
names = {v['name'].lstrip('_'): (int(k, 16), v) for ns in db.values() for k, v in ns.items()}
used = set()
for f in [*(root/'src').glob('*.cpp'), *(root/'private').glob('*.cpp'), *(root/'src').glob('mod*.h')]:
    used |= set(re.findall(r'\bg::([A-Z][A-Z0-9_]+)\s*\(', f.read_text('utf-8')))
used |= set(re.findall(r'\bid::([A-Z][A-Z0-9_]+)', (root/'test/fake_game.cpp').read_text('utf-8') + ''.join(f.read_text('utf-8') for f in (root/'test/mods').glob('*.h'))))   # the pretend game answers these
ctype = lambda t: {'float': 'float', 'BOOL': 'bool', 'const char*': 'const char*', 'Vector3': 'Vec3', 'void': 'void',
                   'Hash': 'unsigned', 'int*': 'int*', 'float*': 'float*', 'Any*': 'void*', 'Vector3*': 'Vec3*'}.get(t, 'int*' if t.endswith('*') else 'int')
if '--all' in sys.argv: used = {n for n, (h, v) in names.items() if h in table and not n[0].isdigit() and (table[h][1] == 255 or table[h][0] <= len(v['params']) <= table[h][1])}      # while writing something new
out, ids, bad = [], [], []
for n in sorted(used):
    if n not in names: bad.append(n + ': no such native'); continue
    h, v = names[n]; count = len(v['params'])
    if h not in table: bad.append(n + ': not in the hook table'); continue
    lo, hi = table[h]
    if hi != 255 and not lo <= count <= hi: bad.append(f'{n}: takes {lo}-{hi} arguments, header has {count}'); continue
    ps = [(ctype(p['type']), f'a{i}') for i, p in enumerate(v['params'])]
    ids.append(f'constexpr unsigned long long {n} = 0x{h:016X};')
    out.append(f"inline {ctype(v['return_type'])} {n}({', '.join(f'{t} {a}' for t, a in ps)}) "
               f"{{ return call<{ctype(v['return_type'])}>({', '.join(['id::' + n] + [a for _, a in ps])}); }}")
if bad: sys.exit('\n'.join(bad))
(root/'src/natives.h').write_text('// Made by tools/natives.py. Do not edit.\n#pragma once\n#include "hook.h"\nnamespace id {\n' + '\n'.join(ids) + '\n}\nnamespace g {\n' + '\n'.join(out) + '\n}\n', 'utf-8')
print(len(out), 'natives, all callable')
