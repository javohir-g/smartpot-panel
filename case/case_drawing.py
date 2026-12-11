



import os


W, D, H = 120, 120, 140      
R = 8                        
T = 2.5                      
BAY = 22                     
PART = 2                     
LEDGE = 137                  
TANK_TOP = 52                
WATER = 47                   
FEET = 3                     


INS_T = 2
INS_TOP_Y = (T + BAY + PART + 1.5, D - T - 7.5)     
INS_BOT_Y = (INS_TOP_Y[0] + 4, INS_TOP_Y[1] - 4)    
INS_TOP_X = (T + 3.5, W - T - 3.5)
INS_BOT_X = (INS_TOP_X[0] + 4, INS_TOP_X[1] - 4)
INS_BOTTOM = 55                                      
SOIL = 128                                           


DISP_PCB = (52, 28, 3.5)     
DISP_WIN = (43, 23)          
DISP_Z = 100                 
ESP = (22.5, 18)             
ESP_Z = (20, 38)
USB_HOLE = (10, 4.5)         
DHT_VENT_Z = (48, 72)
PUMP = (38, 24, 24)          
FLOAT = (10, 40)             
SENSOR = (23, 98, 1.6)       
FILL_D = 14                  

from draw_lib import *


S1 = 2.4
vf = View(70, 90, S1, H)
title(vf, "Вид спереди", W)
vf.box(0, 0, W, H, **OUT)
for a in (R, W - R): vf.ln(a, 0, a, H, stroke=THIN, stroke_width=0.6)      
for a in (14, W - 14 - 12): vf.box(a, -FEET, a + 12, 0, fill="#444", stroke=INK, stroke_width=0.8)
cx = W / 2
vf.box(cx - DISP_PCB[0] / 2 + 1, DISP_Z - DISP_PCB[1] / 2 + 1, cx + DISP_PCB[0] / 2 - 1, DISP_Z + DISP_PCB[1] / 2 - 1,
       fill="none", stroke=THIN, stroke_width=0.8)                           
vf.box(cx - DISP_WIN[0] / 2, DISP_Z - DISP_WIN[1] / 2, cx + DISP_WIN[0] / 2, DISP_Z + DISP_WIN[1] / 2,
       fill="#0b0f14", stroke=INK, stroke_width=1.1)

for s in (-1, 1):
    vf.box(cx + s * 9 - 2.5, DISP_Z + 0.5, cx + s * 9 + 2.5, DISP_Z + 7.5, fill="#fff", stroke="none")
add(f'<path d="M{vf.X(cx - 7):.1f},{vf.Y(DISP_Z - 4):.1f} Q{vf.X(cx):.1f},{vf.Y(DISP_Z - 9):.1f} '
    f'{vf.X(cx + 7):.1f},{vf.Y(DISP_Z - 4):.1f}" fill="none" stroke="#fff" stroke-width="3"/>')
vf.ln(0, LEDGE, W, LEDGE, stroke=THIN, stroke_width=0.6, stroke_dasharray="2 2")
vf.dim(0, H, W, H, 10, f"{W}")
vf.dim(0, 0, 0, H, -10, f"{H}")
vf.dim(cx - DISP_WIN[0] / 2, DISP_Z - DISP_WIN[1] / 2, cx + DISP_WIN[0] / 2, DISP_Z - DISP_WIN[1] / 2, -8,
       f"окно {DISP_WIN[0]}×{DISP_WIN[1]}")
vf.dim(W, 0, W, DISP_Z, 10, f"{DISP_Z}")
text(vf.X(W / 2), vf.Y(-FEET) + 30, "линия A–A на виде сверху", 10, "middle", THIN)


