"""Prints the crashing thread of a GTA minidump: where it died, how big its stack was, and what was on it."""
import struct, sys
b = open(sys.argv[1], 'rb').read(); u = struct.unpack_from
n, d = u('<II', b, 8); S = {}
for i in range(n):
    t, sz, off = u('<III', b, d + 12*i); S[t] = (off, sz)
mods = []; o = S[4][0]
for i in range(u('<I', b, o)[0]):
    base, size, _, _, name = u('<QIIII', b, o + 4 + 108*i); l = u('<I', b, name)[0]
    mods.append((base, size, b[name+4:name+4+l].decode('utf-16le').split('\\')[-1]))
def where(a):
    for base, size, nm in mods:
        if base <= a < base + size: return f'{nm}+0x{a-base:x}'
o = S[6][0]; tid = u('<I', b, o)[0]; code, fl, rec, addr, np = u('<IIQQI', b, o + 8); info = u(f'<{np}Q', b, o + 40)
csz, coff = u('<II', b, o + 160)
rsp, rip = u('<Q', b, coff + 0x98)[0], u('<Q', b, coff + 0xF8)[0]
print(f'thread {tid} code {code:#x} at {where(addr) or hex(addr)} rip {where(rip)} rsp {rsp:#x} info {[hex(x) for x in info]}')
o = S[3][0]
for i in range(u('<I', b, o)[0]):
    t, _, _, _, teb, st, ssz, soff = u('<IIIIQQII', b, o + 4 + 48*i)
    if t == tid:
        print(f'stack in dump {st:#x} +{ssz:#x} ({ssz/1024:.0f} KB), left below rsp')
        seen = 0
        for k in range(max(0, rsp - st), ssz - 7, 8):
            w = where(u('<Q', b, soff + k)[0])
            if w: print(f'  +{st+k-rsp:#x} {w}'); seen += 1
            if seen > 45: break
print([m[2] for m in mods if any(s in m[2].lower() for s in ('script','dinput','override','medal','overlay','rtss','discord'))])
