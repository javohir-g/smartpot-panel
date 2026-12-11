














import json, math, os, re, sys
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import distance_transform_edt

DCOLS, DROWS = 60, 60        
COLS, ROWS = 56, 56          
PITCH, LED = 3, 3            
AREA_X, AREA_Y, AREA_W, AREA_H = 0, 0, 170, 170   
YSHIFT = 1.5                 
SS = 8                       
CX = DCOLS / 2               
EX, EY = 13.5, 28            
EW, EH = 13, 21              
BY = 12.5                    
MY = 48                      
STROKE = 3.0                 
FISHEYE_K = 0.50             
FISH_SRC = 1.15              
SDF_N = 72                   
SDF_Q = 32                   


def fisheye_cell(c, r):
    """Прямоугольник клетки (c, r) на экране с учётом рыбьего глаза: x, y, w, h (px).
    Та же формула в src/emotions.cpp, tools/emotions_preview.html и web/panel.html."""
    W, H = AREA_W, AREA_H     
    x0, y0 = (W - COLS * PITCH) / 2, (H - ROWS * PITCH) / 2
    hw, hh = COLS * PITCH / 2, ROWS * PITCH / 2
    def m(bx, by):
        u, v = (bx - W / 2) / hw, (by - H / 2) / hh
        g = (1 + FISHEYE_K) / (1 + FISHEYE_K * (u * u + v * v))
        return W / 2 + (bx - W / 2) * g, H / 2 + (by - H / 2) * g
    bx = lambda cc: x0 + cc * PITCH
    by = lambda rr: y0 + rr * PITCH
    
    xl = math.floor(m(bx(c), by(r + 0.5))[0] + 0.5); xr = math.floor(m(bx(c + 1), by(r + 0.5))[0] + 0.5)
    yt = math.floor(m(bx(c + 0.5), by(r))[1] + 0.5); yb = math.floor(m(bx(c + 0.5), by(r + 1))[1] + 0.5)
    return xl, yt, max(1, xr - xl - (PITCH - LED)), max(1, yb - yt - (PITCH - LED))


