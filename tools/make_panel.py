#!/usr/bin/env python3
"""Panel de Metcha PoliSlope: calco (traced.json) + título POLISLOPE con las letras
de Vitra + componentes como los de la foto. Genera en OUT:
  MetchaPoliSlope.svg     panel
  components/*.svg        knobs, botón y jack
  preview.svg             vista previa con componentes y luces encendidas
"""
import json, math, os, sys
import metcha_letters as ML
from positions import P, BIG, BUTTONS, CVBOX, RINGS

W, H = 101.6, 128.5
BG, WHITE, CREAM, WIN = "#1d1f23", "#eef0ef", "#ecdcb4", "#3b3d41"
T = json.load(open(sys.argv[1]))
OUT = sys.argv[2]
os.makedirs(OUT + "/components", exist_ok=True)
svg_doc = ML.svg_doc

def panel():
    o = [f'<rect width="{W}" height="{H}" fill="{BG}"/>']
    o.append(f'<path fill="{WIN}" fill-rule="evenodd" d="{" ".join(T["gray"])}"/>')
    for x0, y0, x1, y1 in CVBOX.values():
        o.append(f'<rect x="{x0}" y="{y0}" width="{x1-x0:.2f}" height="{y1-y0:.2f}" rx="0.3" fill="{WHITE}"/>')
    # aro dorado bajo cada jack (como en la foto)
    for k, (x, y) in P.items():
        if k.endswith(("_INPUT", "_OUTPUT")):
            o.append(f'<circle cx="{x}" cy="{y}" r="4.72" fill="#9c824c"/>')
    for k, rs in RINGS.items():   # anillos: círculos perfectos
        x, y = P[k]
        for dx, dy, r, w, c in rs:
            col = WHITE if c == "white" else "#c3c5c6"
            o.append(f'<circle cx="{x+dx:.3f}" cy="{y+dy:.3f}" r="{r}" fill="none" stroke="{col}" stroke-width="{w}"/>')
    o.append(f'<path fill="{WHITE}" fill-rule="evenodd" d="{" ".join(T["white"])}"/>')
    o.append(f'<path fill="{CREAM}" fill-rule="evenodd" d="{" ".join(T["gold"])}"/>')
    ML.out.clear()
    ML.text("POLISLOPE", W / 2, 7.6, 6.0, track=0.73, weight=1.25, fill=WHITE)
    o += ML.out
    return "".join(o)

# ---------------------------------------------------------------- componentes
def knob(D, cap):
    c = D / 2
    fg = (f'<defs><radialGradient id="g" cx="0.42" cy="0.38" r="0.7"><stop offset="0" stop-color="#f6f6f4"/>'
          f'<stop offset="0.85" stop-color="#e6e6e2"/><stop offset="1" stop-color="#c9c9c4"/></radialGradient></defs>'
          f'<rect x="{c-0.75:.3f}" y="0.2" width="1.5" height="{c-0.2:.3f}" rx="0.25" fill="#d6d6d2"/>'
          f'<circle cx="{c}" cy="{c}" r="{cap:.3f}" fill="url(#g)"/>')
    bg = [f'<circle cx="{c}" cy="{c}" r="{c-0.05:.3f}" fill="#0d0d0e"/>']
    for i in range(36):
        a = math.radians(i * 10)
        bg.append(f'<line x1="{c+math.cos(a)*(cap+0.55):.3f}" y1="{c+math.sin(a)*(cap+0.55):.3f}" '
                  f'x2="{c+math.cos(a)*(c-0.15):.3f}" y2="{c+math.sin(a)*(c-0.15):.3f}" stroke="#222326" stroke-width="0.35"/>')
    return svg_doc(fg, D, D), svg_doc("".join(bg), D, D)

def button(pressed):
    D = 8.9; c = D / 2
    o = [f'<defs><radialGradient id="b" cx="0.45" cy="0.4" r="0.65"><stop offset="0" stop-color="{"#2a2a2c" if not pressed else "#1a1a1b"}"/>'
         f'<stop offset="1" stop-color="#0b0b0c"/></radialGradient></defs>',
         f'<circle cx="{c}" cy="{c}" r="{c-0.05}" fill="url(#b)" stroke="#000" stroke-width="0.1"/>']
    import random; rnd = random.Random(3)
    for _ in range(260):     # textura granulada de la tapa
        a = rnd.random() * 2 * math.pi; r = math.sqrt(rnd.random()) * (c - 0.5)
        o.append(f'<circle cx="{c+r*math.cos(a):.2f}" cy="{c+r*math.sin(a):.2f}" r="0.09" fill="#3a3a3d" fill-opacity="0.7"/>')
    return svg_doc("".join(o), D, D)

