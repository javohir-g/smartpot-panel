



import math, os
from draw_lib import *


R = 65                  
H = 130                 
T = 2.5                 
FACET = 55              
HC = math.sqrt(R * R - FACET * FACET)     
BASE_FLOOR = 26         
FLOOR_T = 2.5
DRIP_TOP = 40           
LEDGE = 127             
FEET = 3


OFF = 9                 
INS_RT, INS_RB = 50, 44 
INS_T = 2
FLANGE = 53
SOIL = 118


PART_A = 9              
PART_T = 2


DISP_PCB = (52, 28, 3.5)
DISP_WIN = (43, 23)
DISP_Z = 92
LIGHT_Z, LIGHT_D = 116, 5
ESP = (22.5, 18)
USB_Z = 10
SENSOR = (23, 98, 1.6)

D = FACET + R           
A = lambda y: y + FACET 
CY = A(0)               

OUT = dict(fill="none", stroke=INK, stroke_width=1.6)
DET = dict(fill="none", stroke=INK, stroke_width=0.9)
HID = dict(fill="none", stroke=THIN, stroke_width=0.8, stroke_dasharray="4 3")
CUT = dict(fill="url(#hatch)", stroke=INK, stroke_width=1.2)

def feet(v, a0, a1):
    for a in (a0, a1): v.box(a, -FEET, a + 12, 0, fill="#444", stroke=INK, stroke_width=0.8)


S1 = 2.2
vf = View(70, 90, S1, H)
text(vf.X(R), vf.oy - 40, "Вид спереди", 14, "middle", INK, "bold")
vf.box(0, 0, 2 * R, H, **OUT)
for x in (-HC, HC): vf.ln(R + x, 0, R + x, H, stroke=INK, stroke_width=0.8)          
for x in (-58, -48, 48, 58): vf.ln(R + x, 0, R + x, H, stroke="#cbd2db", stroke_width=0.5)   
vf.ln(0, T, 2 * R, T, stroke=THIN, stroke_width=0.6, stroke_dasharray="2 2")       
vf.ln(0, LEDGE, 2 * R, LEDGE, stroke=THIN, stroke_width=0.6, stroke_dasharray="2 2")
feet(vf, 18, 2 * R - 30)
vf.box(R - DISP_PCB[0] / 2 + 1, DISP_Z - DISP_PCB[1] / 2 + 1, R + DISP_PCB[0] / 2 - 1, DISP_Z + DISP_PCB[1] / 2 - 1,
       fill="none", stroke=THIN, stroke_width=0.8)
vf.box(R - DISP_WIN[0] / 2, DISP_Z - DISP_WIN[1] / 2, R + DISP_WIN[0] / 2, DISP_Z + DISP_WIN[1] / 2,
       fill="#0b0f14", stroke=INK, stroke_width=1.1)
for s in (-1, 1): vf.box(R + s * 9 - 2.5, DISP_Z + 0.5, R + s * 9 + 2.5, DISP_Z + 7.5, fill="#fff", stroke="none")
add(f'<path d="M{vf.X(R - 7):.1f},{vf.Y(DISP_Z - 4):.1f} Q{vf.X(R):.1f},{vf.Y(DISP_Z - 9):.1f} '
    f'{vf.X(R + 7):.1f},{vf.Y(DISP_Z - 4):.1f}" fill="none" stroke="#fff" stroke-width="3"/>')
add(f'<circle cx="{vf.X(R):.1f}" cy="{vf.Y(LIGHT_Z):.1f}" r="{LIGHT_D / 2 * S1:.1f}" fill="#fff6c8" stroke="{INK}" stroke-width="0.9"/>')
for s in (-1, 1):                                                                   
    for z in (8, 12.5, 17, 21.5):
        vf.box(R + s * 50, z, R + s * 61, z + 2, fill="#0b0f14", stroke="none")
vf.dim(0, H, 2 * R, H, 10, f"Ø{2 * R}")
vf.dim(R - HC, 0, R + HC, 0, -14, f"грань {2 * HC:.0f}")
vf.dim(0, 0, 0, H, -10, f"{H}")
vf.dim(2 * R, 0, 2 * R, DISP_Z, 10, f"{DISP_Z}")
vf.callout(R, LIGHT_Z, 5, 22, -8)
vf.callout(R + 55, 12.5, 18, 20, -26)


