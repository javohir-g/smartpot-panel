import os
"""Простые превью корпуса горшка: сборка, разрез, разнесённый вид.
Расположение деталей (мм, ось Z вверх, лицевая сторона — к -Y, там окно экрана):
  1_korpus       как есть, 0..150
  3_kryshka      дно, как есть: пластина 0..3, стойки до 30, винты в бобышки ±35.4
  4_polka        на стойках крышки: z = 30
  5_maket_pompy  под полкой на дне, z = 3, сдвиг y = -28 (штуцер в отверстие полки 12 мм у x=20, y=-28)
  2_vkladysh     фланец ложится на уступ в горловине (z 148): сдвиг z = 70
"""
import sys, os
import numpy as np
import pyvista as pv

src, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)

PARTS = [  
    ("1_korpus",      (0, 0, 0),   "#ECE8DF"),
    ("3_kryshka",     (0, 0, 0),   "#3E4A45"),
    ("4_polka",       (0, 0, 30),  "#6FBF73"),
    ("5_maket_pompy", (0, -28, 3), "#4A7FC1"),
    ("2_vkladysh",    (0, 0, 70),  "#C9714C"),
]
EXPLODE = {"1_korpus": 0, "3_kryshka": -150, "4_polka": -75, "5_maket_pompy": -115, "2_vkladysh": 150}


from PIL import Image, ImageDraw
SCR_C = (0, -78.0, 78.1)       
SCR_W, SCR_H = 24.6, 46.3      
FACE = "#8FE3A0"

def face_png(mood, path):
    W, H = 340, 640
    im = Image.new("RGB", (W, H), "#0B1712"); d = ImageDraw.Draw(im)
    cx, ey, my = W // 2, 190, 330
    if mood == "happy":
        for x in (cx - 75, cx + 75): d.ellipse([x - 32, ey - 48, x + 32, ey + 48], fill=FACE)
        d.arc([cx - 90, my - 80, cx + 90, my + 60], 20, 160, fill=FACE, width=18)
        for x in (cx - 120, cx + 120): d.ellipse([x - 30, my - 30, x + 30, my], fill="#E07A8E")
    elif mood == "love":
        for x in (cx - 75, cx + 75):
            d.ellipse([x - 40, ey - 40, x, ey], fill="#F0607A"); d.ellipse([x, ey - 40, x + 40, ey], fill="#F0607A")
            d.polygon([(x - 39, ey - 12), (x + 39, ey - 12), (x, ey + 42)], fill="#F0607A")
        d.arc([cx - 70, my - 60, cx + 70, my + 50], 20, 160, fill=FACE, width=16)
    elif mood == "thirsty":
        for x in (cx - 75, cx + 75): d.ellipse([x - 28, ey - 30, x + 28, ey + 30], fill=FACE)
        d.arc([cx - 70, my + 10, cx + 70, my + 120], 200, 340, fill=FACE, width=16)
        d.ellipse([cx + 95, ey + 40, cx + 125, ey + 95], fill="#5AB0F0")
        d.polygon([(cx + 98, ey + 60), (cx + 122, ey + 60), (cx + 110, ey + 25)], fill="#5AB0F0")
    elif mood == "sleep":
        for x in (cx - 75, cx + 75): d.arc([x - 40, ey - 30, x + 40, ey + 30], 20, 160, fill=FACE, width=14)
        d.ellipse([cx - 22, my - 10, cx + 22, my + 30], outline=FACE, width=12)
        for i, (zx, zy, sz) in enumerate([(cx + 60, 120, 40), (cx + 110, 70, 30)]):
            d.line([(zx, zy), (zx + sz, zy), (zx, zy + sz), (zx + sz, zy + sz)], fill=FACE, width=8)
    im.save(path)
    return path

def screen(mood):
    tex = pv.read_texture(os.path.join(os.path.dirname(os.path.abspath(__file__)), "screens", f"{mood}.png"))
    glass = pv.Plane(center=SCR_C, direction=(0, -1, 0), i_size=SCR_H, j_size=SCR_W)
    glass.texture_map_to_plane(inplace=True)
    bezel = pv.Box(bounds=(-13.2, 13.2, SCR_C[1] + 0.05, -75.5, 54.0, 101.6))
    return glass, tex, bezel

