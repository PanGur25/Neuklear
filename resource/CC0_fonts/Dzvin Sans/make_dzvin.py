#!/usr/bin/env python3
"""Dzvin Sans = Aileron (CC0, Sora Sagano / dot colon) + own Cyrillic. Script: CC0.
pip install fonttools skia-pathops brotli
python make_dzvin.py aileron-source out"""
import sys, os
from fontTools.ttLib import TTFont
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.transformPen import TransformPen
from fontTools.feaLib.builder import addOpenTypeFeaturesFromString
import pathops
from pathops import Path, PathOp, LineCap, LineJoin

FAMILY = "Dzvin Sans"
STYLES = {400: "Regular", 600: "SemiBold", 700: "Bold"}
K = .56

def op(a, b, o): return pathops.op(a, b, o, fix_winding=True)
def U(*ps):
    r = ps[0]
    for p in ps[1:]: r = op(r, p, PathOp.UNION)
    return r
def D(a, b): return op(a, b, PathOp.DIFFERENCE)
def I(a, b): return op(a, b, PathOp.INTERSECTION)
def T(p, sx=1, sy=1, dx=0, dy=0):
    r = Path(); p.draw(TransformPen(r.getPen(), (sx, 0, 0, sy, dx, dy))); return r
def poly(*pts):
    """points; a 3-tuple of points is a cubic segment"""
    r = Path(); n = r.getPen(); n.moveTo(pts[0])
    for q in pts[1:]:
        n.curveTo(*q) if isinstance(q[0], tuple) else n.lineTo(q)
    n.closePath(); return r
def R(x0, y0, x1, y1): return poly((x0, y0), (x1, y0), (x1, y1), (x0, y1))
def lobe(x0, x1, y0, y1, rx=None):
    """rectangle whose right side is rounded"""
    h = (y1-y0)/2; m = y0+h; rx = min(rx or h*1.08, x1-x0); c = x1-rx
    return poly((x0, y0), (c, y0), ((c+rx*K, y0), (x1, m-h*K), (x1, m)),
                ((x1, m+h*K), (c+rx*K, y1), (c, y1)), (x0, y1))
def bold(p, d):
    if d <= 1: return p
    q = Path(p); q.stroke(d, LineCap.BUTT_CAP, LineJoin.MITER_JOIN, 4); return U(p, q)