vr = View(470, 90, S1, H)
text(vr.X(D / 2), vr.oy - 40, "Вид справа", 14, "middle", INK, "bold")
vr.box(0, 0, D, H, **OUT)
vr.ln(CY, 0, CY, H, stroke="#cbd2db", stroke_width=0.5)
for a in (CY - 48, CY + 48, CY - 58, CY + 58): vr.ln(a, 0, a, H, stroke="#cbd2db", stroke_width=0.5)
vr.ln(0, T, D, T, stroke=THIN, stroke_width=0.6, stroke_dasharray="2 2")
vr.ln(0, LEDGE, D, LEDGE, stroke=THIN, stroke_width=0.6, stroke_dasharray="2 2")
vr.ln(PART_A + PART_T / 2, BASE_FLOOR, PART_A + PART_T / 2, LEDGE, **HID)
vr.ln(0, BASE_FLOOR + FLOOR_T, D, BASE_FLOOR + FLOOR_T, **HID)
feet(vr, 14, D - 26)
for z in (8, 12.5, 17, 21.5): vr.box(CY - 18, z, CY + 18, z + 2, fill="#0b0f14", stroke="none")
vr.dim(0, H, D, H, 10, f"{D}")
vr.dim(D, 0, D, BASE_FLOOR, 10, f"{BASE_FLOOR}")
vr.callout(CY + 18, 17, 18, 22, -20)
text(vr.X(0), vr.Y(-FEET) + 18, "← перед", 10, "start", THIN)


vt = View(70, 560, S1, D, up=True)
text(vt.X(R), vt.oy - 34, "Вид сверху", 14, "middle", INK, "bold")
def circ_pts(rad, cx, cy, a_min=-1e9, a_max=1e9, n=180):
    pts = []
    for i in range(n + 1):
        t = 2 * math.pi * i / n
        x, a = cx + rad * math.cos(t), cy + rad * math.sin(t)
        if a_min <= a <= a_max: pts.append((x, a))
    return pts

body = [(R + x, a) for x, a in circ_pts(R, 0, CY, a_min=0)]
body.sort(key=lambda p: math.atan2(p[1] - CY, p[0] - R))
vt.pg(body, fill="none", stroke=INK, stroke_width=1.6)

lid = [(R - HC, 0), (R + HC, 0)] + [(R + x, a) for x, a in sorted(
    [(x, a) for x, a in circ_pts(R - T, 0, CY, a_min=T, a_max=PART_A + PART_T) if x > 0], key=lambda p: p[1])]
half = math.sqrt((R - T) ** 2 - (CY - PART_A - PART_T) ** 2)
lid += [(R + half, PART_A + PART_T), (R - half, PART_A + PART_T)] + [(R + x, a) for x, a in sorted(
    [(x, a) for x, a in circ_pts(R - T, 0, CY, a_min=T, a_max=PART_A + PART_T) if x < 0], key=lambda p: -p[1])]
vt.pg(lid, fill="#eef1f5", stroke=INK, stroke_width=0.9)
fl = [(R + x, a) for x, a in circ_pts(FLANGE, 0, CY + OFF)]
vt.pg(fl, fill="#d9dee6", stroke=INK, stroke_width=1)
vt.pg([(R + x, a) for x, a in circ_pts(INS_RT - INS_T - 1, 0, CY + OFF)], fill="#8a6a4a", stroke=INK, stroke_width=0.8)
vt.box(R - 30, 26, R - 30 + SENSOR[0], 26 + SENSOR[2] + 3, fill="#1f7a3a", stroke=INK, stroke_width=0.8)
vt.box(R - 22, PART_A, R - 16, PART_A + PART_T, fill="#0b0f14", stroke="none")       
vt.ln(R, -8, R, D + 8, stroke=DIM_C, stroke_width=1, stroke_dasharray="10 3 2 3")
for b in (-8, D + 8):
    x, y = vt.X(R), vt.Y(b)
    line(x, y, x + 18, y, stroke=DIM_C, stroke_width=1.4, marker_end="url(#ar2)")
    text(x - 8, y + 4, "A", 13, "middle", DIM_C, "bold")
vt.dim(R - FLANGE, CY + OFF, R + FLANGE, CY + OFF, 0, f"фланец Ø{2 * FLANGE}")
vt.dim(2 * R, 0, 2 * R, PART_A + PART_T, 10, f"{PART_A + PART_T}")
vt.callout(R + 20, PART_A / 2 + 1, 6, 30, 12)
vt.callout(R - 30 + SENSOR[0] / 2, 27, 10, -30, 18)
vt.callout(R + 25, CY + OFF + 10, 9, 0, 0)
vt.callout(R - FLANGE + 2, CY + OFF, 8, -22, -14)
text(vt.X(R), vt.Y(0) + 30, "перед ↓", 10, "middle", THIN)