def add_screen(p, mood, clip=False, dz=0):
    glass, tex, bezel = screen(mood)
    glass = glass.translate((0, 0, dz), inplace=False); bezel = bezel.translate((0, 0, dz), inplace=False)
    if clip:
        bezel = bezel.clip(normal=(1, 0, 0), origin=(0, 0, 0), invert=True)
        glass = glass.clip(normal=(1, 0, 0), origin=(0, 0, 0), invert=True)
    p.add_mesh(bezel, color="#111614", smooth_shading=False)
    if glass.n_points: p.add_mesh(glass, texture=tex, ambient=0.9, diffuse=0.2, specular=0.4, specular_power=40)

meshes = {}
for name, off, col in PARTS:
    m = pv.read(f"{src}/{name}.stl")
    m.translate(off, inplace=True)
    meshes[name] = (m, col)

def plotter():
    p = pv.Plotter(off_screen=True, window_size=(2000, 2000))
    p.set_background("white")
    p.enable_anti_aliasing("ssaa")
    p.enable_lightkit()
    return p

def add(p, m, col, **kw):
    p.add_mesh(m, color=col, smooth_shading=True, split_sharp_edges=True, feature_angle=35,
               specular=0.25, specular_power=20, diffuse=0.85, ambient=0.18, **kw)

def shot(p, name, cam, parallel=False, zoom=1.0):
    p.camera_position = cam
    if parallel: p.enable_parallel_projection()
    p.reset_camera(); p.camera.zoom(zoom)
    p.screenshot(f"{out}/{name}.png", transparent_background=True)
    p.close()
    print("saved", name)

C = (0, 0, 75)        
def iso(az, el, dist=650):
    a, e = np.radians(az), np.radians(el)
    pos = (C[0] + dist*np.cos(e)*np.sin(a), C[1] - dist*np.cos(e)*np.cos(a), C[2] + dist*np.sin(e))
    return [pos, C, (0, 0, 1)]


for nm, az, el, mood in [("01_sborka_spered_3-4", -35, 22, "sensors"), ("02_sborka_szadi_3-4", 145, 22, "sensors"), ("03_sborka_sverhu", -30, 55, "clock")]:
    p = plotter()
    for m, col in meshes.values(): add(p, m, col)
    add_screen(p, mood)
    shot(p, nm, iso(az, el), zoom=1.15)


p = plotter()
for m, col in meshes.values(): add(p, m, col)
add_screen(p, "weather")
shot(p, "04_vid_speredi", [(0, -600, 75), C, (0, 0, 1)], parallel=True, zoom=1.2)


p = plotter()
for name, (m, col) in meshes.items():
    c = m.clip(normal=(1, 0, 0), origin=(0, 0, 0), invert=True)   
    if c.n_points: add(p, c, col)
add_screen(p, "watering", clip=True)
shot(p, "05_razrez_3-4", iso(55, 15), zoom=1.15)
p = plotter()
for name, (m, col) in meshes.items():
    c = m.clip(normal=(1, 0, 0), origin=(0, 0, 0), invert=True)
    if c.n_points: add(p, c, col)
add_screen(p, "watering", clip=True)
shot(p, "06_razrez_sboku", [(600, 0, 75), C, (0, 0, 1)], parallel=True, zoom=1.2)


p = plotter()
for name, (m, col) in meshes.items():
    add(p, m.translate((0, 0, EXPLODE[name]), inplace=False), col)
add_screen(p, "battery")
shot(p, "07_raznesennyi", iso(-35, 18, 900), zoom=1.05)


p = plotter()
for name, (m, col) in meshes.items():
    if name != "1_korpus": add(p, m, col)
add_screen(p, "wifi")
shot(p, "08_bez_korpusa", iso(-35, 25), zoom=1.2)


p = plotter()
for m, col in meshes.values(): add(p, m, col)
add_screen(p, "sensors")
p.camera_position = [(0, -330, 85), (0, -70, 71), (0, 0, 1)]
p.camera.zoom(1.0)
p.screenshot(f"{out}/09_ekran_krupno.png", transparent_background=True); p.close(); print("saved 09_ekran_krupno")
