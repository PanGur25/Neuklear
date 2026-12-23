"""Builds TuffyMono.ttf, a monospaced font, out of Tuffy.ttf.

Tuffy is public domain (see Tuffy-LICENSE.txt); this script and the font it
builds are public domain as well. Needs nothing but Python 3:

    python make_tuffy_mono.py Tuffy.ttf TuffyMono.ttf [--embed out.txt]

--embed also writes a smaller subset as the compressed base85 C array that
src/font/neuklear_font_data.h holds as the default font.
"""
import struct
import sys

ADVANCE = 1229          # 0.6 em
MARGIN = 70             # smallest side bearing
STEM = 150              # Tuffy's vertical stem, measured on 'l'

FULL = [(0x20, 0x7E), (0xA0, 0x17F), (0x370, 0x3FF), (0x400, 0x4FF),
        (0x2010, 0x2044), (0x20AC, 0x20AC), (0x20B4, 0x20B4), (0x2116, 0x2116),
        (0x2122, 0x2122), (0x2190, 0x2193), (0x2200, 0x2265)]
SMALL = [(0x20, 0x7E), (0xA0, 0xFF), (0x401, 0x45F), (0x490, 0x491),
         (0x2013, 0x2014), (0x2018, 0x201E), (0x2022, 0x2022), (0x2026, 0x2026),
         (0x20AC, 0x20AC), (0x20B4, 0x20B4), (0x2116, 0x2116)]


class Font:
    def __init__(self, data):
        self.d = data
        n = self.u16(4)
        self.t = {data[12 + 16*i:16 + 16*i].decode(): struct.unpack('>I', data[20 + 16*i:24 + 16*i])[0]
                  for i in range(n)}
        self.long_loca = self.u16(self.t['head'] + 50)
        self.nhm = self.u16(self.t['hhea'] + 34)
        self.cmap = self.read_cmap()

    def u16(self, o): return struct.unpack('>H', self.d[o:o + 2])[0]
    def i16(self, o): return struct.unpack('>h', self.d[o:o + 2])[0]
    def u32(self, o): return struct.unpack('>I', self.d[o:o + 4])[0]

    def read_cmap(self):
        base, out = self.t['cmap'], {}
        for i in range(self.u16(base + 2)):
            q = base + self.u32(base + 8 + 8*i)
            if self.u16(q) != 4 or self.u16(base + 4 + 8*i) not in (0, 3):
                continue
            sc = self.u16(q + 6)
            for s in range(0, sc, 2):
                end, start = self.u16(q + 14 + s), self.u16(q + 16 + sc + s)
                delta, rp = self.u16(q + 16 + 2*sc + s), q + 16 + 3*sc + s
                ro = self.u16(rp)
                for c in range(start, min(end, 0xFFFE) + 1):
                    g = self.u16(rp + ro + 2*(c - start)) if ro else c
                    if g or not ro:
                        g = (g + delta) & 0xFFFF
                    if g:
                        out[c] = g
        return out

    def advance(self, g):
        return self.u16(self.t['hmtx'] + 4*min(g, self.nhm - 1))

    def outline(self, g):
        """list of contours, each a list of [x, y, on_curve]"""
        l = self.t['loca']
        a, b = (self.u32(l + 4*g), self.u32(l + 4*g + 4)) if self.long_loca else \
               (2*self.u16(l + 2*g), 2*self.u16(l + 2*g + 2))
        if a == b:
            return []
        p = self.t['glyf'] + a
        nc = self.i16(p)
        p += 10
        if nc < 0:
            return self.composite(p)
        ends = [self.u16(p + 2*i) for i in range(nc)]
        p += 2*nc
        p += 2 + self.u16(p)
        n, flags = ends[-1] + 1, []
        while len(flags) < n:
            f = self.d[p]; p += 1
            flags.append(f)
            if f & 8:
                flags += [f]*self.d[p]; p += 1
        axes = []
        for short, same in ((2, 16), (4, 32)):
            v, vals = 0, []
            for f in flags:
                if f & short:
                    v += self.d[p] if f & same else -self.d[p]
                    p += 1
                elif not f & same:
                    v += self.i16(p); p += 2
                vals.append(v)
            axes.append(vals)
        out, s = [], 0
        for e in ends:
            out.append([[axes[0][i], axes[1][i], flags[i] & 1] for i in range(s, e + 1)])
            s = e + 1
        return out

    def composite(self, p):
        out = []
        while True:
            f, g = self.u16(p), self.u16(p + 2); p += 4
            if f & 1:
                dx, dy = self.i16(p), self.i16(p + 2); p += 4
            else:
                dx, dy = struct.unpack('bb', self.d[p:p + 2]); p += 2
            assert f & 2, 'point-matched composites are not supported'
            a, b, c, d = 1.0, 0.0, 0.0, 1.0
            if f & 8:
                a = d = self.i16(p)/16384; p += 2
            elif f & 0x40:
                a, d = self.i16(p)/16384, self.i16(p + 2)/16384; p += 4
            elif f & 0x80:
                a, b, c, d = (self.i16(p + 2*i)/16384 for i in range(4)); p += 8
            for cn in self.outline(g):
                cn = [[x*a + y*c + dx, x*b + y*d + dy, on] for x, y, on in cn]
                out.append(cn[::-1] if a*d - b*c < 0 else cn)
            if not f & 0x20:
                return out


