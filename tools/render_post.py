"""Базовые рендеры под AI-постобработку для слайдов презентации.
Запуск: python -I tools/render_post.py <папка_stl> <папка_вывода>"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
code = open(os.path.join(HERE, "render_case.py"), encoding="utf-8").read().split("# 1–3: сборка снаружи")[0]
__file__ = os.path.join(HERE, "render_case.py")
exec(code)


COL = {"1_korpus": "#F2F2F0", "2_vkladysh": "#2B2B2B", "3_kryshka": "#3A3A3A", "4_polka": "#6FBF73", "5_maket_pompy": "#4A7FC1"}
meshes = {k: (m, COL[k]) for k, (m, _) in meshes.items()}

def full(p, mood):
    for m, col in meshes.values(): add(p, m, col)
    add_screen(p, mood)


p = plotter(); full(p, "sensors"); shot(p, "P1_meet_3-4_sprava", iso(35, 14), zoom=1.1)

p = plotter()
for name, (m, col) in meshes.items(): add(p, m.translate((0, 0, EXPLODE[name]), inplace=False), col)
add_screen(p, "battery"); shot(p, "P2_hardware_raznesennyi", iso(-30, 16, 900), zoom=1.05)

p = plotter()
for name, (m, col) in meshes.items():
    c = m.clip(normal=(1, 0, 0), origin=(0, 0, 0), invert=True)
    if c.n_points: add(p, c, col)
add_screen(p, "watering", clip=True); shot(p, "P3_design_razrez", iso(55, 15), zoom=1.15)

p = plotter(); full(p, "weather")
p.camera_position = [(-120, -300, 60), (0, -75, 78), (0, 0, 1)]; p.camera.zoom(1.6)
p.screenshot(f"{out}/P4_moods_ekran_makro.png", transparent_background=True); p.close(); print("saved P4")

p = plotter(); full(p, "wifi")
p.camera_position = iso(-12, 8, 900); p.camera.zoom(0.75)
p.screenshot(f"{out}/P5_end_spereди.png".replace("д","d").replace("и","i"), transparent_background=True); p.close(); print("saved P5")
