"""Adds the missing Cyrillic letters to the Kenney fonts and to Tuffy_Bold.

    python add_cyrillic.py folder_with_original_fonts output_folder

Letters that look like Latin ones are copied from the font itself. The others are
drawn on the font's own pixel grid, following its habits: the height of the middle
bar, the width of the wide letters and whether corners are cut. All other glyphs
and tables stay as they were. Needs nothing but Python 3 and make_tuffy_mono.py.

The script and the letters it adds are CC0, like the Kenney fonts themselves:
http://creativecommons.org/publicdomain/zero/1.0/
"""
import os
import struct
import sys

from make_tuffy_mono import Font, bounds, checksum, pack_glyph

CAPS = 'АБВГҐДЕЁЄЖЗИІЇЙКЛМНОПРСТУЎФХЦЧШЩЪЫЬЭЮЯ'
LOW = CAPS.lower()
COPY = dict(zip('АЕЁКМОРСТХІЇ', 'AEËKMOPCTXIÏ'))
COPY_LOW = dict(zip('аекморсухі', 'aekmopcyxi'))

# ---------------------------------------------------------------- letters
#
# A letter is a dict {(x, y): kind}, y counts rows upwards from the baseline.
#   '#'  a pixel
#   'o'  a corner: cut in the rounded pixel fonts, curved in Future, full elsewhere
#   'c'  a corner that is curved in Future and full elsewhere: small bowls
#   'O'  a corner that is cut in every pixel font, because it tells Є from E
#   'n'  the notch at the end of a waist, as in X: empty in pixel fonts