def jack():
    D = 8.6; c = D / 2
    hexp = " ".join(f"{c+4.3*math.cos(math.radians(30+60*i)):.3f},{c+4.15*math.sin(math.radians(30+60*i)):.3f}" for i in range(6))
    o = (f'<defs><linearGradient id="n" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#f2f2f0"/>'
         f'<stop offset="0.5" stop-color="#a9aaab"/><stop offset="1" stop-color="#e0e0de"/></linearGradient></defs>'
         f'<polygon points="{hexp}" fill="url(#n)" stroke="#6d6e70" stroke-width="0.15"/>'
         f'<circle cx="{c}" cy="{c}" r="3.2" fill="#c8c9ca" stroke="#77787a" stroke-width="0.25"/>'
         f'<circle cx="{c}" cy="{c}" r="2.55" fill="#9c9d9f"/>'
         f'<circle cx="{c}" cy="{c}" r="1.95" fill="#0b0b0b"/>')
    return svg_doc(o, D, D)

KS, KB = 10.4, 11.8
comp = {}
comp["PoliKnob.svg"], comp["PoliKnob_bg.svg"] = knob(KS, 3.70)
comp["PoliKnobBig.svg"], comp["PoliKnobBig_bg.svg"] = knob(KB, 4.20)
comp["PoliButton_0.svg"] = button(False); comp["PoliButton_1.svg"] = button(True)
comp["PoliJack.svg"] = jack()
for k, v in comp.items(): open(f"{OUT}/components/{k}", "w").write(v)

pan = panel()
open(f"{OUT}/MetchaPoliSlope.svg", "w").write(svg_doc(pan, W, H))

# ---------------------------------------------------------------- vista previa
def inner(s):   # contenido de un svg de componente
    return s.split(">", 2)[2].rsplit("</svg>", 1)[0]
def place(name, x, y, D, rot=0):
    s = comp[name]
    return f'<g transform="translate({x-D/2:.3f},{y-D/2:.3f}) rotate({rot},{D/2},{D/2})">{inner(s)}</g>'
pv = [pan]
LIT = len(sys.argv) > 3
if LIT:
    # luces de ejemplo: ventana SPAN amarilla (modo Round), rayo CYCLE morado, canales verde/rojo
    def pos(d): x, y = d[1:].split(" ")[0].split(","); return float(x), float(y)
    def lit(sel, col, op=0.92):
        ds = [d for d in T["gray"] if sel(*pos(d))]
        pv.append(f'<path fill="{col}" fill-opacity="{op}" fill-rule="evenodd" d="{" ".join(ds)}"/>')
    lit(lambda x, y: y < 40, "#f1dc3c")                      # SPAN: modo Round (amarillo)
    lit(lambda x, y: 40 < y < 60 and x < 50, "#b04cff")       # CYCLE ALL (morado)
    cols = ["#ffffff", "#3ee35a", "#3ee35a", "#ff3b30", "#3ee35a", "#5aa8ff", "#ff3b30", "#3ee35a"]
    for i, cx in enumerate((6.35, 18.85, 31.4, 44.0, 57.8, 70.4, 82.95, 95.45)):
        lit(lambda x, y, cx=cx: y > 100 and abs(x - (cx - 2)) < 5.5, cols[i])
for k, (x, y) in P.items():
    if k.endswith(("_INPUT", "_OUTPUT")): pv.append(place("PoliJack.svg", x, y, 8.6))
    elif k in BUTTONS: pv.append(place("PoliButton_0.svg", x, y, 8.9))
    else:
        big = k in BIG; D = KB if big else KS; n = "PoliKnobBig" if big else "PoliKnob"
        rot = 0 if k.endswith("ATT_PARAM") or k in ("SPREAD_PARAM", "STRENGTH_PARAM", "SPAN_ATT_PARAM") else -135
        pv.append(place(n + "_bg.svg", x, y, D)); pv.append(place(n + ".svg", x, y, D, rot))
open(f"{OUT}/preview{'-lit' if LIT else ''}.svg", "w").write(svg_doc("".join(pv), W, H))
print("ok")
