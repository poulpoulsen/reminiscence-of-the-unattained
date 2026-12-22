#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Scacchi (struct ScacchiWidget, 125 HP).

Erzeugt res/Scacchi.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Stage-Rahmen, Trennlinien, Legende und alle Beschriftungen.
Regler, Taster, LEDs und das LINK-Licht zeichnet weiterhin der C++-Code
darueber.

Die Stage-Spalten haben die Masse von Sofonisba bis 2.2.0 und von Lucias
Stage-Slot (Abstand 36 mm, Rahmen 32 mm, Legende 40 mm).

Alle Positionen muessen mit ScacchiWidget (Sofonisba.cpp) uebereinstimmen:
X_START, X_STEP, LINK_X/LINK_Y und die Lage der Bauteile in buildStage().

Aufruf:
    python3 make_panel_scacchi.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_scacchi.py --preview      # zusaetzlich Vorschau mit Bauteilen

Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py
im selben Ordner.
"""

from panel_common import (COL, FS_TITLE, FS_SMALL, FS_BRAND_WIDE,
                          PLUGIN_NAME, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie, identisch in ScacchiWidget
# ---------------------------------------------------------------------------
# Obergrenze wie bei Sofonisba: hoechstens 136 HP, sonst zeichnet Rack das
# Panel bei 400% Zoom nicht mehr.
HP = 125
W = panel_width(HP)         # 635 mm
CX = W / 2.0
NUM_STAGES = 16

LEGEND_W = 40.0             # Legendenbox
LEGEND_GAP = 1.0            # Luft zwischen Legende und Stage 1
X_STEP = 36.0               # Abstand der Stage-Spalten
FRAME_W = 32.0              # Rahmenbreite einer Stage
FRAME_TOP, FRAME_BOTTOM = 12.0, 126.0

# Inhalt (Legende + 16 Stages = 613 mm) mittig, je 11 mm Rand. Die Schrauben
# reichen bis 10,16 mm, die Rahmenecken bleiben damit frei.
CONTENT_W = LEGEND_W + LEGEND_GAP + (NUM_STAGES - 1) * X_STEP + FRAME_W
LEGEND_X = (W - CONTENT_W) / 2.0
X_START = LEGEND_X + LEGEND_W + LEGEND_GAP + FRAME_W / 2.0   # Mitte Stage 1 = 68

# Bauteile relativ zur Spaltenmitte
SLIDER_X = -10.0
BTN_X = (2.0, 10.0)
SUB_X = 6.0                 # Mitte der Taster-Unterspalte (Nummer, TRange, Range)

LINK_X, LINK_Y = CX - 3.0, 10.0   # LINK-Licht unter dem Modulnamen (wie Amilcare)

# Groesser als FS_LABEL/FS_HEAD, damit Legende und Nummern bei 100% Zoom gut
# lesbar sind. Gleiche Werte in make_panel_lucia.py.
FS_LEGEND = 2.8
FS_STAGE_NR = 3.6

LEGEND_ROWS = ((20, "PULSE 1 | 2"), (28, "SKIP | MUTE"), (36, "STOP | SUSTAIN"),
               (44, "ENABLE"), (52, "FIRST | LAST"), (60, "SLOPE | Q-GLIDE"),
               (68, "QUANT | VOLT EXT"), (76, "TIME EXT | NORM"), (88, "CURVE | SHAPE"),
               (100, "TIME RANGE"), (115, "RANGE"))


def build(te):
    p = Panel(te, W)

    # --- Kopfzeile: Modulname, Pluginname, Untertitel, LINK
    p.text(CX, 3.5, "SCACCHI", FS_TITLE, COL["ink"])
    p.text(13.0, 5.0, PLUGIN_NAME, FS_BRAND_WIDE, COL["ink_soft"], anchor="start")
    p.text(W - 13.0, 5.0, "16-stage panel for Lucia", FS_BRAND_WIDE, COL["ink_soft"], anchor="end")
    p.text(LINK_X + 1.8, LINK_Y, "LINK", FS_SMALL, COL["ink"], anchor="start")

    # --- Stage-Legende (wie Lucia)
    p.legend_box(LEGEND_X, LEGEND_X + LEGEND_W, 12.0, 70.5)
    p.legend_box(LEGEND_X, LEGEND_X + LEGEND_W, 73.5, 126.0)
    for y, s in LEGEND_ROWS:
        p.text(LEGEND_X + LEGEND_W - 2.0, y, s, FS_LEGEND, COL["stage"], anchor="end")
    p.text(LEGEND_X + 4.5, 42.0, "VOLTAGE", FS_LEGEND, COL["stage"], rotate=-90)
    p.text(LEGEND_X + 4.5, 98.0, "TIME", FS_LEGEND, COL["stage"], rotate=-90)

    # --- 16 Stage-Spalten mit Nummer
    for i in range(NUM_STAGES):
        x = X_START + i * X_STEP
        p.frame(x, FRAME_TOP, FRAME_BOTTOM, FRAME_W)
        p.text(x + SUB_X, 14.6, str(i + 1), FS_STAGE_NR, COL["stage"])
        # feine Trennlinie zwischen Taster-Block und Shape/Curve-Block
        p.line("Linien", x + SUB_X - 6.5, 82.0, x + SUB_X + 6.5, 82.0, COL["frame"], sw=0.2)

    return p


def preview_layer():
    v = Preview()
    v.screws(W)
    v.light(LINK_X, LINK_Y)
    for i in range(NUM_STAGES):
        x = X_START + i * X_STEP
        for y in (42, 98):
            v.rect(x + SLIDER_X - 4, y - 25, 8, 50, "#28282c")
        v.light(x + SLIDER_X - 1.5, 14.5)
        v.light(x + SLIDER_X + 1.5, 14.5, "#b03030")
        for k, y in enumerate((20, 28, 36, 44, 52, 60, 68, 76)):
            v.btn(x + BTN_X[0], y)
            if k != 3:
                v.btn(x + BTN_X[1], y)
        v.trim(x + SUB_X - 4, 88)
        v.btn(x + SUB_X + 4, 88)
        v.rect(x + SUB_X - 4.5, 95.5, 9, 9, "#28282c")
        v.knob(x + SUB_X, 115)
    return v.layer()


if __name__ == "__main__":
    run("Scacchi", "res/Scacchi.svg", build, preview_layer)