S2 = 3.1
va = View(860, 90, S2, H + 20)
text(va.X(D / 2), va.oy - 18, "Разрез A–A (по оси, вид справа)", 14, "middle", INK, "bold")

va.box(0, 0, T, H, **CUT)
for z0, z1 in ((DISP_Z - DISP_WIN[1] / 2, DISP_Z + DISP_WIN[1] / 2), (LIGHT_Z - LIGHT_D / 2, LIGHT_Z + LIGHT_D / 2)):
    va.box(0, z0, T, z1, fill="#fff", stroke="none")
va.box(D - T, 0, D, H, **CUT)
va.box(D - T - 0.1, USB_Z - 2.5, D + 0.1, USB_Z + 2.5, fill="#fff", stroke="none")      
va.box(T, 0, D - T, T, fill="url(#hatch)", stroke=INK, stroke_width=1.2)               
va.box(PART_A + PART_T, BASE_FLOOR, D - T, BASE_FLOOR + FLOOR_T, **CUT)               
va.box(PART_A, BASE_FLOOR, PART_A + PART_T, LEDGE, **CUT)                              
va.box(T, LEDGE, PART_A, H, fill="#eef1f5", stroke=INK, stroke_width=1)                
va.box(D - T - 1.5, LEDGE - 2, D - T, LEDGE, **CUT)                                    
feet(va, 12, D - 24)
for a in (12, D - 24): va.box(a + 4.5, 0, a + 7.5, 8, fill="#94a3b8", stroke=INK, stroke_width=0.5)   

va.box(PART_A + PART_T, BASE_FLOOR + FLOOR_T, D - T, BASE_FLOOR + FLOOR_T + 3, fill="#cfe6ff", stroke="none")

ft, bt = CY + OFF - INS_RT, CY + OFF + INS_RT
fb, bb = CY + OFF - INS_RB, CY + OFF + INS_RB
va.pg([(ft, LEDGE), (bt, LEDGE), (bb, DRIP_TOP), (fb, DRIP_TOP)], fill="#d9dee6", stroke=INK, stroke_width=1.1)
k = (fb - ft) / (LEDGE - DRIP_TOP)
def inner(side, z):
    return (ft + (LEDGE - z) * k + INS_T) if side < 0 else (bt - (LEDGE - z) * k - INS_T)
va.pg([(inner(-1, SOIL), SOIL), (inner(1, SOIL), SOIL), (inner(1, DRIP_TOP + INS_T), DRIP_TOP + INS_T),
       (inner(-1, DRIP_TOP + INS_T), DRIP_TOP + INS_T)], fill="#8a6a4a", stroke="none")
va.pg([(inner(-1, LEDGE), LEDGE), (inner(1, LEDGE), LEDGE), (inner(1, SOIL), SOIL), (inner(-1, SOIL), SOIL)],
      fill="#fff", stroke="none")
va.box(CY + OFF - FLANGE, LEDGE, CY + OFF + FLANGE, H, fill="#d9dee6", stroke=INK, stroke_width=1.1)
va.box(inner(-1, LEDGE), LEDGE, inner(1, LEDGE), H, fill="#fff", stroke="none")
for a in range(int(fb) + 8, int(bb) - 4, 13):
    va.box(a, DRIP_TOP - 0.2, a + 3, DRIP_TOP + INS_T + 0.2, fill="#fff", stroke="none")

sa = ft + 8
va.box(sa, 46, sa + SENSOR[2], 46 + SENSOR[1], fill="#1f7a3a", stroke=INK, stroke_width=0.7)
va.box(sa - 1, 46 + SENSOR[1] - 22, sa + SENSOR[2] + 4, 46 + SENSOR[1], fill="#1f7a3a", stroke=INK, stroke_width=0.7)
cable = "#7c2d12"
add(f'<path d="M{va.X(sa + 2):.1f},{va.Y(46 + SENSOR[1]):.1f} C{va.X(sa + 2):.1f},{va.Y(H + 14):.1f} '
    f'{va.X(PART_A + 4):.1f},{va.Y(H + 14):.1f} {va.X(PART_A - 1.5):.1f},{va.Y(H - 4):.1f} '
    f'L{va.X(PART_A - 1.5):.1f},{va.Y(14):.1f} L{va.X(D - 30):.1f},{va.Y(11):.1f}" fill="none" stroke="{cable}" stroke-width="1.4"/>')

