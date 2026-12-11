



import os, struct
import matplotlib
from PIL import ImageFont

TTF = os.path.join(os.path.dirname(matplotlib.__file__), "mpl-data", "fonts", "ttf")
ASCII = "".join(chr(c) for c in range(0x21, 0x7F))
CYR = "".join(chr(c) for c in range(0x410, 0x450)) + "Ёё"
EXTRA = "°−—–«»…·•"
DIGITS = "0123456789:.,-−+%°"

FONTS = [   
    ("F_LABEL", "DejaVuSans.ttf",      13, ASCII + CYR + EXTRA),
    ("F_MID",   "DejaVuSans-Bold.ttf", 22, DIGITS + CYR + "…!?()"),
    ("F_VALUE", "DejaVuSans-Bold.ttf", 25, DIGITS + "k"),
    ("F_BIG",   "DejaVuSans-Bold.ttf", 50, DIGITS),
]


def vlw(path, size, chars):
    f = ImageFont.truetype(path, size)
    asc, desc = f.getmetrics()
    chars = sorted(set(chars), key=ord)
    head, bmp = [], b""
    for ch in chars:
        mask, (ox, oy) = f.getmask2(ch, mode="L", anchor="ls")
        w, h = mask.size
        adv = round(f.getlength(ch))
        head.append(struct.pack(">IIIIiiI", ord(ch), h, w, adv, -oy, ox, 0))
        bmp += bytes(mask)
    
    a = -f.getbbox("d", anchor="ls")[1]; d = f.getbbox("p", anchor="ls")[3]
    data = struct.pack(">IIIIII", len(chars), 11, size, 0, a, d) + b"".join(head) + bmp
    name = os.path.splitext(os.path.basename(path))[0].encode()
    data += bytes([len(name)]) + name + b"\0" + bytes([len(name)]) + name + b"\0" + b"\1"
    return data


root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = ["// Сгенерировано tools/gen_fonts.py — не править вручную.",
       "// Сглаженные шрифты DejaVu Sans (свободная лицензия Bitstream Vera / DejaVu).",
       "#pragma once", "#include <pgmspace.h>", ""]
total = 0
for var, file, size, chars in FONTS:
    data = vlw(os.path.join(TTF, file), size, chars)
    total += len(data)
    out.append(f"// {file}, {size} px, {len(set(chars))} символов, {len(data)} байт")
    out.append(f"static const uint8_t {var}[] PROGMEM = {{")
    for i in range(0, len(data), 40):
        out.append("  " + ",".join(str(b) for b in data[i:i + 40]) + ",")
    out.append("};")
    out.append("")
open(os.path.join(root, "include", "ui_fonts.h"), "w", encoding="utf-8", newline="\n").write("\n".join(out))
print(f"ui_fonts.h: {len(FONTS)} шрифта, {total // 1024} КБ")
