#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Anna-Maria (Quad-Lowpass-Gate, 31 HP).

Erzeugt res/AnnaMaria.svg als Hintergrund-Panel fuer VCV Rack: Grundflaeche,
fuenf Spaltenrahmen (ALL, LPG 1-4) mit dunklem Kopfband und alle festen
Beschriftungen. Regler, Buchsen und die Textschalter (MODE, FB NL, DEEP)
zeichnet weiterhin der C++-Code darueber - die Schalter schreiben ihren
Zustand selbst.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/AnnaMariaLayout.hpp, und AnnaMariaWidget (AnnaMaria.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Beschriftungen stehen UEBER ihrem Element (wie bisher). Im C++ war die
Oberkante des Textfelds bei lRx verankert (NanoVG ALIGN_TOP = Oberkante der
Oberlaenge); im SVG ist "top" die Versalhoehe. LBL_CAP_DY gleicht das aus,
damit die Schrift an derselben Stelle steht wie vorher.

Aufruf:
    python3 make_panel_annamaria.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_annamaria.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_BRAND,
                          PLUGIN_NAME, Layout, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an AnnaMariaWidget)
# ---------------------------------------------------------------------------
HP = 31
W = panel_width(HP)                 # 157,48 mm
CX = W / 2.0

Y_TITLE = 3.5
Y_BRAND = 7.9
SUBTITLE = "quad lowpass gate"
BRAND_GAP = 5.0

ALLW = 21.92                        # Spalte ALL
CHW = 33.89                         # je Kanalspalte
SUBX = 1.0 + 2.96 + 11.4 / 2.0      # Unterspalten-Mitte vom Spaltenrand

FRAME_TOP, FRAME_H = 10.5, 112.5
BAND_TOP, BAND_H = 11.2, 6.2
BAND_TEXT_Y = 14.3

# Reihen: Beschriftung (Oberkante wie im C++) / Element-Mitte
LR = {1: 20.5, 2: 37.0, 3: 51.0, 4: 68.0, 5: 82.0, 6: 95.5, 7: 108.0}
YR = {1: 28.0, 2: 45.0, 3: 58.3, 4: 76.0, 5: 89.3}
VACTROL_DY = 8.0                    # VACTROL-Knopf (ALL) unter der Beschriftung von Reihe 5
TOG_W_ALL, TOG_W = 14.0, 11.4       # Schalterbreite in der ALL- / in den Kanalspalten
TOG_DY = 6.8                        # Schalter/Buchse in Reihe 6/7 unter der Beschriftung
DRYWET_DX, DRYWET_DY = 4.8, 7.5     # DRY/WET-Knoepfe in der ALL-Spalte
LBL_CAP_DY = 0.7                    # NanoVG-Oberkante -> Versalhoehe (Nunito, 2,2 mm)

ALL_LABELS = ((1, "ALL OUT"), (2, "MODE"), (3, "MODE CV"), (4, "DRIVE"), (5, "VACTROL"),
              (7, "WET CV"))
CH_LABELS = ((1, "IN", "OUT"), (2, "ATT", "VEL"), (3, "CV", "CV"), (4, "THRESH", "FEEDBACK"),
             (5, "CV", "CV"), (6, "FB NL", "V/OCT"), (7, "MODE", "DEEP"))


# Werte, die der C++-Code braucht -> src/AnnaMariaLayout.hpp
LAYOUT = Layout("src/AnnaMariaLayout.hpp", "AnnaMariaLayout",
                "ALLW CHW SUBX LR YR TOG_DY TOG_W_ALL TOG_W VACTROL_DY DRYWET_DX "
                "DRYWET_DY",
                globals())


def col_left(i):
    return 0.0 if i == 0 else ALLW + (i - 1) * CHW


def col_width(i):
    return ALLW if i == 0 else CHW


def build(te):
    p = Panel(te, W)
    ink, stage = COL["ink"], COL["stage"]

    def lab(x, row, s):
        p.text(x, LR[row] + LBL_CAP_DY, s, FS_LABEL, stage, valign="top")

    # --- Kopfzeile
    p.text(CX, Y_TITLE, "ANNA-MARIA", FS_TITLE, ink)
    w1 = te.width(PLUGIN_NAME, FS_BRAND)
    w2 = te.width(SUBTITLE, FS_BRAND)
    x0 = CX - (w1 + BRAND_GAP + w2) / 2.0
    p.text(x0, Y_BRAND, PLUGIN_NAME, FS_BRAND, COL["ink_soft"], anchor="start")
    p.add("Beschriftung", f'<circle cx="{x0 + w1 + BRAND_GAP / 2:.3f}" cy="{Y_BRAND:.3f}" '
                          f'r="0.35" fill="{COL["ink_soft"]}"/>')
    p.text(x0 + w1 + BRAND_GAP, Y_BRAND, SUBTITLE, FS_BRAND, COL["ink_soft"], anchor="start")

    # --- Spaltenrahmen mit Kopfband
    for i in range(5):
        left, w = col_left(i), col_width(i)
        p.frame_box(left + 1.0, left + w - 1.0, FRAME_TOP, FRAME_TOP + FRAME_H)
        p.plate_box(left + 1.7, left + w - 1.7, BAND_TOP, BAND_TOP + BAND_H)
        p.text(left + w / 2.0, BAND_TEXT_Y, "ALL" if i == 0 else f"LPG {i}", FS_HEAD,
               COL["plate_ink"])

    # --- Spalte ALL
    x = ALLW / 2.0
    for row, s in ALL_LABELS:
        lab(x, row, s)
    lab(x - DRYWET_DX, 6, "DRY")
    lab(x + DRYWET_DX, 6, "WET")

    # --- Kanalspalten
    for c in range(4):
        left = ALLW + c * CHW
        xl, xr = left + SUBX, left + CHW - SUBX
        for row, sl, sr in CH_LABELS:
            lab(xl, row, sl)
            lab(xr, row, sr)

    return p


def preview_layer():
    v = Preview()
    v.screws(W)
    x = ALLW / 2.0
    v.jack(x, YR[1])
    v.rect(x - TOG_W_ALL / 2, LR[2] + TOG_DY - 2.5, TOG_W_ALL, 5, "#cdcdc8", r=0.5)
    v.jack(x, YR[3])
    v.knob(x, YR[4], d=8.0)
    v.knob(x, LR[5] + VACTROL_DY, d=8.0)
    v.knob(x - DRYWET_DX, LR[6] + DRYWET_DY, d=8.0)
    v.knob(x + DRYWET_DX, LR[6] + DRYWET_DY, d=8.0)
    v.jack(x, LR[7] + TOG_DY)
    for c in range(4):
        left = ALLW + c * CHW
        xl, xr = left + SUBX, left + CHW - SUBX
        for xx in (xl, xr):
            v.jack(xx, YR[1])
            v.knob(xx, YR[2], d=8.0)
            v.jack(xx, YR[3])
            v.knob(xx, YR[4], d=8.0)
            v.jack(xx, YR[5])
        v.rect(xl - TOG_W / 2, LR[6] + TOG_DY - 2.5, TOG_W, 5, "#cdcdc8", r=0.5)
        v.jack(xr, LR[6] + TOG_DY)
        v.rect(xl - TOG_W / 2, LR[7] + TOG_DY - 2.5, TOG_W, 5, "#cdcdc8", r=0.5)
        v.rect(xr - TOG_W / 2, LR[7] + TOG_DY - 2.5, TOG_W, 5, "#cdcdc8", r=0.5)
    return v.layer()


if __name__ == "__main__":
    run("Anna-Maria", "res/AnnaMaria.svg", build, preview_layer, LAYOUT)