va.box(T, DISP_Z - DISP_PCB[1] / 2, T + DISP_PCB[2], DISP_Z + DISP_PCB[1] / 2, fill="#334155", stroke=INK, stroke_width=0.8)
va.box(T + DISP_PCB[2], DISP_Z - 9, T + DISP_PCB[2] + 2.5, DISP_Z + 9, fill="#94a3b8", stroke=INK, stroke_width=0.6)
va.box(T, LIGHT_Z - 7, T + 1.6, LIGHT_Z + 7, fill="#5b21b6", stroke=INK, stroke_width=0.6)
add(f'<path d="M{va.X(T + 3):.1f},{va.Y(DISP_Z - DISP_PCB[1] / 2):.1f} L{va.X(T + 4.5):.1f},{va.Y(16):.1f} '
    f'L{va.X(D - 30):.1f},{va.Y(9):.1f}" fill="none" stroke="#0f766e" stroke-width="1.4"/>')

ea = D - T - ESP[0]
va.box(ea, 6, ea + ESP[0], 7.6, fill="#1e3a8a", stroke=INK, stroke_width=0.7)
va.box(D - T - 7, 7.6, D - T, 10.8, fill="#9ca3af", stroke=INK, stroke_width=0.6)
for a in (ea + 2, ea + ESP[0] - 4): va.box(a, T, a + 2, 6, fill="#94a3b8", stroke="none")
va.box(30, 8, 45, 28, **HID)                                                           

va.dim(0, 0, 0, H, -12, f"{H}")
va.dim(D, 0, D, BASE_FLOOR, 14, f"основание {BASE_FLOOR}")
va.dim(D, DRIP_TOP, D, LEDGE, 14, f"вставка {LEDGE - DRIP_TOP}")
va.dim(0, H, PART_A + PART_T, H, 8, f"{PART_A + PART_T}")
va.dim(0, -FEET, D, -FEET, -10, f"{D}", side=1)

for a, b, n, dx, dy in [
    (0, 60, 1, -20, -10), (0, 40, 2, -20, 18), (T + 1.7, DISP_Z + 8, 3, 24, 16), (0, DISP_Z, 4, -20, -14),
    (T + 0.8, LIGHT_Z + 4, 5, 24, -8), (T + 3, H - 1, 6, -22, -8), (PART_A + 1, 75, 7, 22, 10),
    (bt - 6, 90, 8, 20, 0), (70, 85, 9, 0, 0), (sa + 1, 70, 10, 18, -6),
    (70, BASE_FLOOR + FLOOR_T + 1.5, 11, 0, -22), (60, 18, 12, 0, 0), (ea + 8, 6.8, 13, -6, 22),
    (D, USB_Z, 14, 18, 14), (37, 18, 15, -14, -24), (D - 18.5, 1.25, 16, 16, 24), (18, -FEET / 2, 17, -14, 20)]:
    va.callout(a, b, n, dx, dy)

legend([
    "Корпус-цилиндр Ø130, стенка 2,5 мм, PETG",
    "Плоская грань под экран, ширина ~69 мм",
    "Экран ST7789 1,9\" на держателе",
    "Окно экрана 43×23",
    "BH1750 за окошком Ø5 (свет спереди)",
    "Крышка отсека экрана",
    "Перегородка, сверху вырез под кабель датчика",
    "Вставка-горшок со сливными отверстиями",
    "Грунт",
    "Ёмкостный датчик влажности почвы v1.2",
    "Поддон для стёкшей воды ~120 мл, пол герметичный",
    "Отсек электроники в основании",
    "ESP32-C3 Super Mini на стойках",
    "USB-C 5 В — сзади",
    "DHT22 у прорезей основания (за разрезом)",
    "Съёмное дно на 4 винтах M3",
    "Резиновые ножки",
    "Вентиляционные прорези по кругу",
], 860, 690, per_col=9, col_w=300)
text(70, 905, "Размеры в мм. Без бака и насоса: поливать вручную, панель покажет, когда пора. "
     "Модули типовые — сверьте свои. Чертёж: case/case_round_drawing.py", 11, "start", THIN)

here = os.path.dirname(os.path.abspath(__file__))
save(os.path.join(here, "case_round_2d.svg"), 1500, 920)
print("case/case_round_2d.svg готов")