class Build:
    def __init__(s, src, w):
        s.f = TTFont(src); s.gs = s.f.getGlyphSet(); s.cm = s.f.getBestCmap(); s.new = {}
        s.capH = s.b('H')[3]; s.xh = s.b('x')[3]; s.asc = s.b('d')[3]
        s.S = s.b('I')[2]-s.b('I')[0]; q = I(s.g('h'), R(-99, s.asc*.85, 9999, s.asc+9)).bounds; s.s = q[2]-q[0]
        s.sb = s.b('H')[0]; s.lsb = s.b('n')[0]
        t = s.g('T'); w0 = s.b('T')
        s.B = s.capH - I(t, R(w0[0], 0, w0[0]+5, 9999)).bounds[1]
        z = s.b('z'); s.bb = s.xh - I(s.g('z'), R(z[0], s.xh*.6, z[0]+s.s*.4+5, 9999)).bounds[1]
        s.pr = s.b('p')[1]
        s.os = -s.b('o')[1]
    def g(s, c):
        p = Path(); s.gs[s.cm[ord(c)]].draw(p.getPen(glyphSet=s.gs)); p.simplify(fix_winding=True); return p
    def b(s, c): return s.g(c).bounds
    def adv(s, c): return s.f['hmtx'][s.cm[ord(c)]][0]
    def put(s, c, p, l, r):
        """place path with left/right side bearings"""
        x0, _, x1, _ = p.bounds; s.new[c] = (T(p, dx=l-x0), round(x1-x0+l+r))
    def ring(s, c, x0, y0, x1, y1, sx, sy):
        conts = sorted((q for q in s.g(c).contours), key=lambda q: -abs(q.area))
        def fit(q, a, b_, c_, d):
            u = q.bounds; k = (c_-a)/(u[2]-u[0]); m = (d-b_)/(u[3]-u[1])
            return T(q, k, m, a-u[0]*k, b_-u[1]*m)
        return D(fit(conts[0], x0, y0, x1, y1), fit(conts[1], x0+sx, y0+sy, x1-sx, y1-sy))
    def breve(s, cx, y, w, h, t):
        o = poly((cx-w/2, y+h), ((cx-w/2, y-h*.33), (cx+w/2, y-h*.33), (cx+w/2, y+h)))
        k = t*.95
        i = poly((cx-w/2+k, y+h+1), ((cx-w/2+k, y+t-h*.12), (cx+w/2-k, y+t-h*.12), (cx+w/2-k, y+h+1)))
        return D(o, i)
    def cup(s, W, top, bottom, st):
        """left arm + curve of Ч, taken from n turned upside down"""
        n = s.g('n'); a = n.bounds; k = W/(a[2]-a[0])
        p = T(n, -k, -1, a[2]*k, a[3])       # stem right, open at top
        h = a[3]; d = max(0, st-s.s); p = bold(p, d)
        return I(T(p, dx=k*s.s+d/2-st+4, dy=bottom), R(-99, bottom-99, W-st*.5, top))

    def case(s, up):
        H = s.capH if up else s.xh; S = s.S if up else s.s; B = s.B if up else s.bb
        sb = s.sb if up else s.lsb; rs = sb*.55; di = sb*.18
        C = (lambda a, b: a) if up else (lambda a, b: b)
        hw = s.b('H')[2]-s.b('H')[0]
        W = C(hw, (s.b('n')[2]-s.b('n')[0])*1.0)
        tail = C(.215, .235)*H; put = lambda c, p, l=sb, r=sb: s.put(C(c, c.lower()), p, l, r)
        st = lambda x: R(x, 0, x+S, H)
        # straight letters
        gw = W*C(.80, .80)
        ge = U(st(0), R(0, H-B, gw, H)); put('Г', ge, sb, di)
        put('Ґ', U(ge, R(gw-S*.92, H-B, gw, H+C(.2, .24)*H)), sb, di*1.6)
        put('П', U(st(0), st(W-S), R(0, H-B, W, H)))
        if not up:
            m = H*.52
            put('Н', U(st(0), st(W-S), R(0, m-B/2, W, m+B/2)))
            tw = W*.98; put('Т', U(R(0, H-B, tw, H), R(tw/2-S/2, 0, tw/2+S/2, H)), di*1.3, di*1.3)
            mw = W*1.27; v = S*1.12
            put('М', U(st(0), st(mw-S), poly((0, H), (S*1.12, H), (mw/2+v*.42, 0), (mw/2-v*.42, 0)),
                       poly((mw, H), (mw-S*1.12, H), (mw/2-v*.42, 0), (mw/2+v*.42, 0))))
        iw = W*C(1.0, 1.03); q = S*C(1.18, 1.2)
        ii = U(st(0), st(iw-S), poly((0, 0), (q, 0), (iw, H), (iw-q, H)))
        put('И', ii)
        bw = W*C(.50, .56); gap = C(.075, .13)*H; bh = C(.165, .21)*H
        put('Й', U(ii, s.breve(iw/2, H+gap, bw, bh*1.2, B*.70)))
        ts = lambda x: R(x-S*.9, -tail, x, B)
        cw = W*.98; e = S*.62
        put('Ц', U(st(0), st(cw-S), R(0, 0, cw+e, B), ts(cw+e)), sb, di*1.2)
        sw = W*C(1.36, 1.50); sh = U(st(0), st(sw/2-S/2), st(sw-S), R(0, 0, sw, B))
        put('Ш', sh); put('Щ', U(sh, R(0, 0, sw+e, B), ts(sw+e)), sb, di*1.2)
        # soft sign family
        lh = H*C(.585, .60); lw = W*C(.90, .93)
        def soft(x, w=lw):
            return U(st(x), D(lobe(x, x+w, 0, lh), lobe(x+S, x+w-S*1.02, B, lh-B)))
        put('Ь', soft(0), sb, rs)
        put('Ы', U(soft(0), st(lw+S*C(.85, .8))))
        k = W*.27; put('Ъ', U(soft(k), R(0, H-B, k+S, H)), di, rs)
        if up: put('Б', U(soft(0), R(0, H-B, lw*.90, H)), sb, rs)
        else:
            m = H*.53; ww = lw*.98
            put('В', U(st(0), D(lobe(0, ww, 0, m+B/2), lobe(S, ww-S, B, m-B/2)),
                       D(lobe(0, ww*.93, m-B/2, H), lobe(S, ww*.93-S*.96, m+B/2, H-B))), sb, rs)
        # Л Д
        lw2 = W*C(1.02, 1.04); a = lw2*.235; j = S*.98
        put('Л', U(st(lw2-S), R(a, H-B, lw2, H),
            poly((a, H), (a, H*.50), ((a, H*.20), (a*.62, B*1.02), (0, B*1.02)), (0, 0),
                 (a*.12, -s.os*.3), ((a+j*.62, -s.os*.3), (a+j, H*.17), (a+j, H*.50)), (a+j, H))), di*.7, sb)
        dw = W*C(1.0, 1.0); a = dw*.26; f = S*.42; u = dw*.07; ov = S*.55
        def trap(i):
            if not i: return poly((u, 0), (a-S*.1, H), (dw, H), (dw, 0))
            z = S*1.03
            return poly((u+z+(a-S*.1-u)*B/H, B), (a-S*.1+z-(a-S*.1-u)*B/H*.6, H-B), (dw-S, H-B), (dw-S, B))
        put('Д', U(D(trap(0), trap(1)), R(-f*.6, 0, dw+ov, B), R(-f*.6, -tail, -f*.6+S*.9, B),
                   R(dw+ov-S*.9, -tail, dw+ov, B)), di*2, di*2)
        # К Ж
        kk = s.g('K') if up else I(s.g('k'), R(-99, -9, 9999, H))
        if not up: put('К', kk, sb, s.adv('k')-s.b('k')[2])
        kb = kk.bounds; arm = T(I(kk, R(kb[0]+S*.5, -9, 9999, H+9)), .90, 1, -(kb[0]+S*.5)*.90)
        arm = bold(arm, S*.05)
        arm = I(arm, R(-99, 0, 9999, H))
        put('Ж', U(R(-S/2, 0, S/2, H), arm, T(arm, -1)), di*.6, di*.6)
        # З from digit 3, stroke compensated
        three = s.g('3'); tb = three.bounds
        hh = H+2*s.os; vs = hh/(tb[3]-tb[1]); hs = W*C(.89, .87)/(tb[2]-tb[0])
        dd = 0 if up else (1-(vs+hs)/2)*s.S*.62
        z3 = bold(T(three, (hs*(tb[2]-tb[0])-dd)/(tb[2]-tb[0]), (hh-dd)/(tb[3]-tb[1])), dd)
        put('З', T(z3, dy=-s.os-z3.bounds[1]), di*1.8, rs)
        # Є Э
        cc = s.g(C('C', 'c')); cb = cc.bounds; mid = H/2
        ye = U(cc, R(cb[0]+S*.5, mid-B/2, cb[0]+(cb[2]-cb[0])*.70, mid+B/2))
        r0 = s.adv(C('C', 'c'))-cb[2]; put('Є', ye, cb[0], r0); put('Э', T(ye, -1), r0, cb[0])
        # Ю Ф
        ow = s.b(C('O', 'o')); o = ow[2]-ow[0]; x = S+W*C(.24, .27); yw = o*C(.88, .94)
        put('Ю', U(st(0), R(0, mid-B/2, x+S*.5, mid+B/2),
                   s.ring(C('O', 'o'), x, -s.os, x+yw, H+s.os, S*1.0, B*1.03)), sb, ow[0])
        if up:
            fw = o*1.06; y0, y1 = H*.115, H*.885
            fp = U(s.ring('O', 0, y0, fw, y1, S, B), R(fw/2-S/2, -s.os*0, fw/2+S/2, H))
        else:
            fw = o*1.42
            fp = U(s.ring('o', 0, -s.os, fw, H+s.os, S, B), R(fw/2-S/2, s.pr, fw/2+S/2, s.asc))
        put('Ф', fp, ow[0], ow[0])
        # Ч
        chw = W*C(.93, .95); bot = H*C(.375, .36)
        put('Ч', U(st(chw-S), s.cup(chw, H, bot, S)), sb*.85, sb)
        # Я
        if up: put('Я', T(s.g('R'), -1), s.adv('R')-s.b('R')[2], sb)
        else:
            yw = W*.95; y = H*.40
            put('Я', T(U(st(0), D(lobe(0, yw, y, H), lobe(S, yw-S, y+B, H-B)),
                 poly((yw*.40, y+B*.5), (yw*.40+S*1.15, y+B*.5), (yw+S*.12, 0), (yw-S*1.08, 0))), -1), di, sb)
            # У (capital) from y raised, б
            y_ = s.g('y'); q = y_.bounds; kx = hw*1.0/(q[2]-q[0]); ky = s.capH/(q[3]-q[1])
            yy = bold(T(y_, kx*.99, ky*.99), max(1.5, (s.S-s.s)*.6)); yb = yy.bounds
            yy = I(T(yy, dy=-yb[1]), R(-999, 0, 9999, s.capH)); s.put('У', yy, di*.5, di*.5)
            A = s.asc; l = 0; w = o; t = B*1.02
            stem = poly((0, H*.45), ((0, A*.76), (w*.12, A*.88), (w*.48, A*.915)),
                        ((w*.72, A*.94), (w*.78, A*.95), (w*.78, A*1.02)), (w*.78+S*.88, A*1.02),
                        ((w*.78+S*.88, A*.89), (w*.80, A*.915-t*.86), (w*.50, A*.915-t)),
                        ((w*.26, A*.915-t*1.28), (S*.98, A*.72), (S*.98, H*.45)))
            put('Б', U(s.ring('o', 0, -s.os, w, H*.985+s.os, S, B), stem), ow[0], ow[0])

    def run(s, w, out):
        s.case(True); s.case(False)
        N = s.g('N'); n = N.bounds; o = s.g('o'); kO = .72
        so = bold(T(o, kO, kO), s.s*.1); so = T(so, dx=n[2]+s.sb*.8-so.bounds[0], dy=s.capH-so.bounds[3]); sb_ = so.bounds
        s.put('№', U(N, so, R(sb_[0], 0, sb_[2], s.bb)), s.sb, s.sb*.6)
        z = T(s.g('S'), -1); q = z.bounds; m = s.capH/2; h = s.B*.62
        s.put('₴', U(z, R(q[0]-s.S*.4, m+h*.75, q[2]+s.S*.4, m+h*1.75), R(q[0]-s.S*.4, m-h*1.75, q[2]+s.S*.4, m-h*.75)), s.sb*.4, s.sb*.4)
        f = s.f
        same = dict(zip('АВЕЁІЇЈКМНОРСТХЅаеёіїјорсухѕʼ', 'ABEËIÏJKMHOPCTXSaeëiïjopcyxs’'))
        kern = s.kern()
        order = f.getGlyphOrder(); glyf = f['glyf']; names = {}
        for c, (p, a) in s.new.items():
            p.simplify(fix_winding=True); p.convertConicsToQuads()
            pen = TTGlyphPen(None); p.draw(Cu2QuPen(pen, 1.0, reverse_direction=False))
            name = 'uni%04X' % ord(c); names[c] = name; order.append(name); g = pen.glyph()
            glyf.glyphs[name] = g; g.recalcBounds(glyf); f['hmtx'][name] = (a, g.xMin)
        f.setGlyphOrder(order); glyf.glyphOrder = order
        for t in f['cmap'].tables:
            if t.isUnicode():
                for c, l in same.items(): t.cmap[ord(c)] = s.cm[ord(l)]
                for c, x in names.items(): t.cmap[ord(c)] = x
        for t in ('fpgm', 'prep', 'cvt ', 'FFTM', 'webf', 'GDEF', 'GSUB', 'GPOS'):
            if t in f: del f[t]
        for x in glyf.keys(): glyf[x].removeHinting() if hasattr(glyf[x], 'removeHinting') else None
        # kerning: Aileron's own pairs + Cyrillic modelled on them
        nm = lambda c: names.get(c) or s.cm[ord(same.get(c, c))]
        base = lambda a, b_: kern.get((s.cm[ord(a)], s.cm[ord(b_)]), 0)
        L = {'Г': ('T', 1), 'Ґ': ('T', .7), 'У': ('Y', .75), 'г': ('T', .35), 'ґ': ('T', .25), 'т': ('T', .3), 'Т': ('T', 1), 'Р': ('P', 1),
             'Ь': ('b', 1), 'А': ('A', 1), 'К': ('K', 1), 'к': ('k', 1)}
        Rr = {**{c: 'o' for c in 'оесєфдб'}, 'а': 'a', 'А': 'A', 'Д': 'A', 'Л': 'A', 'л': 'a', 'я': 'a', '.': '.', ',': ',', 'О': 'O', 'С': 'O', 'Є': 'O', 'Ф': 'O',
              'Т': 'T', 'У': 'Y', 'Ч': 'Y', 'у': 'y', **{c: 'n' for c in 'нпригшщцмвкиь'}}
        for a, (la, k) in L.items():
            for c, r in Rr.items():
                v = round(base(la, r)*k*(.6 if c in 'ДЧдЛл' else 1))
                if v and (nm(a), nm(c)) not in kern: kern[nm(a), nm(c)] = v
        fea = 'languagesystem DFLT dflt; languagesystem latn dflt; languagesystem cyrl dflt;\nfeature kern {\n' + \
              ''.join('pos %s %s %d;\n' % (*k, v) for k, v in sorted(kern.items()) if v) + '} kern;'
        addOpenTypeFeaturesFromString(f, fea)
        style = STYLES[w]; ps = FAMILY.replace(' ', '')+'-'+style
        rib = style in ('Regular', 'Bold'); nt = f['name']; nt.names = []
        vals = {0: 'No rights reserved. CC0 1.0. Based on Aileron by Sora Sagano (dot colon); Cyrillic added.',
                1: FAMILY if rib else FAMILY+' '+style, 2: style if rib else 'Regular', 3: ps+';1.0', 4: FAMILY+' '+style,
                5: 'Version 1.000', 6: ps, 13: 'CC0 1.0 Universal', 14: 'https://creativecommons.org/publicdomain/zero/1.0/'}
        if not rib: vals.update({16: FAMILY, 17: style})
        for i, v in vals.items(): nt.setName(v, i, 3, 1, 0x409)
        os2 = f['OS/2']; os2.usWeightClass = w; os2.sxHeight = round(s.xh); os2.sCapHeight = round(s.capH); os2.fsType = 0
        os2.fsSelection = 0x20 if style == 'Bold' else 0x40; f['head'].macStyle = 1 if style == 'Bold' else 0
        os2.recalcUnicodeRanges(f); os2.ulCodePageRange1 |= 1 | 4
        f['maxp'].maxSizeOfInstructions = 0; f['gasp'].gaspRange = {65535: 0x0A}
        f['post'].formatType = 2.0; f['post'].extraNames = []; f['post'].mapping = {}
        f.flavor = None; p = os.path.join(out, ps+'.ttf'); f.save(p); print(p, len(names), 'drawn', len(kern), 'kern')

    def kern(s):
        r = {}
        for lk in s.f['GPOS'].table.LookupList.Lookup:
            for st in lk.SubTable:
                if st.LookupType == 9: st = st.ExtSubTable
                if st.LookupType != 2: continue
                here = {}
                if st.Format == 1:
                    for g, ps in zip(st.Coverage.glyphs, st.PairSet):
                        for v in ps.PairValueRecord: here[g, v.SecondGlyph] = getattr(v.Value1, 'XAdvance', 0) if v.Value1 else 0
                else:
                    sec = [g for g in s.f.getGlyphOrder()]
                    for g in st.Coverage.glyphs:
                        rec = st.Class1Record[st.ClassDef1.classDefs.get(g, 0)]
                        for h in sec:
                            c = st.ClassDef2.classDefs.get(h, 0); v = rec.Class2Record[c].Value1
                            v = getattr(v, 'XAdvance', 0) if v else 0
                            if c and v: here[g, h] = v
                for k, v in here.items(): r.setdefault(k, v)
        return r

if __name__ == '__main__':
    os.makedirs(sys.argv[2], exist_ok=True)
    for w in STYLES: Build(os.path.join(sys.argv[1], 'aileron-latin-%d-normal.woff' % w), w).run(w, sys.argv[2])
