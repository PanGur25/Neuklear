"""Puts a TrueType font into neuklear_font_data.h as the default font.

    python embed_font.py "../../resource/CC0_fonts/Dzvin Sans/DzvinSans-Regular.ttf"

Only the tables that stb_truetype reads for drawing are kept. The rest is
compressed and written as base85 text, see neuklear_font_decompress.c. Needs
nothing but Python 3. Run build.py afterwards.
"""
import os
import re
import struct
import sys

DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "neuklear_font_data.h")
TABLES = (b"cmap", b"glyf", b"head", b"hhea", b"hmtx", b"loca", b"maxp")


def strip(ttf):
    """The same font with nothing but TABLES."""
    count = struct.unpack(">H", ttf[4:6])[0]
    kept = []
    for i in range(count):
        tag, checksum, offset, size = struct.unpack(">4sIII", ttf[12 + 16*i:28 + 16*i])
        if tag in TABLES:
            kept.append((tag, checksum, ttf[offset:offset + size]))
    assert len(kept) == len(TABLES), "not a TrueType font with glyf outlines"
    power = len(kept).bit_length() - 1
    head = ttf[:4] + struct.pack(">HHHH", len(kept), 16 << power, power,
                                 16*len(kept) - (16 << power))
    body, start = b"", 12 + 16*len(kept)
    for tag, checksum, table in kept:
        head += struct.pack(">4sIII", tag, checksum, start + len(body), len(table))
        body += table + b"\0"*(-len(table) % 4)
    return head + body


def compress(d):
    """The stream that nk_decompress() reads."""
    out = bytearray(struct.pack(">IIII", 0x57BC0000, 0, len(d), 0))
    literals, seen, i = bytearray(), {}, 0

    def flush():
        while literals:
            part = bytes(literals[:2048])
            del literals[:2048]
            n = len(part)
            out.extend((bytes([0x20 + n - 1]) if n <= 32 else struct.pack(">H", 0x800 + n - 1)) + part)

    def find(i):
        """(bytes saved, length, distance) of the best repetition"""
        best = (0, 0, 0)
        for j in reversed(seen.get(d[i:i + 3], ())):
            distance, n = i - j, 3
            if distance > 0x40000:
                break
            while n < 256 and i + n < len(d) and d[j + n] == d[i + n]:
                n += 1
            if distance <= 256:
                n, cost = min(n, 128), 2
            else:
                cost = 3 if distance <= 16384 else 4
            if n - cost > best[0]:
                best = (n - cost, n, distance)
        return best

    def note(i):
        seen.setdefault(d[i:i + 3], []).append(i)

    while i < len(d):
        gain, n, distance = find(i)
        note(i)
        if gain <= 0 or (i + 1 < len(d) and find(i + 1)[0] > gain):
            literals.append(d[i])
            i += 1
            continue
        flush()
        if distance <= 256 and n <= 128:
            out += bytes([0x80 + n - 1, distance - 1])
        elif distance <= 16384:
            out += struct.pack(">HB", 0x4000 + distance - 1, n - 1)
        else:
            out += struct.pack(">I", ((0x180000 + distance - 1) << 8) | (n - 1))
        for j in range(i + 1, i + n):
            note(j)
        i += n
    flush()
    a, b = 1, 0
    for x in d:
        a = (a + x) % 65521
        b = (b + a) % 65521
    return bytes(out + b"\x05\xfa" + struct.pack(">I", b << 16 | a))


def base85(b):
    b += b"\0"*(-len(b) % 4)
    text = ""
    for (value,) in struct.iter_unpack("<I", b):
        for _ in range(5):
            value, rest = divmod(value, 85)
            text += chr(rest + (36 if rest + 35 >= 92 else 35))
    return text


def main():
    with open(sys.argv[1], "rb") as f:
        font = strip(f.read())
    text = base85(compress(font))
    # "??" would start a trigraph
    lines = [text[i:i + 140].replace("??", "?\\?").replace("??", "?\\?")
             for i in range(0, len(text), 140)]
    array = ("NK_GLOBAL const char nk_default_font_compressed_data_base85[%d+1] =\n" % len(text)
             + "\n".join('    "%s"' % line for line in lines) + ";\n")
    with open(DATA, encoding="utf-8", newline="") as f:
        data = f.read()
    data, found = re.subn(r"NK_GLOBAL const char nk_default_font_compressed_data_base85\[.*?\";\n",
                          lambda m: array, data, flags=re.S)
    assert found == 1, DATA
    with open(DATA, "w", encoding="utf-8", newline="") as f:
        f.write(data)
    print(len(font), "bytes of font,", len(text), "characters of text")


if __name__ == "__main__":
    main()