def bounds(cs):
    xs = [q[0] for c in cs for q in c]
    ys = [q[1] for c in cs for q in c]
    return min(xs), min(ys), max(xs), max(ys)


def scale_x(cs, k, grow):
    """scales by k, then moves every edge outwards by grow*|normal.x|"""
    out = []
    for c in cs:
        c = [q for i, q in enumerate(c) if q[:2] != c[i - 1][:2]] or c
        n, res = len(c), []
        for i, (x, y, on) in enumerate(c):
            nx = []
            for (x0, y0, _), (x1, y1, _) in ((c[i - 1], c[i]), (c[i], c[(i + 1) % n])):
                dx, dy = (x1 - x0)*k, y1 - y0
                nx.append(-dy/((dx*dx + dy*dy)**0.5 or 1))
            m = max(nx, key=abs) if nx[0]*nx[1] >= 0 else nx[0] + nx[1]
            res.append([x*k + m*grow, y, on])
        out.append(res)
    return out


def box(x0, y0, x1, y1):
    return [[x0, y0, 1], [x0, y1, 1], [x1, y1, 1], [x1, y0, 1]]


BAR = 130                                       # thickness of the added serifs
SERIF_CAPS = {ord(c) for c in 'I\u0406\u0407\xCC\xCD\xCE\xCF\u0399\u04C0'}
SERIF_LOW = {ord(c) for c in 'il\u0131\u0456\u0457\xEC\xED\xEE\xEF'}
SERIF_J = {ord(c) for c in 'j\u0458'}


def stem_of(font, char):
    return bounds(font.outline(font.cmap[ord(char)]))


def mono(font, c):
    cs = font.outline(font.cmap[c])
    if not cs:
        return cs
    adv = font.advance(font.cmap[c])
    x0, _, x1, _ = bounds(cs)
    room = ADVANCE - 2*MARGIN
    if x1 - x0 > room:
        k = room/(x1 - x0)
        # wide letters get only a part of the lost stem back, or they clot
        grow = STEM*(1 - k)/2*max(0.35, 1 - 1.3*(1 - k))
        k = (room - 2*grow)/(x1 - x0)
        cs = scale_x(cs, k, grow)
    elif chr(c) in 'rtf\u0433\u0491\u0453':
        k = 1.22
        cs = scale_x(cs, k, -STEM*(k - 1)/2)
    if c in SERIF_CAPS | SERIF_LOW | SERIF_J:
        cap = c in SERIF_CAPS
        main = max(cs, key=lambda q: bounds([q])[3] - bounds([q])[1])
        a, lo, b, hi = bounds([main])
        if c in SERIF_J:
            cs = cs + [box(b - STEM - 330, hi - BAR, b - 10, hi)]
        elif cap:
            m = (a + b)/2
            cs = cs + [box(m - 400, lo, m + 400, lo + BAR), box(m - 400, hi - BAR, m + 400, hi)]
        else:
            m = (a + b)/2
            cs = cs + [box(m - 420, lo, m + 420, lo + BAR), box(m - 420, hi - BAR, m, hi)]
    x0, _, x1, _ = bounds(cs)
    # keep the original optical offset for narrow punctuation, centre the rest
    off = (ADVANCE - (x0 + x1))/2
    if c in map(ord, '.,:;!\'"') :
        off = (ADVANCE - (x0 + x1))/2
    return [[[x + off, y, on] for x, y, on in q] for q in cs]