vr = View(470, 90, S1, H)
title(vr, "Вид справа", D)
vr.box(0, 0, D, H, **OUT)
for a in (R, D - R): vr.ln(a, 0, a, H, stroke=THIN, stroke_width=0.6)
for a in (14, D - 14 - 12): vr.box(a, -FEET, a + 12, 0, fill="#444", stroke=INK, stroke_width=0.8)
usb_y, usb_z = T + 6.5, (ESP_Z[0] + ESP_Z[1]) / 2
vr.box(usb_y - USB_HOLE[0] / 2, usb_z - USB_HOLE[1] / 2, usb_y + USB_HOLE[0] / 2, usb_z + USB_HOLE[1] / 2,
       fill="#0b0f14", stroke=INK, stroke_width=1)
for i in range(5):                                                       
    z = DHT_VENT_Z[0] + 2 + i * 5
    vr.box(T + 3, z, T + BAY - 3, z + 2, fill="#0b0f14", stroke="none")
vr.box(70, 8, 76, 44, fill="#cfe6ff", stroke=INK, stroke_width=0.9)        
for z, lab in ((WATER, "макс"), (14, "мин")):
    vr.ln(78, z, 84, z, stroke=INK, stroke_width=0.8); text(vr.X(85), vr.Y(z) + 4, lab, 10)
vr.ln(0, LEDGE, D, LEDGE, stroke=THIN, stroke_width=0.6, stroke_dasharray="2 2")
vr.ln(T + BAY + PART / 2, 0, T + BAY + PART / 2, H, **HID)               
vr.dim(0, H, D, H, 10, f"{D}")
vr.dim(usb_y + USB_HOLE[0] / 2, 0, usb_y + USB_HOLE[0] / 2, usb_z, 18, f"{usb_z:.0f}", side=1)
vr.callout(usb_y, usb_z, 18, -18, 22)
vr.callout(T + BAY / 2, DHT_VENT_Z[1] - 2, 17, -24, -12)
vr.callout(73, 30, 19, 24, 8)
text(vr.X(0), vr.Y(-FEET) + 18, "← перед", 10, "start", THIN)


vt = View(70, 545, S1, D, up=True)
text(vt.ox + W * vt.s / 2, vt.oy - 34, "Вид сверху", 14, "middle", INK, "bold")
add(f'<rect x="{vt.X(0):.1f}" y="{vt.Y(D):.1f}" width="{W * S1:.1f}" height="{D * S1:.1f}" rx="{R * S1:.1f}" '
    f'fill="none" stroke="{INK}" stroke-width="1.6"/>')
vt.box(T, T, W - T, T + BAY, fill="#eef1f5", stroke=INK, stroke_width=0.9)          
add(f'<circle cx="{vt.X(W / 2):.1f}" cy="{vt.Y(T + BAY / 2):.1f}" r="{3 * S1:.1f}" fill="#fff6c8" stroke="{INK}" stroke-width="0.9"/>')
vt.box(INS_TOP_X[0], INS_TOP_Y[0], INS_TOP_X[1], INS_TOP_Y[1], fill="#8a6a4a", stroke=INK, stroke_width=1)   
vt.box(INS_TOP_X[0] - 2, INS_TOP_Y[0] - 1.5, INS_TOP_X[1] + 2, INS_TOP_Y[1] + 1.5, **DET)              
fx, fy = W - T - 10, D - T - 10                                                       
vt.box(fx - 9, fy - 9, W - T, D - T, fill="#fff", stroke=INK, stroke_width=0.9)
add(f'<circle cx="{vt.X(fx):.1f}" cy="{vt.Y(fy):.1f}" r="{FILL_D / 2 * S1:.1f}" fill="#cfe6ff" stroke="{INK}" stroke-width="1"/>')
ty = D - T - 3.75                                                                     
add(f'<path d="M{vt.X(W / 2):.1f},{vt.Y(ty):.1f} L{vt.X(W / 2):.1f},{vt.Y(ty - 22):.1f}" stroke="#2563eb" stroke-width="{6 * S1 * 0.5:.1f}" stroke-linecap="round"/>')
vt.box(28, INS_TOP_Y[0] + 8, 28 + SENSOR[0], INS_TOP_Y[0] + 8 + SENSOR[2] + 3, fill="#1f7a3a", stroke=INK, stroke_width=0.8)
vt.box(38, T + BAY, 44, T + BAY + PART, fill="#0b0f14", stroke="none")               
vt.ln(W / 2, -8, W / 2, D + 8, stroke=DIM_C, stroke_width=1, stroke_dasharray="10 3 2 3")   
for b, lab in ((-8, "A"), (D + 8, "A")):
    x, y = vt.X(W / 2), vt.Y(b)
    line(x, y, x + 18, y, stroke=DIM_C, stroke_width=1.4, marker_end="url(#ar2)")
    text(x - 8, y + 4, lab, 13, "middle", DIM_C, "bold")
