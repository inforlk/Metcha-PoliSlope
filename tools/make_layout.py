#!/usr/bin/env python3
"""Genera src/PoliLayout.hpp: posiciones (mm) de los componentes y polígonos (mm) de
las ventanas de luz (calcadas de la foto, traced.json)."""
import json, sys, re
from svgpathtools import parse_path
from positions import P

T = json.load(open(sys.argv[1]))
out = open(sys.argv[2], "w")

def polys(d, step=0.2):
    res = []
    for sub in parse_path(d).continuous_subpaths():
        pts = []
        for seg in sub:
            n = max(2, int(seg.length() / step))
            for i in range(n):
                z = seg.point(i / n); pts.append((z.real, z.imag))
        area = sum(pts[i][0] * pts[i - 1][1] - pts[i - 1][0] * pts[i][1] for i in range(len(pts))) / 2
        res.append((pts, area))
    return res

groups = {f"CH{i+1}": [] for i in range(8)}
groups.update(SPAN=[], BOLT_CYCLE=[], BOLT_MODE=[])
CHX = [3.5, 16.0, 28.1, 41.1, 55.0, 67.3, 80.6, 92.6]
for d in T["gray"]:
    nums = [float(v) for v in re.findall(r"-?\d+\.\d+", d)]
    xs, ys = nums[0::2], nums[1::2]
    cx, cy, w = sum(xs) / len(xs), sum(ys) / len(ys), max(xs) - min(xs)
    if cy > 100:
        if w < 3: continue                      # restos
        k = min(range(8), key=lambda i: abs(CHX[i] - cx)); groups[f"CH{k+1}"].append(d)
    elif cy > 45: groups["BOLT_CYCLE" if cx < 50 else "BOLT_MODE"].append(d)
    else: groups["SPAN"].append(d)

out.write("// Generado por tools/make_layout.py: no editar a mano\n#pragma once\n\nnamespace poli_layout {\n")
for k, (x, y) in P.items():
    out.write(f"static const float {k}[2] = {{{x:.3f}f, {y:.3f}f}};\n")
out.write("\n// ventanas de luz: polígonos en mm; cada polígono empieza con (n, agujero)\n")
names = ["SPAN", "BOLT_CYCLE", "BOLT_MODE"] + [f"CH{i+1}" for i in range(8)]
for k in names:
    flat = []
    for d in groups[k]:
        for pts, area in polys(d):
            # el contorno exterior es el de mayor área; los de signo contrario son agujeros
            flat.append((pts, area))
    big = max(flat, key=lambda t: abs(t[1]))[1] if flat else 1
    vals = []
    for pts, area in flat:
        hole = 1 if (area > 0) != (big > 0) else 0
        vals += [len(pts), hole] + [round(c, 3) for p in pts for c in p]
    out.write(f"static const float WIN_{k}[] = {{" + ", ".join((f"{v}.f" if isinstance(v, int) else f"{v}f") for v in vals) + "};\n")
out.write("static const float* const WINDOWS[11] = {" + ", ".join(f"WIN_{k}" for k in names) + "};\n")
out.write("static const int WINDOWS_LEN[11] = {" + ", ".join(f"(int) (sizeof(WIN_{k}) / sizeof(float))" for k in names) + "};\n")
out.write("}  // namespace poli_layout\n")
print({k: len(v) for k, v in groups.items()})