def pack_glyph(cs):
    if not cs:
        return b'', (0, 0, 0, 0), 0
    cs = [[(round(x), round(y), on) for x, y, on in c] for c in cs]
    bb = bounds(cs)
    pts = [q for c in cs for q in c]
    ends, n = [], -1
    for c in cs:
        n += len(c)
        ends.append(n)
    flags, xs, ys, px, py = [], b'', b'', 0, 0
    for x, y, on in pts:
        f = 1 if on else 0
        for d, short, same in ((x - px, 2, 16), (y - py, 4, 32)):
            if d == 0:
                f |= same; enc = b''
            elif -256 < d < 256:
                f |= short | (same if d > 0 else 0); enc = bytes([abs(d)])
            else:
                enc = struct.pack('>h', d)
            if short == 2: xs += enc
            else: ys += enc
        flags.append(f)
        px, py = x, y
    fl, i = b'', 0
    while i < len(flags):
        j = i
        while j + 1 < len(flags) and flags[j + 1] == flags[i] and j - i < 255:
            j += 1
        fl += bytes([flags[i] | 8, j - i]) if j > i else bytes([flags[i]])
        i = j + 1
    g = struct.pack('>hhhhh', len(cs), *bb) + struct.pack('>%dH' % len(ends), *ends) + b'\0\0' + fl + xs + ys
    return g + b'\0'*(-len(g) % 4), bb, len(pts)


def cmap4(chars):
    segs = []
    for g, c in enumerate(chars, 1):
        if segs and segs[-1][1] == c - 1:
            segs[-1][1] = c
        else:
            segs.append([c, c, (g - c) & 0xFFFF])
    segs.append([0xFFFF, 0xFFFF, 1])
    n = len(segs)
    e = 0
    while 2 << e <= n: e += 1
    body = struct.pack('>HHHH', 2*n, 2 << e, e, 2*n - (2 << e))
    body += b''.join(struct.pack('>H', s[1]) for s in segs) + b'\0\0'
    body += b''.join(struct.pack('>H', s[0]) for s in segs)
    body += b''.join(struct.pack('>H', s[2]) for s in segs) + b'\0\0'*n
    return struct.pack('>HHHHI', 0, 1, 3, 1, 12) + struct.pack('>HHH', 4, len(body) + 6, 0) + body