vt.dim(INS_TOP_X[0], INS_TOP_Y[1] + 1.5, INS_TOP_X[1], INS_TOP_Y[1] + 1.5, 4.5, f"вставка {INS_TOP_X[1] - INS_TOP_X[0]:.0f}")
vt.dim(0, 0, 0, T + BAY, -10, f"{T + BAY:.1f}")
vt.callout(W / 2, T + BAY / 2, 6, 20, 16)
vt.callout(fx, fy, 20, 16, -18)
vt.callout(W / 2, ty - 20, 14, -26, -10)
vt.callout(28 + SENSOR[0] / 2, INS_TOP_Y[0] + 9, 11, -24, -18)
vt.callout(INS_TOP_X[0] + 25, 85, 9, -30, 0)
text(vt.X(W / 2), vt.Y(0) + 30, "перед ↓", 10, "middle", THIN)


S2 = 3.3
va = View(880, 90, S2, H + 22)
title(va, "Разрез A–A (по центру, вид справа)", D)
yb = T + BAY                         

va.box(0, 0, T, H, **CUT)                                  
va.box(0, DISP_Z - DISP_WIN[1] / 2, T, DISP_Z + DISP_WIN[1] / 2, fill="#fff", stroke="none")
va.box(D - T, 0, D, H, **CUT)                              
va.box(T, 0, D - T, T, **CUT)                              
va.box(yb, T, yb + PART, LEDGE, **CUT)                     
va.box(T, LEDGE, yb, H, fill="#eef1f5", stroke=INK, stroke_width=1)     
va.box(yb + PART, LEDGE - 2, yb + PART + 1.5, LEDGE, **CUT)            
va.box(D - T - 1.5, LEDGE - 2, D - T, LEDGE, **CUT)
for a in (14, D - 14 - 12): va.box(a, -FEET, a + 12, 0, fill="#444", stroke=INK, stroke_width=0.8)

va.box(yb + PART, T, D - T, WATER, fill="#cfe6ff", stroke="none")
va.ln(yb + PART, WATER, D - T, WATER, stroke="#2563eb", stroke_width=1)
text(va.X(yb + PART + 4), va.Y(WATER) - 3, "≈ 450 мл", 10, "start", "#1e40af")

ins_out = [(INS_TOP_Y[0], LEDGE), (INS_TOP_Y[1], LEDGE), (INS_BOT_Y[1], INS_BOTTOM), (INS_BOT_Y[0], INS_BOTTOM)]
va.pg(ins_out, fill="#d9dee6", stroke=INK, stroke_width=1.1)
k = (INS_BOT_Y[0] - INS_TOP_Y[0]) / (LEDGE - INS_BOTTOM)          
def iy(side, z):                                                   
    if side < 0: return INS_TOP_Y[0] + (LEDGE - z) * k + INS_T
    return INS_TOP_Y[1] - (LEDGE - z) * k - INS_T
va.pg([(iy(-1, SOIL), SOIL), (iy(1, SOIL), SOIL), (iy(1, INS_BOTTOM + INS_T), INS_BOTTOM + INS_T),
       (iy(-1, INS_BOTTOM + INS_T), INS_BOTTOM + INS_T)], fill="#8a6a4a", stroke="none")
