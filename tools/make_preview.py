"""Genera res/preview.png: el panel con mandos, jacks, tornillos y algunas luces
encendidas (como en el patch PoliSlope Basic). Uso: python3 tools/make_preview.py"""
import json, math, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from positions import P, BIG, BUTTONS

def inner(path):
    s = open(path).read()
    vb = re.search(r'viewBox="([^"]+)"', s).group(1).split()
    body = re.sub(r'^.*?<svg[^>]*>', '', s, flags=re.S).rsplit('</svg>', 1)[0]
    return float(vb[2]), body

# ventanas de luz desde PoliLayout.hpp
hdr = open(os.path.join(ROOT, 'src/PoliLayout.hpp')).read()
def win(name):
    arr = re.search(r'WIN_%s\[\] = \{([^}]*)\}' % name, hdr).group(1)
    v = [float(x.strip().rstrip('f')) for x in arr.split(',') if x.strip()]
    d, i = '', 0
    while i < len(v):
        n = int(v[i]); pts = v[i + 2:i + 2 + 2 * n]
        d += 'M' + ' L'.join('%.3f,%.3f' % (pts[2 * j], pts[2 * j + 1]) for j in range(n)) + ' Z '
        i += 2 + 2 * n
    return d

# valores del patch de ejemplo
vals = {0: 0.143, 2: 0.6, 3: -0.3, 4: 0.5, 5: 0.4, 6: 0.2, 7: 0.25, 8: 0.3, 9: 0.5, 10: 0.25, 11: 0.6, 13: 0.15, 14: 0.165}
ranges = {0: (-1, 1), 1: (-1, 1), 2: (-1, 1), 3: (-1, 1), 4: (0, 1), 5: (-1, 1), 6: (-1, 1), 7: (0, 1), 8: (-1, 1),
          9: (0, 1), 10: (-1, 1), 11: (0, 1), 12: (-1, 1), 13: (0, 1), 14: (-1, 1)}
order = ["SPAN_PARAM", "SPAN_ATT_PARAM", "SPREAD_PARAM", "CURVE_PARAM", "SHAPE_PARAM", "STRENGTH_PARAM",
         "STRENGTH_ATT_PARAM", "RISE_PARAM", "RISE_ATT_PARAM", "FALL_PARAM", "FALL_ATT_PARAM", "RATE_PARAM",
         "RATE_ATT_PARAM", "OSC_PARAM", "OSC_ATT_PARAM"]
defaults = {4: 0.5, 5: 0.8, 7: 0.35, 9: 0.5, 11: 0.3}

_, panel = inner(os.path.join(ROOT, 'res/MetchaPoliSlope.svg'))
C = lambda n: inner(os.path.join(ROOT, 'res/components', n + '.svg'))
out = [panel]
# luces: SPAN amarilla (Round a la derecha), cursor blanco en el canal 3, canales 1-2 verdes
lights = [("SPAN", "#ffd100", 1), ("CH3", "#ffffff", 1), ("CH2", "#33ff33", 0.9), ("CH1", "#33ff33", 0.45)]
for name, col, a in lights:
    out.append('<path d="%s" fill="%s" fill-opacity="%.2f" fill-rule="evenodd"/>' % (win(name), col, a))
for k, (x, y) in P.items():
    if k.endswith('_PARAM') and k not in BUTTONS:
        pid = order.index(k)
        lo, hi = ranges[pid]
        v = vals.get(pid, defaults.get(pid, 0.0))
        ang = (-0.83 + 1.66 * (v - lo) / (hi - lo)) * 180.0
        big = k in BIG
        sz, bg = C('PoliKnobBig_bg' if big else 'PoliKnob_bg')
        _, fg = C('PoliKnobBig' if big else 'PoliKnob')
        out.append('<g transform="translate(%.3f,%.3f)">%s<g transform="rotate(%.2f %.3f %.3f)">%s</g></g>'
                   % (x - sz / 2, y - sz / 2, bg, ang, sz / 2, sz / 2, fg))
    elif k in BUTTONS:
        sz, b = C('PoliButton_0')
        out.append('<g transform="translate(%.3f,%.3f)">%s</g>' % (x - sz / 2, y - sz / 2, b))
    else:
        sz, j = C('PoliJack')
        out.append('<g transform="translate(%.3f,%.3f)">%s</g>' % (x - sz / 2, y - sz / 2, j))
for x, y in ((7.5, 2.85), (94, 2.85), (7.5, 125.7), (94, 125.7)):
    out.append('<circle cx="%s" cy="%s" r="1.5" fill="#3a3a3a" stroke="#111" stroke-width="0.15"/>'
               '<path d="M%.2f,%.2f L%.2f,%.2f" stroke="#111" stroke-width="0.35"/>' % (x, y, x - 1, y - 0.3, x + 1, y + 0.3))
svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="101.6mm" height="128.5mm" viewBox="0 0 101.6 128.5">'
       + ''.join(out) + '</svg>')
tmp = '/tmp/polislope_preview.svg'
open(tmp, 'w').write(svg)
subprocess.run(['node', os.path.join(HERE, 'render.js'), tmp, os.path.join(ROOT, 'res/preview.png'), '6'], check=True)
print('res/preview.png')
