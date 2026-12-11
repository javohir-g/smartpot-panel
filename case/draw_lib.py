

INK, THIN, DIM_C = "#1d2430", "#5a6576", "#c2410c"
out = []
def add(s): out.append(s)

def rect(x, y, w, h, **a):
    st = " ".join(f'{k.replace("_", "-")}="{v}"' for k, v in a.items())
    add(f'<rect x="{x:.2f}" y="{y:.2f}" width="{w:.2f}" height="{h:.2f}" {st}/>')

def line(x1, y1, x2, y2, **a):
    st = " ".join(f'{k.replace("_", "-")}="{v}"' for k, v in a.items())
    add(f'<line x1="{x1:.2f}" y1="{y1:.2f}" x2="{x2:.2f}" y2="{y2:.2f}" {st}/>')

def text(x, y, s, size=12, anchor="start", color=INK, weight="normal"):
    add(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" text-anchor="{anchor}" fill="{color}" font-weight="{weight}">{s}</text>')

def poly(pts, **a):
    st = " ".join(f'{k.replace("_", "-")}="{v}"' for k, v in a.items())
    add('<polygon points="' + " ".join(f"{x:.2f},{y:.2f}" for x, y in pts) + f'" {st}/>')


class View:
    """Вид: горизонталь a, вертикаль b (b вверх, если up=True)."""
    def __init__(self, ox, oy, s, b_max, up=True):
        self.ox, self.oy, self.s, self.bm, self.up = ox, oy, s, b_max, up
    def X(self, a): return self.ox + a * self.s
    def Y(self, b): return self.oy + ((self.bm - b) if self.up else b) * self.s
    def box(self, a0, b0, a1, b1, **st):
        x0, x1 = sorted((self.X(a0), self.X(a1))); y0, y1 = sorted((self.Y(b0), self.Y(b1)))
        rect(x0, y0, x1 - x0, y1 - y0, **st)
    def ln(self, a0, b0, a1, b1, **st): line(self.X(a0), self.Y(b0), self.X(a1), self.Y(b1), **st)
    def pg(self, pts, **st): poly([(self.X(a), self.Y(b)) for a, b in pts], **st)

    def dim(self, a0, b0, a1, b1, off, label, side=1):
        """Размер между точками; off — вынос в мм (по нормали)."""
        horiz = abs(b1 - b0) < 1e-6
        if horiz:
            yb = b0 + off * side if self.up else b0 - off * side
            for a in (a0, a1): self.ln(a, b0, a, yb, stroke=DIM_C, stroke_width=0.6)
            x0, x1, y = self.X(a0), self.X(a1), self.Y(yb)
            line(x0, y, x1, y, stroke=DIM_C, stroke_width=0.8, marker_start="url(#ar)", marker_end="url(#ar)")
            text((x0 + x1) / 2, y - 4, label, 11, "middle", DIM_C)
        else:
            xb = a0 + off * side
            for b in (b0, b1): self.ln(a0, b, xb, b, stroke=DIM_C, stroke_width=0.6)
            x, y0, y1 = self.X(xb), self.Y(b0), self.Y(b1)
            line(x, y0, x, y1, stroke=DIM_C, stroke_width=0.8, marker_start="url(#ar)", marker_end="url(#ar)")
            add(f'<text x="{x - 5:.1f}" y="{(y0 + y1) / 2:.1f}" font-size="11" text-anchor="middle" fill="{DIM_C}" '
                f'transform="rotate(-90 {x - 5:.1f} {(y0 + y1) / 2:.1f})">{label}</text>')

    def callout(self, a, b, n, dx=14, dy=-14):
        x, y = self.X(a), self.Y(b)
        line(x, y, x + dx, y + dy, stroke=INK, stroke_width=0.7)
        add(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="1.8" fill="{INK}"/>')
        add(f'<circle cx="{x + dx:.1f}" cy="{y + dy:.1f}" r="8" fill="#fff" stroke="{INK}" stroke-width="0.9"/>')
        text(x + dx, y + dy + 4, str(n), 10, "middle", INK, "bold")


def title(v, s, w):
    text(v.ox + w * v.s / 2, v.oy - 40, s, 14, "middle", INK, "bold")

OUT = dict(fill="none", stroke=INK, stroke_width=1.6)
DET = dict(fill="none", stroke=INK, stroke_width=0.9)
HID = dict(fill="none", stroke=THIN, stroke_width=0.8, stroke_dasharray="4 3")
CUT = dict(fill="url(#hatch)", stroke=INK, stroke_width=1.2)


def save(path, Wd, Hd):
    """Собрать SVG со стрелками и штриховкой и записать в path."""
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{Wd}" height="{Hd}" viewBox="0 0 {Wd} {Hd}" '
           f'font-family="Segoe UI, Roboto, Arial, sans-serif">'
           '<defs>'
           f'<marker id="ar" viewBox="0 0 10 10" refX="5" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">'
           f'<path d="M0,1 L9,5 L0,9 z" fill="{DIM_C}"/></marker>'
           f'<marker id="ar2" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="8" markerHeight="8" orient="auto">'
           f'<path d="M0,1 L9,5 L0,9 z" fill="{DIM_C}"/></marker>'
           '<pattern id="hatch" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">'
           f'<rect width="6" height="6" fill="#f3f4f6"/><line x1="0" y1="0" x2="0" y2="6" stroke="{INK}" stroke-width="1"/></pattern>'
           '</defs>'
           f'<rect width="{Wd}" height="{Hd}" fill="#fff"/>' + "".join(out) + "</svg>")
    open(path, "w", encoding="utf-8").write(svg)


def legend(items, lx, ly, per_col=10, col_w=300):
    text(lx, ly - 22, "Позиции", 14, "start", INK, "bold")
    for i, s in enumerate(items):
        col, row = divmod(i, per_col)
        x, y = lx + col * col_w, ly + row * 19
        add(f'<circle cx="{x + 8}" cy="{y - 4}" r="8" fill="#fff" stroke="{INK}" stroke-width="0.9"/>')
        text(x + 8, y, str(i + 1), 10, "middle", INK, "bold")
        text(x + 22, y, s, 12)