def letter(c, w, W, h, m):
    """w, W: normal and wide width; h: height; m: row of the middle bar"""
    g, T, R = {}, h - 1, w - 1

    def row(y, a, b, k='#'):
        for x in range(a, b + 1): g[x, y] = k

    def col(x, a, b, k='#'):
        for y in range(a, b + 1): g[x, y] = k

    def corners(k, *at):
        for p in at: g[p] = k

    def diagonal():
        """rising stroke between two stems, centred"""
        n = w - 2
        base = (h - n)//2
        for i in range(n):
            g[1 + i, base + i] = '#'

    def soft(x0, wide):                 # Ь and its relatives
        r = x0 + wide - 1
        col(x0, 0, T); row(m, x0, r); row(0, x0, r); col(r, 0, m)
        corners('o' if wide > 3 else 'c', (r, m), (r, 0))

    def breve():
        a = max(0, (max(g)[0] - 4)//2)
        b = max(g)[0] - a
        row(h + 1, a + 1, b - 1)
        g[a, h + 2] = g[b, h + 2] = '#'

    if c in 'Б':
        col(0, 0, T); row(T, 0, R); row(m, 0, R); row(0, 0, R); col(R, 0, m)
        corners('o', (R, m), (R, 0))
    elif c == 'В':
        col(0, 0, T); col(R, 0, T)
        for y in (0, m, T): row(y, 0, R)
        corners('o', (R, T), (R, 0)); g[R, m] = 'O' if w > 3 else 'n'
    elif c in 'ГҐ':
        col(0, 0, T); row(T, 0, R)
        if c == 'Ґ': g[R, h] = '#'
    elif c == 'Д':
        w = max(w, 5); R = w - 1
        col(1, 0, T); col(R - 1, 0, T); row(T, 1, R - 1); row(0, 0, R)
        g[1, T] = 'o'
        g[0, -1] = g[R, -1] = '#'
    elif c == 'Є':
        col(0, 0, T); row(T, 0, R); row(0, 0, R); row(m, 0, max(R - 1, 1))
        corners('O', (0, T), (0, 0))
    elif c == 'Э':
        col(R, 0, T); row(T, 0, R); row(0, 0, R); row(m, min(1, R - 1) if w < 5 else w//2, R)
        corners('O', (R, T), (R, 0))
    elif c == 'Ж':
        R = W - 1; mid = W//2
        for x in (0, mid, R): col(x, 0, T)
        row(m, 0, R); corners('n', (0, m), (R, m))
    elif c == 'З':
        col(R, 0, T); row(T, 0, R); row(0, 0, R); row(m, 1, R)
        corners('o', (R, T), (R, 0)); g[R, m] = 'O' if w > 3 else 'n'
    elif c in 'ИЙ':
        w = max(w, 4); R = w - 1
        col(0, 0, T); col(R, 0, T); diagonal()
        if c == 'Й': breve()
    elif c == 'Л':
        w = max(w, 4) if w < 4 else max(w, 5); R = w - 1
        col(1, 0, T); col(R, 0, T); row(T, 1, R); g[0, 0] = '#'
        g[1, T] = 'o'; g[1, 0] = 'o'
    elif c == 'Н':
        col(0, 0, T); col(R, 0, T); row(m, 0, R)
    elif c == 'П':
        col(0, 0, T); col(R, 0, T); row(T, 0, R)
    elif c == 'Т':
        row(T, 0, w - 1 + (w + 1) % 2); col(w//2, 0, T)
    elif c in 'УЎ':
        col(0, m, T); col(R, 0, T); row(m, 0, R); row(0, 0, R)
        corners('o', (0, m), (R, 0))
        if c == 'Ў': breve()
    elif c == 'Ф':
        R = W - 1; mid = W//2; a, b = 1, T - 1
        row(a, 0, R); row(b, 0, R); col(0, a, b); col(R, a, b); col(mid, 0, T)
        corners('o', (0, a), (0, b), (R, a), (R, b))
    elif c == 'Ц':
        col(0, 0, T); col(R, 0, T); row(0, 0, R + 1); g[R + 1, -1] = '#'
    elif c == 'Ч':
        col(0, m, T); col(R, 0, T); row(m, 0, R); g[0, m] = 'o'
    elif c in 'ШЩ':
        R = W - 1
        for x in (0, W//2, R): col(x, 0, T)
        row(0, 0, R)
        if c == 'Щ': row(0, R, W); g[W, -1] = '#'
    elif c == 'Ъ':
        soft(1, w); g[0, T] = '#'
    elif c == 'Ы':
        n = {3: 3, 4: 3, 5: 4, 7: 5}[w]
        if W <= 5: n = 3
        soft(0, n); col(n + 1, 0, T)
    elif c == 'Ь':
        soft(0, w)
    elif c == 'Ю':
        R = W - 1
        col(0, 0, T); row(m, 0, 2); col(2, 0, T); col(R, 0, T); row(0, 2, R); row(T, 2, R)
        corners('o', (2, 0), (2, T), (R, 0), (R, T))
    elif c == 'Я':
        col(0, m, T); col(R, 0, T); row(m, 0, R); row(T, 0, R); col(0, 0, m)
        corners('o', (0, T)); g[0, m] = 'O' if w > 3 else 'n'
    else:
        raise KeyError(c)
    return g


def picture(*rows, base=0):
    """a letter drawn by hand, top row first; base is the row of the last line"""
    n = len(rows)
    return {(x, base + n - 1 - i): '#' for i, r in enumerate(rows) for x, k in enumerate(r) if k == '#'}


# Lowercase of Kenney Mini: four rows are too few for two counters
MINI_LOW = {
    'б': picture('.###', '#...', '###.', '#..#', '.##.'),
    'в': picture('###.', '###.', '#..#', '###.'),
    'з': picture('###.', '.##.', '...#', '###.'),
    'э': picture('###.', '..##', '...#', '###.'),
    'є': picture('.###', '##..', '#...', '.###'),
    'т': picture('###', '.#.', '.#.', '.#.'),
    'ф': picture('..#..', '.###.', '#.#.#', '#.#.#', '.###.', '..#..', base=-1),
    'я': picture('.###', '#..#', '.###', '#..#'),
}
# Lowercase of Kenney Pixel, where the grid allows the usual shapes
PIXEL_LOW = {
    'б': picture('.####', '#....', '####.', '#...#', '#...#', '#...#', '.###.'),
    'ф': picture('...#...', '.#####.', '#..#..#', '#..#..#', '#..#..#', '#..#..#', '.#####.', '...#...', base=-1),
}

# ---------------------------------------------------------------- outlines


def trace(cells):
    """cells -> closed contours of grid points, outer ones clockwise"""
    edges = {}
    for x, y in cells:
        for inside, a, b in (((x - 1, y), (x, y), (x, y + 1)), ((x, y + 1), (x, y + 1), (x + 1, y + 1)),
                             ((x + 1, y), (x + 1, y + 1), (x + 1, y)), ((x, y - 1), (x + 1, y), (x, y))):
            if inside not in cells:
                edges.setdefault(a, []).append(b)
    out = []
    while edges:
        start = p = next(iter(edges))
        path, d = [], None
        while True:
            options = edges[p]
            # where two pixels touch by a corner, turn right: keeps them separate
            q = options[0] if d is None or len(options) == 1 else \
                next(o for o in options if (o[0] - p[0], o[1] - p[1]) == (d[1], -d[0]))
            options.remove(q)
            if not options: del edges[p]
            nd = (q[0] - p[0], q[1] - p[1])
            if nd != d: path.append(p)
            p, d = q, nd
            if p == start: break
        first = (path[1][0] - path[0][0], path[1][1] - path[0][1])
        if first[0]*d[1] == first[1]*d[0]: path.pop(0)      # the start was on a straight edge
        out.append(path)
    return out


def scaled(path, s):
    return [[x*s, y*s, 1] for x, y in path]


def pixel_outline(g, s, cut):
    keep = {p for p, k in g.items() if k in '#c' or (k == 'o' and not cut)}
    return [scaled(c, s) for c in trace(keep)]


def future_outline(g, s):
    """like the pixels, but corners are curved the way Kenney Future does it"""
    out = []
    for path in trace(set(g)):
        c, n = [], len(path)
        for i, (x, y) in enumerate(path):
            (px, py), (nx, ny) = path[i - 1], path[(i + 1) % n]
            sign = lambda v: (v > 0) - (v < 0)
            ax, ay = sign(px - x), sign(py - y)         # towards the previous point
            bx, by = sign(nx - x), sign(ny - y)         # towards the next one
            cell = (x + min(ax + bx, 0), y + min(ay + by, 0))
            convex = ax*by - ay*bx > 0
            if convex and g.get(cell) in ('o', 'c', 'O') and not \
                    {(cell[0] - ax - bx, cell[1]), (cell[0], cell[1] - ay - by)} & set(g):
                X, Y = x*s, y*s
                c += [[X + ax*128, Y + ay*128, 1], [X + ax*75, Y + ay*75, 0], [X + (ax + bx)*37, Y + (ay + by)*37, 1],
                      [X + bx*75, Y + by*75, 0], [X + bx*128, Y + by*128, 1]]
            else:
                c.append([x*s, y*s, 1])
        out.append(c)
    # the notch at the ends of a waist goes into a straight edge
    for (x, y), k in g.items():
        if k not in 'nO': continue
        for side in (0, 1):
            if (x + (1 if side else -1), y) in g: continue
            if (x, y - 1) not in g or (x, y + 1) not in g: continue
            X, d = (x + side)*s, -1 if side else 1
            Y = y*s
            up = [[X, Y, 1], [X, Y + 26, 0], [X + 19*d, Y + 45, 1], [X + 38*d, Y + 64, 0], [X + 64*d, Y + 64, 1],
                  [X + 38*d, Y + 64, 0], [X + 19*d, Y + 83, 1], [X, Y + 102, 0], [X, Y + 128, 1]]
            for c in out:
                for i in range(len(c)):
                    a, b = c[i], c[(i + 1) % len(c)]
                    lo, hi = sorted((a[1], b[1]))
                    if a[0] == b[0] == X and a[2] and b[2] and lo <= Y and Y + s <= hi:
                        c[i + 1:i + 1] = up if b[1] > a[1] else up[::-1]
                        break
    return out


def future_letter(c, w, W, h, m, s):
    if c in 'КХ':                                       # the Latin K and X are too close to H
        R, T, d = w*s, h*s, 176
        if c == 'Х':
            return [[[0, 0, 1], [R - d, T, 1], [R, T, 1], [d, 0, 1]], [[0, T, 1], [d, T, 1], [R, 0, 1], [R - d, 0, 1]]], R
        return [[[0, 0, 1], [0, T, 1], [s, T, 1], [s, 0, 1]],
                [[90, T/2 - 20, 1], [R - d, T, 1], [R, T, 1], [90 + d, T/2 - 20, 1]],
                [[90, T/2 + 20, 1], [90 + d, T/2 + 20, 1], [R, 0, 1], [R - d, 0, 1]]], R
    base = {'Й': 'И', 'Ў': 'У'}.get(c, c)
    g = letter(base, w, W, h, m)
    width = (max(g)[0] + 1)*s
    if base == 'И':
        g = {p: k for p, k in g.items() if p[0] in (0, w - 1)}
    out = future_outline(g, s)
    if base == 'И':                                     # a real diagonal instead of steps
        out.append([[64, 0, 1], [64, 176, 1], [width - 64, h*s, 1], [width - 64, h*s - 176, 1]])
    if base != c:
        x, y = width/2, h*s + 128
        out.append([[x - 160, y + 128, 1], [x - 64, y + 128, 1], [x - 64, y + 80, 0], [x, y + 80, 1], [x + 64, y + 80, 0],
                    [x + 64, y + 128, 1], [x + 160, y + 128, 1], [x + 160, y, 0], [x, y, 1], [x - 160, y, 0]])
    return out, width


def blocks_outline(g, s):
    """Kenney Blocks: a white letter with a black border around it"""
    white = {(x + 1, y + 1) for (x, y), k in g.items() if k in '#oc'}
    black = {(x + i, y + j) for x, y in white for i in (-1, 0, 1) for j in (-1, 0, 1)} - white
    return [scaled(c, s) for c in trace(black)], (max(white)[0] + 2)*s


# ---------------------------------------------------------------- font files


def cmap_table(cmap):
    segs = []
    for c, g in sorted(cmap.items()):
        if c > 0xFFFE: continue
        if segs and segs[-1][1] == c - 1 and (c + segs[-1][2]) & 0xFFFF == g:
            segs[-1][1] = c
        else:
            segs.append([c, c, (g - c) & 0xFFFF])
    segs.append([0xFFFF, 0xFFFF, 1])
    n, e = len(segs), 0
    while 2 << e <= n: e += 1
    body = struct.pack('>HHHH', 2*n, 2 << e, e, 2*n - (2 << e))
    body += b''.join(struct.pack('>H', q[1]) for q in segs) + b'\0\0'
    for i in (0, 2): body += b''.join(struct.pack('>H', q[i]) for q in segs)
    body += b'\0\0'*n
    # the same subtable for Unicode and for Windows
    return struct.pack('>HHHHIHHI', 0, 2, 0, 3, 20, 3, 1, 20) + struct.pack('>HHH', 4, len(body) + 6, 0) + body


def add_glyphs(font, new):
    """new: {char: (contours, advance)}; returns the bytes of the font with them"""
    d, tables = font.d, {}
    for i in range(font.u16(4)):
        o = 12 + 16*i
        tag, (pos, size) = d[o:o + 4].decode(), struct.unpack('>II', d[o + 8:o + 16])
        tables[tag] = bytearray(d[pos:pos + size])
    n = font.u16(font.t['maxp'] + 4)
    at = font.t['loca']
    loca = [font.u32(at + 4*i) if font.long_loca else 2*font.u16(at + 2*i) for i in range(n + 1)]
    glyf = tables['glyf'][:loca[n]]
    glyf += b'\0'*(-len(glyf) % 4)
    loca[n] = len(glyf)
    hm = font.t['hmtx']
    metrics = [(font.advance(i), font.i16(hm + 4*i + 2 if i < font.nhm else hm + 4*font.nhm + 2*(i - font.nhm)))
               for i in range(n)]
    cmap = dict(font.cmap)
    points, contours, box = 0, 0, list(struct.unpack('>4h', tables['head'][36:44]))
    for c, (cs, adv) in new.items():
        data, bb, count = pack_glyph(cs)
        cmap[ord(c)] = len(metrics)
        metrics.append((round(adv), bb[0]))
        glyf += data
        loca.append(len(glyf))
        points, contours = max(points, count), max(contours, len(cs))
        box = [min(box[0], bb[0]), min(box[1], bb[1]), max(box[2], bb[2]), max(box[3], bb[3])]
    n = len(metrics)
    tables['glyf'] = glyf
    tables['loca'] = struct.pack('>%dI' % len(loca), *loca)
    tables['hmtx'] = b''.join(struct.pack('>Hh', *q) for q in metrics)
    tables['cmap'] = cmap_table(cmap)
    maxp, hhea, head, os2 = (tables[k] for k in ('maxp', 'hhea', 'head', 'OS/2'))
    old = struct.unpack('>HH', maxp[6:10])
    struct.pack_into('>HHH', maxp, 4, n, max(old[0], points), max(old[1], contours))
    struct.pack_into('>H', hhea, 34, n)
    struct.pack_into('>H', hhea, 10, max(q[0] for q in metrics))
    struct.pack_into('>4h', head, 36, *box)
    struct.pack_into('>H', head, 50, 1)
    struct.pack_into('>I', head, 8, 0)
    struct.pack_into('>I', os2, 42, struct.unpack('>I', os2[42:46])[0] | 1 << 9)            # has Cyrillic
    codes = [c for c in cmap if c < 0x10000]
    struct.pack_into('>HH', os2, 64, min(codes), max(codes))
    tables['post'] = struct.pack('>I', 0x30000) + bytes(tables['post'][4:32])               # no glyph names
    tables.pop('DSIG', None)                            # a signature cannot survive a change

    k, e = len(tables), 0
    while 2 << e <= k: e += 1
    out = struct.pack('>IHHHH', 0x10000, k, 16 << e, e, 16*k - (16 << e))
    pos, body = 12 + 16*k, b''
    for tag in sorted(tables):
        t = bytes(tables[tag])
        out += tag.encode() + struct.pack('>III', checksum(t), pos + len(body), len(t))
        if tag == 'head': adjust = pos + len(body) + 8
        body += t + b'\0'*(-len(t) % 4)
    out += body
    return out[:adjust] + struct.pack('>I', (0xB1B0AFBA - checksum(out)) & 0xFFFFFFFF) + out[adjust + 4:]


# ---------------------------------------------------------------- fonts

# name: pixel, width, wide width, height, middle row (from the baseline), style
KENNEY = {
    'Kenney Blocks':           (128, 3, 5, 5, 2, 'blocks'),
    'Kenney Future':           (128, 5, 7, 5, 2, 'future'),
    'Kenney Future Narrow':    (128, 4, 5, 5, 2, 'future'),
    'Kenney High':             (64, 5, 7, 9, 5, 'round'),
    'Kenney High Square':      (64, 5, 7, 9, 5, 'square'),
    'Kenney Mini':             (128, 4, 5, 5, 2, 'round'),
    'Kenney Mini Square':      (128, 4, 5, 5, 2, 'square'),
    'Kenney Mini Square Mono': (128, 5, 5, 5, 2, 'mono'),
    'Kenney Pixel':            (64, 5, 7, 7, 3, 'round'),
    'Kenney Pixel Square':     (128, 5, 7, 7, 3, 'square'),
    'Kenney Rocket':           (128, 7, 7, 5, 2, 'round'),
    'Kenney Rocket Square':    (128, 7, 7, 5, 2, 'square'),
}


def copied(font, latin):
    g = font.cmap[ord(latin)]
    return font.outline(g), font.advance(g)


def kenney(font, name):
    s, w, W, h, m, style = KENNEY[name]

    def make(c, w=w, W=W, h=h, m=m):
        if style == 'future':
            cs, width = future_letter(c, w, W, h, m, s)
            return cs, width + 212
        if style == 'mono' and c in 'ЦЩЪ':              # keep the tail inside the cell
            if c == 'Щ':
                g = letter('Ш', w, W, h, m); g[W - 1, -1] = '#'
            else:
                g = letter(c, w - 1, W, h, m)
            return pixel_outline(g, s, False), 6*s
        g = letter(c, w, W, h, m)
        if style == 'blocks':
            cs, width = blocks_outline(g, s)
            return cs, width + s
        return pixel_outline(g, s, style == 'round'), (max(g)[0] + 2)*s

    new = {}
    for c in CAPS:
        own = style == 'future' and c in 'КХ'
        new[c] = copied(font, COPY[c]) if c in COPY and not own else make(c)
    if style == 'mono':                                 # its Ï is not centred: put the dots on I
        cs, adv = copied(font, 'I')
        new['Ї'] = cs + pixel_outline({(1, h + 1): '#', (3, h + 1): '#'}, s, False), adv
    if name not in ('Kenney Mini', 'Kenney Pixel'):     # no lowercase of its own
        for c in CAPS:
            new[c.lower()] = new[c]
        return new

    mini = name == 'Kenney Mini'
    x, low = (4, 2) if mini else (6, 3)
    drawn = MINI_LOW if mini else PIXEL_LOW
    for c in LOW:
        if c in COPY_LOW:
            new[c] = copied(font, COPY_LOW[c])
        elif c in drawn:
            g = drawn[c]
            new[c] = pixel_outline(g, s, True), (max(g)[0] + 2)*s
        elif c in 'ёїў':
            cs, adv = copied(font, {'ё': 'e', 'ї': 'i', 'ў': 'y'}[c])
            x0, _, x1, _ = (v//s for v in bounds(cs))
            if c == 'ї':                                # the dots are wider than the letter
                cs = [[[px + s, py, on] for px, py, on in q] for q in cs]
                x1, adv = 3, adv + 2*s
            if c == 'ў':
                extra = {(i, x + 1): '#' for i in range(1, int(x1) - 1)}
                extra[0, x + 2] = extra[int(x1) - 1, x + 2] = '#'
            else:
                extra = {(0, x + 1): '#', (int(x1) - 1, x + 1): '#'}
            new[c] = cs + pixel_outline(extra, s, True), adv
        else:
            new[c] = make(c.upper(), h=x, m=low)
    return new


def tuffy_bold(font):
    """Ґ is Г with its bar turned up at the end. Also mends three letters of the original."""
    new = {}
    for c, rise, width in ('ҐГ', 270, 236), ('ґг', 250, 222):
        cs, adv = copied(font, c[1])
        _, _, right, top = bounds(cs)
        path = []
        for p in cs[0]:
            corner = p[0] == right and p[1] == top
            clockwise_top = [[right - width, top, 1], [right - width + 14, top + rise, 1], [right, top + rise, 1]]
            path += clockwise_top if corner else [p]
        new[c[0]] = [path], adv
    cs, adv = copied(font, 'Ц')                         # had no tail; this one is from Щ
    path = [p for p in cs[0] if p[:2] != [1137, 0]]
    i = path.index([1137, 1456, 1]) + 1
    path[i:i] = [[1137, 239, 1], [1377, 239, 1], [1377, -228, 1], [1137, -228, 1], [1137, 0, 1]]
    new['Ц'] = [path], adv + 240
    cs, adv = copied(font, 'Є')                         # had no bar: a mirrored Є
    new['Э'] = [[[adv - x, y, on] for x, y, on in reversed(q)] for q in cs], adv
    new['п'] = copied(font, 'п')[0], 942 + 119          # was followed by a gap
    return new


def main():
    source, target = sys.argv[1:]
    for name in list(KENNEY) + ['Tuffy_Bold']:
        font = Font(open(os.path.join(source, name + '.ttf'), 'rb').read())
        if ord('Ґ') in font.cmap:
            sys.exit(name + ' already has these letters: start from the original font')
        new = tuffy_bold(font) if name == 'Tuffy_Bold' else kenney(font, name)
        data = add_glyphs(font, new)
        with open(os.path.join(target, name + '.ttf'), 'wb') as f: f.write(data)
        print('%-26s %d letters, %d bytes' % (name, len(new), len(data)))


if __name__ == '__main__':
    main()