def checksum(b):
    b += b'\0'*(-len(b) % 4)
    return sum(struct.unpack('>%dI' % (len(b)//4), b)) & 0xFFFFFFFF


def build(font, ranges):
    chars = [c for a, b in ranges for c in range(a, b + 1) if c in font.cmap and not 0x300 <= c < 0x370
             and not 0x483 <= c <= 0x489]
    hh = font.t['hhea']
    asc, desc = font.i16(hh + 4), font.i16(hh + 6)
    glyphs = [[box(120, 0, ADVANCE - 120, 1400), box(240, 120, ADVANCE - 240, 1280)[::-1]]]
    glyphs += [mono(font, c) for c in chars]
    glyf, loca, hmtx, boxes, mp, mc = b'', [0], b'', [], 0, 0
    for g in glyphs:
        b, bb, n = pack_glyph(g)
        glyf += b
        loca.append(len(glyf))
        hmtx += struct.pack('>Hh', ADVANCE, bb[0])
        mp, mc = max(mp, n), max(mc, len(g))
        if g: boxes.append(bb)
    x0, y0 = min(b[0] for b in boxes), min(b[1] for b in boxes)
    x1, y1 = max(b[2] for b in boxes), max(b[3] for b in boxes)
    n = len(glyphs)
    names = {0: 'Public domain. Derived from Tuffy by Thatcher Ulrich, Karoly Barta and Michael Everson',
             1: 'Tuffy Mono', 2: 'Regular', 3: 'Tuffy Mono 1.0', 4: 'Tuffy Mono', 5: 'Version 1.0',
             6: 'TuffyMono', 13: 'Public Domain'}
    rec, pool = b'', b''
    for i, s in names.items():
        s = s.encode('utf-16-be')
        rec += struct.pack('>6H', 3, 1, 0x409, i, len(s), len(pool))
        pool += s
    xh, ch = (round(bounds(font.outline(font.cmap[ord(c)]))[3]) for c in 'xH')
    tables = {
        'OS/2': struct.pack('>HhHHH', 3, ADVANCE, 400, 5, 0)
                + struct.pack('>10h', 1331, 1433, 0, 287, 1331, 1433, 0, 983, 102, 530) + struct.pack('>h', 0)
                + bytes([2, 11, 5, 9, 0, 0, 0, 0, 0, 0]) + struct.pack('>4I', 0x207, 0, 0, 0) + b'NONE'
                + struct.pack('>HHHhhhHH', 0x40, chars[0], chars[-1], asc, desc, 0, asc, -desc)
                + struct.pack('>II', 0x5, 0) + struct.pack('>hhHHH', xh, ch, 0, 32, 1),
        'cmap': cmap4(chars),
        'glyf': glyf,
        'head': struct.pack('>IIIIHHQQhhhhHHhhh', 0x10000, 0x10000, 0, 0x5F0F3CF5, 3, 2048, 0, 0,
                            x0, y0, x1, y1, 0, 8, 2, 1, 0),
        'hhea': struct.pack('>IhhhHhhhhhhhhhhhH', 0x10000, asc, desc, 0, ADVANCE, x0, ADVANCE - x1, x1,
                            1, 0, 0, 0, 0, 0, 0, 0, n),
        'hmtx': hmtx,
        'loca': struct.pack('>%dI' % len(loca), *loca),
        'maxp': struct.pack('>IHHHHHHHHHHHHHH', 0x10000, n, mp, mc, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0),
        'name': struct.pack('>HHH', 0, len(names), 6 + len(rec)) + rec + pool,
        'post': struct.pack('>IIhhIIIII', 0x30000, 0, -200, 100, 1, 0, 0, 0, 0),
    }
    k = len(tables)
    e = 0
    while 2 << e <= k: e += 1
    head = struct.pack('>IHHHH', 0x10000, k, 16 << e, e, 16*k - (16 << e))
    pos, body = 12 + 16*k, b''
    for tag, t in tables.items():
        head += tag.encode() + struct.pack('>III', checksum(t), pos + len(body), len(t))
        if tag == 'head': adj = pos + len(body) + 8
        body += t + b'\0'*(-len(t) % 4)
    out = head + body
    return out[:adj] + struct.pack('>I', (0xB1B0AFBA - checksum(out)) & 0xFFFFFFFF) + out[adj + 4:], len(chars)


def compress(d):
    """stream for nk_decompress()"""
    out, lit, i, seen = bytearray(struct.pack('>IIII', 0x57BC0000, 0, len(d), 0)), bytearray(), 0, {}

    def flush():
        while lit:
            part = bytes(lit[:2048]); del lit[:2048]
            n = len(part)
            out.extend((bytes([0x20 + n - 1]) if n <= 32 else struct.pack('>H', 0x800 + n - 1)) + part)

    def find(i):
        best = (0, 0, 0)
        for j in reversed(seen.get(d[i:i + 3], ())):
            dist = i - j
            if dist > 0x40000: break
            n = 3
            while n < 256 and i + n < len(d) and d[j + n] == d[i + n]: n += 1
            if dist <= 256: n = min(n, 128); cost = 2
            elif dist <= 16384: cost = 3
            else: cost = 4
            if n - cost > best[0]: best = (n - cost, n, dist)
        return best

    def note(i): seen.setdefault(d[i:i + 3], []).append(i)

    while i < len(d):
        gain, n, dist = find(i)
        if gain > 0 and i + 1 < len(d):
            note(i)
            if find(i + 1)[0] > gain:           # lazy matching
                lit.append(d[i]); i += 1
                continue
            flush()
            if dist <= 256 and n <= 128: out += bytes([0x80 + n - 1, dist - 1])
            elif dist <= 16384: out += struct.pack('>HB', 0x4000 + dist - 1, n - 1)
            else: out += struct.pack('>I', ((0x180000 + dist - 1) << 8) | (n - 1))
            for j in range(i + 1, i + n): note(j)
            i += n
        else:
            note(i); lit.append(d[i]); i += 1
    flush()
    a, b = 1, 0
    for x in d:
        a = (a + x) % 65521; b = (b + a) % 65521
    out += b'\x05\xfa' + struct.pack('>I', b << 16 | a)
    return bytes(out)


def base85(b):
    b += b'\0'*(-len(b) % 4)
    s = ''
    for (v,) in struct.iter_unpack('<I', b):
        for _ in range(5):
            v, r = divmod(v, 85)
            s += chr(r + (36 if r + 35 >= 92 else 35))
    return s


def main():
    args = sys.argv[1:]
    font = Font(open(args[0], 'rb').read())
    ttf, n = build(font, FULL)
    open(args[1], 'wb').write(ttf)
    print(args[1], len(ttf), 'bytes,', n, 'characters')
    if '--embed' in args:
        ttf, n = build(font, SMALL)
        s = base85(compress(ttf))
        lines = [s[i:i + 140].replace('??', '?\\?').replace('??', '?\\?') for i in range(0, len(s), 140)]
        with open(args[args.index('--embed') + 1], 'w', newline='\n') as f:
            f.write('NK_GLOBAL const char nk_tuffy_mono_ttf_compressed_data_base85[%d+1] =\n' % len(s))
            f.write('\n'.join('    "%s"' % l for l in lines) + ';\n')
        print('embedded:', len(ttf), 'bytes,', n, 'characters,', len(s), 'in base85')


if __name__ == '__main__':
    main()