va.pg([(iy(-1, LEDGE), LEDGE), (iy(1, LEDGE), LEDGE), (iy(1, SOIL), SOIL), (iy(-1, SOIL), SOIL)], fill="#fff", stroke="none")
va.box(INS_TOP_Y[0] - 1.5, LEDGE, INS_TOP_Y[1] + 1.5, H, fill="#d9dee6", stroke=INK, stroke_width=1.1)   
va.box(iy(-1, LEDGE), LEDGE, iy(1, LEDGE), H, fill="#fff", stroke="none")
for y in range(int(INS_BOT_Y[0]) + 10, int(INS_BOT_Y[1]) - 6, 14):                     
    va.box(y, INS_BOTTOM - 0.2, y + 3, INS_BOTTOM + INS_T + 0.2, fill="#fff", stroke="none")

sy = INS_TOP_Y[0] + 9
va.box(sy, 62, sy + SENSOR[2], 62 + SENSOR[1], fill="#1f7a3a", stroke=INK, stroke_width=0.7)
va.box(sy - 1, 62 + SENSOR[1] - 22, sy + SENSOR[2] + 4, 62 + SENSOR[1], fill="#1f7a3a", stroke=INK, stroke_width=0.7)
add(f'<path d="M{va.X(sy + 2):.1f},{va.Y(62 + SENSOR[1]):.1f} C{va.X(sy + 2):.1f},{va.Y(H + 18):.1f} '
    f'{va.X(yb - 4):.1f},{va.Y(H + 18):.1f} {va.X(yb - 6):.1f},{va.Y(H):.1f}" fill="none" stroke="#7c2d12" stroke-width="1.6"/>')

va.box(T, DISP_Z - DISP_PCB[1] / 2, T + DISP_PCB[2], DISP_Z + DISP_PCB[1] / 2, fill="#334155", stroke=INK, stroke_width=0.8)
va.box(T + DISP_PCB[2], DISP_Z - 9, T + DISP_PCB[2] + 3, DISP_Z + 9, fill="#94a3b8", stroke=INK, stroke_width=0.6)  

va.box(T + 5.5, ESP_Z[0], T + 7.1, ESP_Z[1], **HID)
va.box(T + 4, 60, T + 14, 78, **HID)

va.box(T + 3, LEDGE - 3.5, yb - 3, LEDGE - 1.9, fill="#5b21b6", stroke=INK, stroke_width=0.6)
va.box(T + BAY / 2 - 3, LEDGE, T + BAY / 2 + 3, H, fill="#fff6c8", stroke=INK, stroke_width=0.6)

va.box(yb - 0.5, 62, yb + PART + 0.5, 70, fill="#111", stroke="none")

py0 = D - T - 4 - PUMP[1]
va.box(py0, T, py0 + PUMP[1], T + PUMP[2], fill="#475569", stroke=INK, stroke_width=0.9)
tube_y = D - T - 3.75
add(f'<path d="M{va.X(py0 + PUMP[1] / 2):.1f},{va.Y(T + PUMP[2]):.1f} L{va.X(py0 + PUMP[1] / 2):.1f},{va.Y(T + PUMP[2] + 6):.1f} '
    f'Q{va.X(tube_y):.1f},{va.Y(T + PUMP[2] + 8):.1f} {va.X(tube_y):.1f},{va.Y(T + PUMP[2] + 20):.1f} '
    f'L{va.X(tube_y):.1f},{va.Y(H + 4):.1f} Q{va.X(tube_y):.1f},{va.Y(H + 12):.1f} {va.X(tube_y - 10):.1f},{va.Y(H + 10):.1f} '
    f'L{va.X(INS_TOP_Y[1] - 28):.1f},{va.Y(SOIL + 6):.1f}" fill="none" stroke="#2563eb" stroke-width="{6 * S2 * 0.55:.1f}" '
    f'stroke-linecap="round" stroke-linejoin="round"/>')