class Canvas:
    """Растр для LED-матрицы и поля расстояний + запись фигур (ops) для web/face.js.
    ox — сдвиг рисунка по x (кадр «дрожи»)."""
    def __init__(self, ox=0):
        self.im = Image.new("L", (DCOLS * SS, DROWS * SS), 0)
        self.d = ImageDraw.Draw(self.im)
        self.ox, self.ops = ox, []

    def p(self, x, y):
        return ((x + self.ox) * SS, (y - YSHIFT) * SS)

    def q(self, x, y):                 
        return [round(x + self.ox, 2), round(y - YSHIFT, 2)]

    
    def rect(self, x0, y0, x1, y1, r=0, on=True):
        col = 255 if on else 0
        self.ops.append(["r", *self.q(x0, y0), *self.q(x1, y1), round(r, 2), int(on)])
        if r: self.d.rounded_rectangle([*self.p(x0, y0), *self.p(x1, y1)], radius=r * SS, fill=col)
        else: self.d.rectangle([*self.p(x0, y0), *self.p(x1, y1)], fill=col)

    def oval(self, cx, cy, rx, ry, on=True, rec=True):
        if rec: self.ops.append(["o", *self.q(cx, cy), round(rx, 2), round(ry, 2), int(on)])
        self.d.ellipse([*self.p(cx - rx, cy - ry), *self.p(cx + rx, cy + ry)], fill=255 if on else 0)

    def poly(self, pts, on=True):
        self.ops.append(["p", [self.q(x, y) for x, y in pts], int(on)])
        self.d.polygon([self.p(x, y) for x, y in pts], fill=255 if on else 0)

    
    def line(self, pts, w=STROKE, on=True):
        col = 255 if on else 0
        self.ops.append(["l", [self.q(x, y) for x, y in pts], round(w, 2), int(on)])
        self.d.line([self.p(x, y) for x, y in pts], fill=col, width=round(w * SS), joint="curve")
        for x, y in pts:
            self.oval(x, y, w / 2, w / 2, on, rec=False)

    def arc(self, cx, cy, rx, ry, a0, a1, w=STROKE, on=True):
        """Дуга эллипса. Углы в градусах: 0 — вправо, 90 — вниз."""
        n = max(8, int(abs(a1 - a0) / 6))
        pts = [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
                cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
        self.line(pts, w, on)

    def chord(self, x0, y0, x1, y1, on=True):
        """Нижняя половина эллипса в рамке (рот «D»)."""
        self.ops.append(["c", *self.q(x0, y0), *self.q(x1, y1), int(on)])
        self.d.chord([*self.p(x0, y0), *self.p(x1, y1)], 0, 180, fill=255 if on else 0)

    def ring(self, cx, cy, rx, ry, w=STROKE):
        self.oval(cx, cy, rx, ry)
        self.oval(cx, cy, rx - w, ry - w, on=False)

    def heart(self, cx, cy, s, on=True):
        """Сердце шириной ~2s с центром (cx, cy)."""
        r = s * 0.52
        self.oval(cx - r * 0.95, cy - s * 0.25, r, r, on)
        self.oval(cx + r * 0.95, cy - s * 0.25, r, r, on)
        self.poly([(cx - s * 0.98, cy - s * 0.1), (cx + s * 0.98, cy - s * 0.1), (cx, cy + s * 0.95)], on)

    def star(self, cx, cy, r, on=True):
        """Пятиконечная звезда, внутренний радиус — 0.45 внешнего."""
        self.poly([(cx + (r if i % 2 == 0 else r * 0.45) * math.cos(-math.pi / 2 + i * math.pi / 5),
                    cy + (r if i % 2 == 0 else r * 0.45) * math.sin(-math.pi / 2 + i * math.pi / 5)) for i in range(10)], on)

    def drop(self, cx, cy, r, on=True):
        """Капля острым концом вверх."""
        self.oval(cx, cy, r, r, on)
        self.poly([(cx - r * 0.92, cy - r * 0.35), (cx + r * 0.92, cy - r * 0.35), (cx, cy - r * 2.3)], on)

    def sdf(self):
        """Знаковое расстояние до края (минус — внутри) в узлах SDF_N x SDF_N, в 1/SDF_Q клетки."""
        m = np.array(self.im) >= 128
        inside, outside = distance_transform_edt(m), distance_transform_edt(~m)
        sd = np.where(m, -(inside - 0.5), outside - 0.5)            
        cell = DCOLS * SS / SDF_N
        idx = np.clip(np.round((np.arange(SDF_N) + 0.5) * cell - 0.5).astype(int), 0, DCOLS * SS - 1)
        v = sd[np.ix_(idx, idx)] / cell * SDF_Q
        return np.clip(np.round(v), -127, 127).astype(np.int8)

    def rows(self):
        
        n = round(COLS / FISH_SRC)
        small = Image.new("L", (COLS, ROWS), 0)
        small.paste(self.im.resize((n, n), Image.BOX), ((COLS - n) // 2, (ROWS - n) // 2))
        px = small.load()
        return ["".join("#" if px[c, r] >= 105 else "." for c in range(COLS)) for r in range(ROWS)]



def eye_pos(side):                      
    return CX + side * EX

def eyes(c, blink=False, h=EH, w=EW, y=EY, dx=0):
    for s in (-1, 1):
        x = eye_pos(s) + dx
        if blink: c.rect(x - w / 2 - 0.5, y + 1, x + w / 2 + 0.5, y + 4.5, 1.5)
        else:
            c.rect(x - w / 2, y - h / 2, x + w / 2, y + h / 2, min(w, h) / 2 - 0.5)
            if w >= 9 and h >= 11:                                  
                bx, by = round(x - w / 2) + 2.5, round(y - h / 2) + 3
                c.rect(bx, by, bx + 3.5, by + 4, on=False)

def happy_eye(c, s, y=EY + 2):          
    c.arc(eye_pos(s), y + 4, 7, 7.5, 200, 340)

def closed_eye(c, s, y=EY + 2):         
    c.arc(eye_pos(s), y - 4, 7, 6, 25, 155)

def brow(c, s, inner_dy, outer_dy, y=BY, w=STROKE):
    """Бровь: inner/outer — смещение концов по y (минус — выше)."""
    x = eye_pos(s)
    c.line([(x - s * 6, y + inner_dy), (x + s * 6, y + outer_dy)], w)

def soft_brows(c, y=BY - 1):
    for s in (-1, 1): c.arc(eye_pos(s), y + 3.5, 7, 3.5, 215, 325)

def smile(c, w=13, depth=7, y=MY - 4.5):
    c.arc(CX, y, w, depth, 20, 160)

def frown(c, w=11, depth=5.5, y=MY + 3.5):
    c.arc(CX, y, w, depth, 200, 340)



def f_smile(c, blink=False):
    soft_brows(c); eyes(c, blink); smile(c)

def f_content(c, blink=False):
    for s in (-1, 1): happy_eye(c, s)
    smile(c, w=7.5, depth=4.5)

def f_wink(c, blink=False):
    soft_brows(c)
    happy_eye(c, -1)
    x = eye_pos(1); c.rect(x - EW / 2, EY - EH / 2, x + EW / 2, EY + EH / 2, EW / 2 - 0.5)
    c.chord(CX - 9, MY - 12, CX + 9, MY + 6)   
    c.oval(CX, MY + 2.6, 4.5, 2.4, on=False)                        
    c.oval(CX, MY + 3.4, 3.5, 1.6)

def f_think(c, blink=False):
    brow(c, -1, 0, 0)                                               
    c.arc(eye_pos(1), BY + 1, 6, 4, 200, 340)                        
    eyes(c, blink, dx=2, y=EY - 1)                                   
    c.line([(CX - 3, MY + 1), (CX + 7, MY - 1.5)])                   
    for i, (x, y) in enumerate([(CX + 18, MY - 3), (CX + 22, MY - 9), (CX + 25.5, MY - 16)]):
        c.oval(x, y, 1.2 + i * 0.7, 1.2 + i * 0.7)                   

def f_sad(c, blink=False):
    for s in (-1, 1): brow(c, s, -3, 1.5, y=BY + 2)                 
    eyes(c, blink, h=EH - 2, y=EY + 2)
    frown(c)
    if not blink: c.drop(eye_pos(1) + 5, EY + 15, 2)                

def f_laugh(c, blink=False):
    for s in (-1, 1): happy_eye(c, s, y=EY)
    c.chord(CX - 11, MY - 17, CX + 11, MY + 6)  
    c.chord(CX - 8.5, MY - 10, CX + 8.5, MY + 3, on=False)
    c.oval(CX, MY + 2, 5, 2.6)                                       

def f_uneasy(c, blink=False):
    for s in (-1, 1): brow(c, s, 0, 0)
    eyes(c, blink)
    c.line([(CX - 10 + i * 4, MY - (2.6 if i % 2 else 0)) for i in range(6)])   
    c.drop(eye_pos(1) + 11, EY - 4, 2.4)                             

def f_angry(c, blink=False):
    eyes(c, blink, h=EH - 1, y=EY + 2)
    for s in (-1, 1):                                                
        x = eye_pos(s); xi, xo = x - s * 7.5, x + s * 7.5
        c.poly([(xi, 14), (xo, 10), (xo, 21.5), (xi, 28)], on=False)
        c.line([(x - s * 6, 24.5), (x + s * 6, 19)], 2.8)
    c.rect(CX - 8, MY - 2, CX + 8, MY + 5, 2)                        
    c.rect(CX - 6, MY, CX + 6, MY + 3, on=False)
    for x in (-3, 1.5):
        c.rect(CX + x, MY - 0.5, CX + x + 1.5, MY + 3.5)

def f_chatter(c, blink=False):
    for s in (-1, 1):                                                
        x = eye_pos(s)
        c.line([(x - s * 4, EY - 5), (x + s * 3.5, EY), (x - s * 4, EY + 5)])
    c.rect(CX - 9, MY - 3, CX + 9, MY + 5, 2)                        
    c.rect(CX - 7, MY - 1, CX + 7, MY + 3, on=False)
    c.rect(CX - 7, MY + 0.4, CX + 7, MY + 1.6)
    for x in (-3.5, 0, 3.5):
        c.rect(CX + x - 0.7, MY - 1, CX + x + 0.7, MY + 3)

def f_smirk(c, blink=False):
    eyes(c, blink, h=EH - 3, y=EY + 2)
    for s in (-1, 1):                                                
        x = eye_pos(s)
        c.rect(x - 7, EY - 10, x + 7, EY + 1, on=False)
        c.line([(x - 6.5, EY + 1.2), (x + 6.5, EY + 1.2)])
    c.arc(CX + 1.5, MY - 4, 8, 4.5, 30, 130)                         
    c.line([(CX + 8.5, MY - 2), (CX + 10.5, MY - 5)])

def shades_base(c):
    for s in (-1, 1):
        x = eye_pos(s)
        c.poly([(x - 9, 19), (x + 9, 19), (x + 8, 28), (x + 4, 33), (x - 4, 33), (x - 8, 28)])
        c.line([(x - 5, 22), (x - 2, 22)], 1.6, on=False)           
    c.rect(CX - 7, 19, CX + 7, 21.8)                                 
    c.rect(2, 19, 10, 21.8); c.rect(DCOLS - 10, 19, DCOLS - 2, 21.8)

def f_shades(c, blink=False):
    shades_base(c)
    c.line([(CX - 6.5, MY), (CX + 6.5, MY)])

def f_shades_brow(c, blink=False):
    shades_base(c)
    c.arc(eye_pos(1), 13, 6, 3.5, 200, 340)                          
    c.arc(CX, MY - 3.5, 7, 4, 20, 160)

def f_flat(c, blink=False):
    for s in (-1, 1): brow(c, s, 0, 0)
    eyes(c, blink)
    c.line([(CX - 8, MY), (CX + 8, MY)])

def f_shock(c, blink=False):
    for s in (-1, 1): c.arc(eye_pos(s), BY + 1, 6, 4, 205, 335)
    for s in (-1, 1):
        x = eye_pos(s)
        if blink: c.rect(x - 6, EY + 1, x + 6, EY + 4.5, 1.5)
        else:
            c.ring(x, EY + 1, 7, 8.5)
            c.rect(x - 1.5, EY - 0.5, x + 1.5, EY + 2.5)              
    c.ring(CX, MY + 1, 4.5, 6)                                       

def f_sleep(c, blink=False, z=0):
    for s in (-1, 1): closed_eye(c, s)
    c.oval(CX, MY - 1, 4.5, 3.6)
    zs = [(38, 12, 8), (48, 1, 11)] if z == 0 else [(39, 10, 8), (48, 0, 11)]
    for x, y, n in zs:                                               
        c.rect(x, y, x + n, y + 2); c.rect(x, y + n - 2, x + n, y + n)
        c.line([(x + n - 1, y + 2), (x + 1, y + n - 2)], 2)

def f_sleep2(c, blink=False):
    f_sleep(c, z=1)

def f_dead(c, blink=False):
    for s in (-1, 1):
        x = eye_pos(s)
        c.line([(x - 4.5, EY - 4.5), (x + 4.5, EY + 4.5)]); c.line([(x - 4.5, EY + 4.5), (x + 4.5, EY - 4.5)])
    c.line([(CX - 8, MY), (CX + 8, MY)])
    c.rect(CX + 1.5, MY, CX + 6.5, MY + 5, 2.5)                      

def f_kiss(c, blink=False):
    for s in (-1, 1): happy_eye(c, s)
    c.arc(CX - 1, MY - 5, 4.5, 3.6, 270, 450)                        
    c.arc(CX - 1, MY + 2.2, 4.5, 3.6, 270, 450)
    c.heart(CX + 19, 11, 6.5)

def f_heart(c, blink=False):
    c.heart(CX, 32, 24)
    c.heart(CX, 32, 17, on=False)                                    
    c.heart(CX, 31.5, 8.5)                                           



def f_look(c, blink=False, dx=0):
    soft_brows(c); eyes(c, blink, dx=dx); smile(c, w=9, depth=5)

def f_look_l(c, blink=False): f_look(c, blink, -4.5)
def f_look_r(c, blink=False): f_look(c, blink, 4.5)

def f_yawn(c, blink=False, big=True):
    soft_brows(c, y=BY - 2.5)                                        
    for s in (-1, 1): closed_eye(c, s, y=EY + 4)
    rx, ry = (6.5, 8.5) if big else (4.5, 5.5)
    c.oval(CX, MY + 1, rx, ry); c.oval(CX, MY + 1, rx - 2.6, ry - 2.6, on=False)

def f_yawn_s(c, blink=False): f_yawn(c, blink, big=False)

def f_sneeze_pre(c, blink=False):                                    
    for s in (-1, 1): c.arc(eye_pos(s), BY, 6, 4, 205, 335)          
    for s in (-1, 1): c.rect(eye_pos(s) - 6, EY + 2, eye_pos(s) + 6, EY + 6, 2)   
    c.ring(CX, MY, 3.2, 4.2, 2.4)

def f_sneeze(c, blink=False):                                        
    for s in (-1, 1):
        x = eye_pos(s)
        c.line([(x - s * 4, EY - 5), (x + s * 3.5, EY), (x - s * 4, EY + 5)])
    c.chord(CX - 10, MY - 14, CX + 10, MY + 6)
    for x, y, r in [(CX - 16, MY - 2, 1.4), (CX - 19, MY + 3, 1.1), (CX + 16, MY - 2, 1.4), (CX + 19, MY + 3, 1.1), (CX, MY + 9, 1.2)]:
        c.oval(x, y, r, r)                                           

def spiral(c, x, y, rmax, rot):
    turns = 2.2; n = 44
    pts = [(x + rmax * (i / n) * math.cos(math.radians(rot + 360 * turns * i / n)),
            y + rmax * (i / n) * math.sin(math.radians(rot + 360 * turns * i / n))) for i in range(n + 1)]
    c.line(pts, 2.2)

def f_dizzy(c, blink=False, rot=0):
    for s in (-1, 1): spiral(c, eye_pos(s), EY, 7.5, rot if s < 0 else -rot)
    c.line([(CX - 9 + i * 1.5, MY + 1.6 * math.sin(i * 0.9)) for i in range(13)], 2.6)   

def f_dizzy1(c, blink=False): f_dizzy(c, blink, 0)
def f_dizzy2(c, blink=False): f_dizzy(c, blink, 180)

def note(c, x, y):
    c.oval(x, y + 11, 3.6, 2.8)
    c.line([(x + 3, y + 11), (x + 3, y)], 2.4)
    c.line([(x + 3, y), (x + 7.5, y + 3.5)], 2.4)

def f_sing(c, blink=False, k=0):
    for s in (-1, 1): happy_eye(c, s)
    c.ring(CX, MY - 1, 3.6 if k == 0 else 3.0, 4.6 if k == 0 else 3.6, 2.4)
    if k == 0: note(c, CX + 13, 5)
    else: note(c, CX - 19, 7)

def f_sing1(c, blink=False): f_sing(c, blink, 0)
def f_sing2(c, blink=False): f_sing(c, blink, 1)

def f_stars(c, blink=False):
    for s in (-1, 1): c.star(eye_pos(s), EY, 9.5)
    c.chord(CX - 9, MY - 12, CX + 9, MY + 6)


ART = {
    "smile": f_smile, "content": f_content, "wink": f_wink, "think": f_think, "sad": f_sad,
    "laugh": f_laugh, "uneasy": f_uneasy, "angry": f_angry, "chatter": f_chatter, "smirk": f_smirk,
    "shades": f_shades, "shades_brow": f_shades_brow, "flat": f_flat, "shock": f_shock,
    "sleep": f_sleep, "sleep2": f_sleep2, "dead": f_dead, "kiss": f_kiss, "heart": f_heart,
    "look_l": f_look_l, "look_r": f_look_r, "yawn": f_yawn, "yawn_s": f_yawn_s,
    "sneeze_pre": f_sneeze_pre, "sneeze": f_sneeze, "dizzy1": f_dizzy1, "dizzy2": f_dizzy2,
    "sing1": f_sing1, "sing2": f_sing2, "stars": f_stars,
}






MOTION = {
    "HAPPY":      ("sin", 1.4, 2600,   "bounce", 1.0, 1300),   
    "LOVE":       ("none", 0, 0,       "bounce", 1.0, 700),    
    "NEUTRAL":    ("sin", 2.0, 5000,   "none", 0, 0),          
    "THIRSTY":    ("sin", 0.8, 4000,   "nod", 1.0, 3000),      
    "DRINKING":   ("none", 0, 0,       "nod", 1.4, 600),       
    "TOO_WET":    ("sin", 1.3, 900,    "none", 0, 0),          
    "HOT":        ("jitter", 1.0, 140, "none", 0, 0),          
    "COLD":       ("none", 0, 0,       "jitter", 1.0, 110),    
    "DARK":       ("sin", 1.4, 3500,   "none", 0, 0),          
    "TOO_BRIGHT": ("none", 0, 0,       "nod", 1.4, 600),       
    "DRY_AIR":    ("none", 0, 0,       "sin", 0.8, 3500),      
    "TANK_EMPTY": ("none", 0, 0,       "bounce", 2.0, 900),    
    "SLEEP":      ("none", 0, 0,       "sin", 1.0, 3200),      
    "ERROR":      ("jitter", 1.0, 260, "none", 0, 0),          
    "HELLO":      ("sin", 2.0, 1200,   "bounce", 1.0, 600),    
}
MOTION_KINDS = ["none", "sin", "bounce", "nod", "jitter"]


GREEN, PINK, BLUE, ICE, RED, ORANGE, YELLOW, VIOLET, WHITE = \
    (80, 255, 120), (255, 90, 205), (70, 165, 255), (130, 215, 255), (255, 70, 55), \
    (255, 150, 45), (255, 210, 50), (175, 130, 255), (225, 232, 245)
COLORS = {
    "HAPPY": GREEN, "LOVE": PINK, "NEUTRAL": BLUE, "THIRSTY": BLUE, "DRINKING": GREEN, "TOO_WET": ORANGE,
    "HOT": RED, "COLD": ICE, "DARK": VIOLET, "TOO_BRIGHT": YELLOW, "DRY_AIR": WHITE, "TANK_EMPTY": WHITE,
    "SLEEP": BLUE, "ERROR": RED, "HELLO": GREEN,
}

COLORS = {k: (255, 255, 255) for k in COLORS}

MOODS = [
    ("HAPPY",      ["smile"],                 1000, True),
    ("LOVE",       ["heart", "kiss"],          700, False),
    ("NEUTRAL",    ["think"],                 1000, True),
    ("THIRSTY",    ["sad"],                   1000, True),
    ("DRINKING",   ["laugh"],                 1000, False),
    ("TOO_WET",    ["uneasy"],                1000, True),
    ("HOT",        ["angry"],                 1000, True),
    ("COLD",       ["chatter", "chatter>"],    120, False),
    ("DARK",       ["smirk"],                 1000, True),
    ("TOO_BRIGHT", ["shades", "shades_brow"], 1200, False),
    ("DRY_AIR",    ["flat"],                  1000, True),
    ("TANK_EMPTY", ["shock"],                 1000, True),
    ("SLEEP",      ["sleep", "sleep2"],        900, False),
    ("ERROR",      ["dead"],                  1000, False),
    ("HELLO",      ["content", "wink"],        600, False),
]





GAG_MOODS = ["HAPPY", "NEUTRAL", "DARK", "DRY_AIR"]
GAG_EVERY_S = (15, 40)                        
_DIZ = ("sin", 2.0, 880, "none", 0, 0)
_SING = ("sin", 1.2, 900, "bounce", 0.8, 450)
GAGS = [
    ("LOOK",     [("smile", 250, None), ("look_l", 900, None), ("look_r", 900, None), ("smile", 300, None)]),
    ("WINK",     [("wink", 900, ("none", 0, 0, "bounce", 1.0, 450))]),
    ("YAWN",     [("yawn_s", 350, None), ("yawn", 1500, ("none", 0, 0, "sin", 0.6, 3000)), ("yawn_s", 300, None),
                  ("content", 600, None)]),
    ("SNEEZE",   [("sneeze_pre", 900, ("none", 0, 0, "sin", 0.7, 1800)), ("sneeze", 450, ("jitter", 1.0, 70, "nod", 1.5, 450)),
                  ("content", 700, None)]),
    ("DIZZY",    [("dizzy1", 220, _DIZ), ("dizzy2", 220, _DIZ)] * 5),
    ("SING",     [("sing1", 450, _SING), ("sing2", 450, _SING)] * 3),
    ("STARS",    [("stars", 1600, ("none", 0, 0, "bounce", 1.5, 400))]),
    ("LAUGH",    [("laugh", 1600, ("none", 0, 0, "nod", 1.2, 280))]),
    ("KISS",     [("kiss", 1400, ("none", 0, 0, "bounce", 1.0, 700))]),
    ("SURPRISE", [("shock", 900, ("none", 0, 0, "bounce", 2.0, 900)), ("smile", 250, None)]),
]
NO_MOTION = ("none", 0, 0, "none", 0, 0)


CELL_D = DCOLS / COLS                         

def render(name, blink=False):
    """Кадр: строки LED-матрицы, поле расстояний, фигуры. «>» в конце — сдвиг на клетку вправо."""
    shift = name.endswith(">")
    c = Canvas(CELL_D if shift else 0)
    ART[name[:-1] if shift else name](c, blink)
    rows = shifted(Canvas_rows(name[:-1], blink), 1) if shift else c.rows()
    return rows, c.sdf(), c.ops

def Canvas_rows(name, blink):                
    c = Canvas(); ART[name](c, blink); return c.rows()

def shifted(rows, dx):
    return [("." * dx + r)[:COLS] if dx > 0 else (r[-dx:] + "." * -dx) for r in rows]

frames, index = [], {}
def frame_id(name):
    if name not in index:
        index[name] = len(frames); frames.append((name, *render(name)))
    return index[name]

moods = []
for mid, fr, ms, bl in MOODS:
    ids = [frame_id(n) for n in fr]
    bid = 255
    if bl:
        b = render(fr[0], blink=True)
        if b[0] != frames[ids[0]][1]:
            bid = len(frames); frames.append((fr[0] + " (моргает)", *b))
    moods.append((mid, ids, ms, bid))

gags = [(gid, [(frame_id(n), ms, mo or NO_MOTION) for n, ms, mo in steps]) for gid, steps in GAGS]

def bits(rows):
    assert len(rows) == ROWS and all(len(r) == COLS for r in rows)
    return [sum(1 << c for c, ch in enumerate(r) if ch == "#") for r in rows]

def fish_lut(n=1024):
    """Таблица «рыбьего глаза» как в прошивке: по r^2 (Q4, шаг 4096) -> inv (во сколько раз
    ближе к центру брать точку рисунка) и mag (местное увеличение). inv = 0 — за краем линзы."""
    K, R = FISHEYE_K, AREA_W * 16 / 2
    fwd = lambda b: b * (1 + K) / (1 + K * b * b)
    b_max = min(1 / math.sqrt(K), 3.0) if K > 0 else 3.0
    inv, mag = [], []
    for i in range(n):
        o = math.sqrt((i + 0.5) * 4096) / R
        if K <= 0: inv.append(round(4096 * FISH_SRC)); mag.append(round(256 / FISH_SRC)); continue
        if o >= fwd(b_max): inv.append(0); mag.append(256); continue
        lo, hi = 0.0, b_max
        for _ in range(40):
            m = (lo + hi) / 2
            lo, hi = (m, hi) if fwd(m) < o else (lo, m)
        b = (lo + hi) / 2
        inv.append(round(b / o * FISH_SRC * 4096)); mag.append(round((1 + K) / (1 + K * b * b) / FISH_SRC * 256))
    return inv, mag

GLOW_PX = 2.6                
GLOW_MAX = 120               
GLOW_D_MAX = 100             

def glow_lut():
    """Яркость свечения по расстоянию от края, шаг 1/16 px, до 10 px (как в прошивке)."""
    return [0 if i >= 150 else round(GLOW_MAX * math.exp(-(i / 16) / GLOW_PX)) for i in range(160)]

def palette(rgb):
    """Яркость 0..255 -> цвет: тёмный оттенок -> чистый цвет -> ядро линии светлее (неон)."""
    out = []
    for i in range(256):
        t = i / 255; wh = max(0.0, (t - 0.75) / 0.25) * 0.3
        out.append(tuple(round(min(255, ch * t + (255 - ch * t) * wh)) for ch in rgb))
    return out

def smooth_image(sdf, dx=0, dy=0):
    """Гладкое лицо 170x170 так же, как рисует прошивка (drawMood при FACE_STYLE_PIXEL=0)."""
    inv, mag = fish_lut()
    inv, mag = np.array(inv), np.array(mag)
    W = AREA_W; c = W * 16 // 2
    y, x = np.mgrid[0:W, 0:W]
    ox, oy = x * 16 + 8 - c, y * 16 + 8 - c
    idx = np.minimum((ox * ox + oy * oy) >> 12, len(inv) - 1)
    sx = c + ((ox * inv[idx]) >> 12) - dx; sy = c + ((oy * inv[idx]) >> 12) - dy
    um = round(16 * SDF_N / W * 256)
    u, v = ((sx * um) >> 8) - 128, ((sy * um) >> 8) - 128
    iu, iv, fu, fv = u >> 8, v >> 8, u & 255, v & 255
    ok = (iu >= 0) & (iv >= 0) & (iu < SDF_N - 1) & (iv < SDF_N - 1) & (inv[idx] > 0)
    iu, iv = np.clip(iu, 0, SDF_N - 2), np.clip(iv, 0, SDF_N - 2)
    f = sdf.astype(np.int32)
    A, B, C, D = f[iv, iu], f[iv, iu + 1], f[iv + 1, iu], f[iv + 1, iu + 1]
    top = A * 256 + (B - A) * fu; bot = C * 256 + (D - C) * fu
    d = top + (((bot - top) * fv) >> 8)
    dpx = ((d * W) // (SDF_Q * SDF_N) * mag[idx]) >> 8
    cov = np.clip(128 - dpx, 0, 255)
    gl = np.where(d < GLOW_D_MAX * 256, np.array(glow_lut())[np.clip(dpx >> 4, 0, 159)], 0)
    return np.where(ok, np.maximum(cov, gl), 0).astype(np.uint8)

cfg = open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "include", "config.h"), encoding="utf-8").read()
PIXEL = bool(int(re.search(r"#define FACE_STYLE_PIXEL (\d)", cfg).group(1)))   

def led_image(rows, rgb=(255, 255, 255)):
    """LED-матрица 170x170 с «рыбьим глазом», как рисует прошивка при FACE_STYLE_PIXEL=1."""
    im = Image.new("RGB", (AREA_W, AREA_H), 0); d = ImageDraw.Draw(im)
    for r, row in enumerate(rows):
        for col, v in enumerate(row):
            if v == "#":
                x, y, w, hh = fisheye_cell(col, r)
                d.rectangle([x, y, x + w - 1, y + hh - 1], fill=rgb)
    return im

if "--sheet" in sys.argv:                     
    out = sys.argv[sys.argv.index("--sheet") + 1]
    per, cw, ch = 6, AREA_W, AREA_H
    sheet = Image.new("RGB", (per * (cw + 10), ((len(frames) + per - 1) // per) * (ch + 24)), (40, 40, 40))
    d = ImageDraw.Draw(sheet)
    color_of = {}
    for mid, ids, ms, bid in moods:
        for k in ids + ([bid] if bid != 255 else []): color_of.setdefault(k, COLORS[mid])
    for i, (name, rows, sdf, ops) in enumerate(frames):
        ox, oy = (i % per) * (cw + 10), (i // per) * (ch + 24)
        if PIXEL: sheet.paste(led_image(rows, color_of.get(i, (255, 255, 255))), (ox, oy))
        else:
            pal = np.array(palette(color_of.get(i, (255, 255, 255))), dtype=np.uint8)
            sheet.paste(Image.fromarray(pal[smooth_image(sdf)], "RGB"), (ox, oy))
        d.text((ox + 4, oy + ch + 4), f"{i}: {name}", fill=(220, 220, 220))
    sheet.save(out)

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(here)
RT = "uint32_t" if COLS <= 32 else "uint64_t"
HEXW = (COLS + 3) // 4

h = ["// Сгенерировано tools/gen_faces.py — не править вручную.", "#pragma once", "#include <stdint.h>", "",
     f"#define FACE_COLS {COLS}", f"#define FACE_ROWS {ROWS}", f"#define FACE_FRAME_COUNT {len(frames)}",
     f"#define FACE_PITCH {PITCH}", f"#define FACE_LED {LED}",
     f"typedef {RT} face_row_t;", "",
     "#if FACE_STYLE_PIXEL",
     "// Кадры LED-матрицы: по строке на face_row_t, бит c = столбец c",
     "static const face_row_t FACE_FRAMES[FACE_FRAME_COUNT][FACE_ROWS] = {"]
for name, rows, sdf, ops in frames:
    h.append("  {" + ", ".join(f"0x{v:0{HEXW}X}" + ("ull" if RT == "uint64_t" else "") for v in bits(rows)) + f"}},  // {name}")
h += ["};", "#else",
      f"// Гладкие кадры: знаковое расстояние до края фигур (минус — внутри) в узлах {SDF_N}x{SDF_N}",
      f"// квадрата лица, в 1/{SDF_Q} клетки. Узел i — центр клетки i.",
      f"#define FACE_SDF_N {SDF_N}", f"#define FACE_SDF_Q {SDF_Q}",
      "static const int8_t FACE_SDF[FACE_FRAME_COUNT][FACE_SDF_N * FACE_SDF_N] = {"]
for name, rows, sdf, ops in frames:
    flat = sdf.flatten().tolist()
    h.append(f"  {{  // {name}")
    for k in range(0, len(flat), 36):
        h.append("    " + ",".join(str(v) for v in flat[k:k + 36]) + ",")
    h.append("  },")
h += ["};", "#endif", "", "struct FaceAnim { uint8_t count; uint8_t frames[4]; uint16_t frameMs; uint8_t blinkFrame; };",
      "// По эмоциям в порядке enum Mood; blinkFrame = 255 — не моргает",
      "static const FaceAnim FACE_ANIMS[] = {"]
for mid, ids, ms, bid in moods:
    fr = ", ".join(str(i) for i in (ids + [0] * 4)[:4])
    h.append(f"  {{{len(ids)}, {{{fr}}}, {ms}, {bid}}},  // {mid}")
h.append("};")
inv, mag = fish_lut()
h += ["", "// Цвет неона по эмоциям (RGB), порядок — enum Mood",
      "static const uint8_t FACE_COLOR[][3] = {"]
for mid, *_ in MOODS:
    h.append("  {%d, %d, %d},  // %s" % (*COLORS[mid], mid))
h += ["};", f"#define FACE_GLOW_N 160", f"#define FACE_GLOW_D_MAX {GLOW_D_MAX}",
      "// Свечение вокруг линий: яркость по расстоянию от края, шаг 1/16 px",
      "static const uint8_t FACE_GLOW[FACE_GLOW_N] = {" + ",".join(map(str, glow_lut())) + "};"]
h += ["", f"#define FACE_FISHEYE_K {FISHEYE_K:.3f}f",
      "#if !FACE_STYLE_PIXEL",
      "// «Рыбий глаз» гладкого лица: индекс = (dx^2 + dy^2) >> 12, dx/dy — от центра в 1/16 px.",
      "// inv (Q12) — во сколько раз ближе к центру брать точку рисунка (0 — за краем линзы),",
      "// mag (Q8) — местное увеличение, переводит расстояние рисунка в экранные пиксели.",
      f"#define FACE_FISH_N {len(inv)}",
      "static const uint16_t FACE_FISH_INV[FACE_FISH_N] = {" + ",".join(map(str, inv)) + "};",
      "static const uint16_t FACE_FISH_MAG[FACE_FISH_N] = {" + ",".join(map(str, mag)) + "};",
      "#endif", "",
      "enum { " + ", ".join(f"FM_{k.upper()}" for k in MOTION_KINDS) + " };",
      "// Движение лица по эмоциям: форма/амплитуда (в клетках)/период (мс) по x и по y",
      "struct FaceMotion { uint8_t kindX; float ampX; uint16_t perX; uint8_t kindY; float ampY; uint16_t perY; };",
      "static const FaceMotion FACE_MOTION[] = {"]
for mid, *_ in MOODS:
    kx, ax, px, ky, ay, py = MOTION[mid]
    h.append(f"  {{FM_{kx.upper()}, {ax:.1f}f, {px}, FM_{ky.upper()}, {ay:.1f}f, {py}}},  // {mid}")
h.append("};")
h += ["", "// Случайные анимации (tools/gen_faces.py, GAGS): шаги подряд, движение — от начала сценки",
      f"#define FACE_GAG_COUNT {len(gags)}", f"#define FACE_GAG_MIN_S {GAG_EVERY_S[0]}", f"#define FACE_GAG_MAX_S {GAG_EVERY_S[1]}",
      "#define FACE_GAG_MOOD_MASK (" + " | ".join(f"(1u << {[m for m, *_ in MOODS].index(x)})" for x in GAG_MOODS) + ")",
      "struct FaceGagStep { uint8_t frame; uint16_t ms; FaceMotion motion; };",
      "static const FaceGagStep FACE_GAG_STEPS[] = {"]
first = []
for gid, steps in gags:
    first.append(sum(len(st) for _, st in gags[:len(first)]))
    for fr, ms, (kx, ax, px, ky, ay, py) in steps:
        h.append(f"  {{{fr}, {ms}, {{FM_{kx.upper()}, {ax:.1f}f, {px}, FM_{ky.upper()}, {ay:.1f}f, {py}}}}},  // {gid}")
h += ["};", "struct FaceGag { const char* name; uint8_t first, count; };", "static const FaceGag FACE_GAGS[FACE_GAG_COUNT] = {"]
for (gid, steps), f0 in zip(gags, first):
    h.append(f'  {{"{gid}", {f0}, {len(steps)}}},')
h.append("};")
NL = chr(10)
open(os.path.join(root, "include", "faces_art.h"), "w", encoding="utf-8", newline=NL).write(NL.join(h) + NL)


js = "// Сгенерировано tools/gen_faces.py — не править вручную." + NL
js += "const FACE_D = %d, FACE_COLS = %d, FACE_FISHEYE_K = %.3f, FACE_FISH_SRC = %.3f;" % (DCOLS, COLS, FISHEYE_K, FISH_SRC) + NL
js += "const FACE_OPS = " + ("[]" if PIXEL else json.dumps([ops for _, _, _, ops in frames], separators=(",", ":"))) + ";" + NL
js += "const FACE_PIXEL = %d, FACE_PITCH = %d, FACE_LED = %d;" % (PIXEL, PITCH, LED) + NL
js += "const FACE_FRAMES = " + (json.dumps([[format(v, "x") for v in bits(rows)] for _, rows, _, _ in frames], separators=(",", ":")) if PIXEL else "[]") + ";" + NL
js += "const FACE_ANIMS = " + json.dumps([{"id": m, "frames": i, "ms": ms, "blink": b, "color": COLORS[m]} for m, i, ms, b in moods], separators=(",", ":")) + ";" + NL
js += "const FACE_GLOW_PX = %.2f, FACE_GLOW_MAX = %d;" % (GLOW_PX, GLOW_MAX) + NL
js += "const FACE_MOTION = " + json.dumps([MOTION[m] for m, *_ in MOODS], separators=(",", ":")) + ";" + NL
js += "const FACE_GAGS = " + json.dumps([{"id": g, "steps": [[f, ms, list(mo)] for f, ms, mo in st]} for g, st in gags], separators=(",", ":")) + ";" + NL
fj = os.path.join(root, "web", "face.js")
src = open(fj, encoding="utf-8").read()
src = re.sub(r"// FACES_DATA_BEGIN\n.*?// FACES_DATA_END",
             lambda m: "// FACES_DATA_BEGIN" + NL + js + "// FACES_DATA_END", src, flags=re.S)
open(fj, "w", encoding="utf-8", newline=NL).write(src)
print(f"кадров: {len(frames)}, эмоций: {len(moods)}, анимаций: {len(gags)}, face.js: {len(js) // 1024} КБ данных")
