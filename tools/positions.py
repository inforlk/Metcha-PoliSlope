# Posiciones (mm) medidas en la foto enderezada (10 px/mm). Eje central del panel: 50.9
P = {
    "ACTIVATE_INPUT": (36.63, 14.6), "ACCUM_INPUT": (65.44, 14.38), "INDEX_OUTPUT": (95.35, 14.4),
    "SPAN_INPUT": (5.95, 29.25), "SPREAD_INPUT": (96.05, 29.85),
    "CURVE_INPUT": (5.95, 45.3), "SHAPE_INPUT": (96.05, 45.35),
    "CYCLE_PARAM": (36.37, 45.5), "MODE_PARAM": (65.56, 45.5),
    "STRENGTH_INPUT": (51.05, 88.95),
    "RISE_INPUT": (6.95, 100.95), "FALL_INPUT": (24.0, 100.95), "CYCLE_INPUT": (40.98, 101.33),
    "RESET_INPUT": (60.77, 101.33), "RATE_INPUT": (77.6, 100.95), "OSC_INPUT": (95.05, 100.95),
    "SPAN_ATT_PARAM": (22.6, 26.1), "SPREAD_PARAM": (79.2, 26.1), "SPAN_PARAM": (50.7, 30.0),
    "CURVE_PARAM": (22.35, 46.2), "SHAPE_PARAM": (79.45, 46.2), "STRENGTH_PARAM": (50.9, 51.7),
    "RISE_PARAM": (10.4, 66.2), "FALL_PARAM": (30.9, 66.2), "RATE_PARAM": (70.9, 66.2), "OSC_PARAM": (91.4, 66.2),
    "STRENGTH_ATT_PARAM": (50.9, 72.6),
    "RISE_ATT_PARAM": (10.4, 86.3), "FALL_ATT_PARAM": (30.9, 86.3), "RATE_ATT_PARAM": (70.9, 86.3), "OSC_ATT_PARAM": (91.4, 86.3),
}
for i, x in enumerate((6.35, 18.85, 31.4, 44.0, 57.8, 70.4, 82.95, 95.45)):
    P[f"CH{i+1}_OUTPUT"] = (x, 113.8)
BIG = ("SPAN_PARAM",)
BUTTONS = ("CYCLE_PARAM", "MODE_PARAM")
# cuadros blancos de CV (x0, y0, x1, y1) medidos en la foto; el jack va en su centro
CVBOX = {
    "SPAN_INPUT": (1.1, 24.2, 10.8, 34.3), "SPREAD_INPUT": (91.2, 24.8, 100.9, 34.9),
    "CURVE_INPUT": (1.1, 40.3, 10.8, 50.3), "SHAPE_INPUT": (91.2, 40.3, 100.9, 50.4),
    "STRENGTH_INPUT": (46.1, 83.8, 56.0, 94.1),
    "RISE_INPUT": (2.1, 96.0, 11.8, 105.9), "FALL_INPUT": (19.1, 96.0, 28.9, 105.9),
    "RATE_INPUT": (72.7, 96.0, 82.5, 105.9), "OSC_INPUT": (90.2, 96.0, 99.9, 105.9),
}
for _k, (_a, _b, _c, _d) in CVBOX.items():
    P[_k] = (round((_a + _c) / 2, 3), round((_b + _d) / 2, 3))

# anillos impresos, redibujados como círculos perfectos: (dx, dy, radio, grosor, color)
# (dx, dy) respecto al jack/botón; los exteriores van desplazados como en la foto
_W, _G = "white", "gray"
RINGS = {
    "ACTIVATE_INPUT": [(0, 0, 5.3, 0.64, _W)],
    "ACCUM_INPUT": [(0, 0, 5.3, 0.64, _W)],
    "CYCLE_INPUT": [(0, 0, 5.15, 0.62, _W), (0, -0.5, 5.68, 0.38, _W)],
    "RESET_INPUT": [(0, 0, 5.15, 0.62, _W), (0, -0.5, 5.68, 0.38, _W)],
    "CYCLE_PARAM": [(0, 0, 5.18, 0.86, _G), (0, 0, 5.63, 0.26, _W)],
    "MODE_PARAM": [(0, 0, 5.18, 0.86, _G), (0, 0, 5.63, 0.26, _W)],
}
# lados de cada cuadro donde llega una línea (ahí no se borra por fuera): l, r, t
CVBOX_LINKS = {"SPAN_INPUT": "rt", "SPREAD_INPUT": "lt", "CURVE_INPUT": "rt", "SHAPE_INPUT": "lt",
               "STRENGTH_INPUT": "t", "RISE_INPUT": "t", "FALL_INPUT": "t", "RATE_INPUT": "t", "OSC_INPUT": "t"}
