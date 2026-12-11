

import os, re

try:
    Import("env")  
    root = env["PROJECT_DIR"]  
except NameError:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

NL = chr(10)
dst = os.path.join(root, "include", "web_page.h")
out = ("#pragma once" + NL + "#include <pgmspace.h>" + NL)
for name, var in (("panel.html", "PANEL_HTML"), ("setup.html", "SETUP_HTML")):
    html = open(os.path.join(root, "web", name), encoding="utf-8").read()
    tag = '<script src="face.js"></script>'          
    if tag in html:
        html = html.replace(tag, "<script>" + NL + open(os.path.join(root, "web", "face.js"), encoding="utf-8").read() + "</script>")
    assert ')PAGE"' not in html
    out += "static const char " + var + '[] PROGMEM = R"PAGE(' + html + ')PAGE";' + NL
if not os.path.exists(dst) or open(dst, encoding="utf-8").read() != out:
    open(dst, "w", encoding="utf-8", newline=NL).write(out)
    print("web_page.h обновлён")


prev = os.path.join(root, "tools", "emotions_preview.html")
if os.path.exists(prev):
    js = open(os.path.join(root, "web", "face.js"), encoding="utf-8").read()
    html = open(prev, encoding="utf-8").read()
    new = re.sub(r"// FACE_JS_BEGIN\n.*?// FACE_JS_END", lambda m: "// FACE_JS_BEGIN" + NL + js + "// FACE_JS_END", html, flags=re.S)
    if new != html:
        open(prev, "w", encoding="utf-8", newline=NL).write(new)
        print("emotions_preview.html обновлён")