fy0 = yb + PART + 6
va.box(fy0 + FLOAT[0] / 2 - 1, 8, fy0 + FLOAT[0] / 2 + 1, 8 + FLOAT[1], fill="#64748b", stroke="none")
va.box(fy0, 20, fy0 + FLOAT[0], 30, fill="#fde68a", stroke=INK, stroke_width=0.8)
va.box(yb + PART, 8 + FLOAT[1], fy0 + FLOAT[0] / 2 + 1, 8 + FLOAT[1] + 2, fill="#64748b", stroke="none")

va.dim(0, 0, 0, H, -12, f"{H}")
va.dim(D, 0, D, TANK_TOP, 12, f"бак {TANK_TOP}")
va.dim(D, INS_BOTTOM, D, LEDGE, 12, f"вставка {LEDGE - INS_BOTTOM}")
va.dim(0, 0, T + BAY, 0, -16, f"{T + BAY:.1f}", side=-1)

for a, b, n, dx, dy in [
    (0, 80, 1, -20, -10), (T + DISP_PCB[2] / 2, DISP_Z + 10, 2, 24, 14), (0, DISP_Z, 3, -20, 16),
    (T + 6.3, 30, 4, 26, 4), (T + 9, 69, 5, 26, -6), (T + 8, LEDGE - 2.7, 6, 22, -26), (T + BAY / 2, H - 1, 7, -8, 22),
    (yb + PART / 2, 66, 8, 20, 22), (INS_BOT_Y[0] + 20, INS_BOTTOM + 1, 9, 10, 18), (70, 100, 10, 0, 0),
    (sy + 1, 80, 11, 18, -10), (80, 25, 12, 0, 0), (py0 + PUMP[1] / 2, 14, 13, -20, 10),
    (tube_y, 100, 14, 16, 0), (fy0 + FLOAT[0] / 2, 25, 15, 20, 8), (20, -FEET / 2, 16, -6, 20)]:
    va.callout(a, b, n, dx, dy)


items = [
    "Корпус: PETG/ABS, стенка 2,5 мм, углы R8",
    "Экран ST7789 1,9\" 170×320 на рамке-держателе",
    "Окно экрана 43×23 (стекло экрана заподлицо)",
    "ESP32-C3 Super Mini, USB-C в правую стенку",
    "Модуль MOSFET насоса (за разрезом)",
    "BH1750 под прозрачным окошком Ø6",
    "Крышка отсека электроники, на защёлках",
    "Перегородка: гермоввод проводов насоса и поплавка",
    "Вставка-горшок со сливными отверстиями",
    "Грунт",
    "Ёмкостный датчик влажности почвы v1.2",
    "Бак ~450 мл (дно корпуса)",
    "Погружной насос 3–5 В",
    "Трубка Ø6 по задней щели, капельница над грунтом",
    "Поплавок «мало воды»",
    "Резиновые ножки",
    "DHT22 у прорезей (правая стенка, отсек)",
    "USB-C 5 В — питание",
    "Окно уровня воды (прозрачная вставка, опция)",
    "Заливная горловина Ø14 с крышкой",
]
lx, ly = 880, 700
text(lx, ly - 22, "Позиции", 14, "start", INK, "bold")
for i, s in enumerate(items):
    col, row = divmod(i, 10)
    x, y = lx + col * 300, ly + row * 19
    add(f'<circle cx="{x + 8}" cy="{y - 4}" r="8" fill="#fff" stroke="{INK}" stroke-width="0.9"/>')
    text(x + 8, y, str(i + 1), 10, "middle", INK, "bold")
    text(x + 22, y, s, 12)
text(70, 905, "Размеры в мм. Модули типовые — сверьте свои перед печатью. Чертёж: case/case_drawing.py",
     11, "start", THIN)

here = os.path.dirname(os.path.abspath(__file__))
save(os.path.join(here, "case_2d.svg"), 1500, 920)
print("case/case_2d.svg готов")
