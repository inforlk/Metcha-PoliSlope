#!/usr/bin/env python3
"""Calca la foto enderezada del panel (flat.png, 10 px/mm) a trazados SVG en mm:
blanco, dorado y ventanas grises (luces). Quita componentes, tornillos, logotipos
y el título (que se pone POLISLOPE con las letras de Vitra)."""
import json, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage
import potrace
from positions import P, BIG, BUTTONS, CVBOX, RINGS, CVBOX_LINKS

SRC, OUTJ = sys.argv[1], sys.argv[2]
W, H = 101.6, 128.5
UP = 2
im0 = Image.open(SRC).convert('RGB')
im = im0.resize((im0.width * UP, im0.height * UP), Image.LANCZOS).filter(ImageFilter.GaussianBlur(1.0))
a = np.asarray(im).astype(np.int16)
R, G, B = a[..., 0], a[..., 1], a[..., 2]
lum = (R * 3 + G * 6 + B) / 10
sat = a.max(-1) - a.min(-1)
sx = im.width / W; sy = im.height / H
yy, xx = np.mgrid[0:im.height, 0:im.width]
X = xx / sx; Y = yy / sy
def box(x0, y0, x1, y1): return (X >= x0) & (X <= x1) & (Y >= y0) & (Y <= y1)

ink = lum > 130
rb = ndimage.gaussian_filter((R - B).astype(float), 1.5)
gold = ink & (rb > 22)
# cada letra/forma pequeña toma un solo color (mayoría); las grandes, píxel a píxel
lab_, n_ = ndimage.label(ink)
for i, sl in enumerate(ndimage.find_objects(lab_), 1):
    if max((sl[0].stop - sl[0].start) / sy, (sl[1].stop - sl[1].start) / sx) > 12: continue
    mm = lab_[sl] == i
    gold[sl][mm] = gold[sl][mm].mean() > 0.5
white = ink & ~gold
gray = (lum > 55) & (lum < 135) & (sat < 30) & ~ink

CAM, K = (68.5, 62.0), 0.034          # perspectiva: la tapa del knob se ve desplazada
mask = Image.new('L', im.size, 0); d = ImageDraw.Draw(mask)
def circ(x, y, r): d.ellipse([(x - r) * sx, (y - r) * sy, (x + r) * sx, (y + r) * sy], fill=255)
def rect(x0, y0, x1, y1): d.rectangle([x0 * sx, y0 * sy, x1 * sx, y1 * sy], fill=255)
COMP = []
for k, (x, y) in P.items():
    if k.endswith(('_INPUT', '_OUTPUT')): circ(x, y, 4.75); COMP.append((x, y, 5.2))
    elif k in BUTTONS: circ(x, y, 4.45); COMP.append((x, y, 4.6))
    else:
        r = 6.0 if k in BIG else 5.45
        cx, cy = x + K * (x - CAM[0]) / (1 - K), y + K * (y - CAM[1]) / (1 - K)
        circ(x, y, r); circ(cx, cy, r - 0.6); COMP.append((x, y, r + 0.6))
for x_ in (7.5, 94.0):
    for y_ in (2.85, 125.7): circ(x_, y_, 2.9)
rect(100.9, 0, W, H); rect(0, 0, 0.5, H)
rect(32.0, 0.0, 72.0, 9.0)        # título original (se pone POLISLOPE)
rect(0.0, 119.6, W, H)            # franja inferior con logotipos
m = np.asarray(mask) > 0

def clean(bm, minlen=0.7):
    bm = bm & ~m
    bm = ndimage.binary_opening(bm, iterations=1)
    lab, n = ndimage.label(bm)
    keep = np.ones(n + 1, bool); keep[0] = False
    for i, sl in enumerate(ndimage.find_objects(lab), 1):
        ys, xs = np.nonzero(lab[sl] == i)
        ys = (ys + sl[0].start) / sy; xs = (xs + sl[1].start) / sx
        if max(np.ptp(ys), np.ptp(xs)) < minlen: keep[i] = False; continue
        # restos del puntero de los knobs (manchas cortas no verticales junto a un knob)
        if max(np.ptp(ys), np.ptp(xs)) < 3.4 and np.ptp(xs) > 0.75 and any(
                (xs.mean() - cx) ** 2 + (ys.mean() - cy) ** 2 < (rr + 2.4) ** 2 and ys.mean() > cy and xs.mean() < cx
                for cx, cy, rr in COMP if rr > 5.5):
            keep[i] = False; continue
        for cx, cy, rr in COMP:
            if np.all((xs - cx) ** 2 + (ys - cy) ** 2 < rr * rr): keep[i] = False; break
    return keep[lab]

for k, b in CVBOX.items():      # se redibujan limpios: se borra el cuadro y su borde irregular
    L = CVBOX_LINKS[k]
    e = lambda side, out: (-0.15 if side in L else out)
    white &= ~box(b[0] - e("l", 0.6), b[1] - e("t", 0.25), b[2] + e("r", 0.6), b[3] + 0.7)
for b in CVBOX.values(): gold &= ~box(b[0] - 0.7, b[1], b[2] + 0.7, b[3] + 0.4)
for k, rs in RINGS.items():      # se redibujan como círculos perfectos
    for dx, dy, r, w, _ in rs:
        white &= ~(np.hypot(X - P[k][0] - dx, Y - P[k][1] - dy) < r + w / 2 + 0.12)
# media luna exterior de ACCUMULATE (círculo desplazado en la foto): se quita, queda un solo anillo
white &= ~(np.abs(np.hypot(X - 65.974, Y - 14.569) - 5.625) < 0.45)
white = clean(white); gold = clean(gold & ~white)
# ventanas de luz (gris translúcido)
SPANWIN = box(56.0, 18.0, 70.5, 33.5)
BOLTS = box(27.0, 48.0, 42.5, 55.0) | box(59.0, 48.0, 74.5, 55.0)
PILLS = box(0.0, 105.5, W, 108.5)
gray = clean(gray & (SPANWIN | BOLTS | PILLS), 1.0)
gray = ndimage.binary_closing(gray, iterations=2)

def trace(bm, minarea=0.04):
    bmp = potrace.Bitmap(~bm)
    pl = bmp.trace(turdsize=int(minarea * sx * sy), alphamax=0.9, opttolerance=0.3)
    ds = []
    for c in pl:
        s = c.start_point; seg = [f"M{s.x/sx:.3f},{s.y/sy:.3f}"]
        for t in c.segments:
            if t.is_corner:
                seg.append(f"L{t.c.x/sx:.3f},{t.c.y/sy:.3f} L{t.end_point.x/sx:.3f},{t.end_point.y/sy:.3f}")
            else:
                seg.append(f"C{t.c1.x/sx:.3f},{t.c1.y/sy:.3f} {t.c2.x/sx:.3f},{t.c2.y/sy:.3f} {t.end_point.x/sx:.3f},{t.end_point.y/sy:.3f}")
        ds.append(" ".join(seg) + "Z")
    return ds

out = {"white": trace(white), "gold": trace(gold), "gray": trace(gray, 0.3)}
json.dump(out, open(OUTJ, 'w'))
dbg = np.zeros(white.shape + (3,), np.uint8)
dbg[white] = 255; dbg[gold] = (255, 200, 0); dbg[gray] = (0, 120, 255)
Image.fromarray(dbg).resize((1016, 1285)).save(OUTJ.replace('.json', '_dbg.png'))
print({k: len(v) for k, v in out.items()})
