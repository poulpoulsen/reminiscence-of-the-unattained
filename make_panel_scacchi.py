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

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/ScacchiLayout.hpp, und ScacchiWidget (Sofonisba.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.

Aufruf:
    python3 make_panel_scacchi.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_scacchi.py --preview      # zusaetzlich Vorschau mit Bauteilen

Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py
im selben Ordner.
"""

from panel_common import (COL, FS_TITLE, FS_SMALL, FS_BRAND_WIDE,
                          PLUGIN_NAME, Layout, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an ScacchiWidget)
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

# Stage-Spalte: *_DX relativ zur Spaltenmitte. Slider 8 x 50 mm (StageSlider)
SLIDER_DX = -10.0
VOLT_Y, TIME_Y = 42.0, 98.0
LED_DX, LED_Y = 1.5, 14.5   # Stage-LEDs A/B links/rechts der Slider-Achse,
                            # mittig zwischen Rahmenlinie (12) und Slider-Oberkante (17)
BTN_DX = (2.0, 10.0)
BTN_Y = (20.0, 28.0, 36.0, 44.0, 52.0, 60.0, 68.0, 76.0)
SUB_DX = 6.0                 # Mitte der Taster-Unterspalte (Shape/Curve, TRange, Range)
CURVE_DX, SHAPE_DX, CURVE_Y = SUB_DX - 4.0, SUB_DX + 4.0, 88.0
SHAPE_LED_DX = (SHAPE_DX - 3.0, SHAPE_DX + 3.0)   # EXP-/LOG-LED neben dem Shape-Taster
TRANGE_Y, RANGE_Y = 100.0, 115.0
NUM_DX, NUM_Y = SUB_DX, 14.6     # Stage-Nummer, zugleich Mitte ihrer Klickflaeche

LINK_X, LINK_Y = CX - 3.0, 10.0   # LINK-Licht unter dem Modulnamen (wie Amilcare)

# Groesser als FS_LABEL/FS_HEAD, damit Legende und Nummern bei 100% Zoom gut
# lesbar sind. Gleiche Werte in make_panel_lucia.py.
FS_LEGEND = 2.8
FS_STAGE_NR = 3.6

LEGEND_ROWS = tuple(zip(BTN_Y + (CURVE_Y, TRANGE_Y, RANGE_Y), (
    "PULSE 1 | 2", "SKIP | MUTE", "STOP | SUSTAIN", "ENABLE", "FIRST | LAST",
    "SLOPE | Q-GLIDE", "QUANT | VOLT EXT", "TIME EXT | NORM", "CURVE | SHAPE",
    "TIME RANGE", "RANGE")))

# Werte, die der C++-Code braucht -> src/ScacchiLayout.hpp
LAYOUT = Layout("src/ScacchiLayout.hpp", "ScacchiLayout",
                "LINK_X LINK_Y X_START X_STEP NUM_DX NUM_Y "
                "SLIDER_DX VOLT_Y TIME_Y LED_DX LED_Y BTN_DX BTN_Y CURVE_DX SHAPE_DX "
                "SHAPE_LED_DX CURVE_Y SUB_DX TRANGE_Y RANGE_Y",
                globals())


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
    p.text(LEGEND_X + 4.5, VOLT_Y, "VOLTAGE", FS_LEGEND, COL["stage"], rotate=-90)
    p.text(LEGEND_X + 4.5, TIME_Y, "TIME", FS_LEGEND, COL["stage"], rotate=-90)

    # --- 16 Stage-Spalten mit Nummer
    for i in range(NUM_STAGES):
        x = X_START + i * X_STEP
        p.frame(x, FRAME_TOP, FRAME_BOTTOM, FRAME_W)
        p.text(x + NUM_DX, NUM_Y, str(i + 1), FS_STAGE_NR, COL["stage"])
        # feine Trennlinie zwischen Taster-Block und Shape/Curve-Block
        p.line("Linien", x + SUB_DX - 6.5, 82.0, x + SUB_DX + 6.5, 82.0, COL["frame"], sw=0.2)

    return p


def preview_layer():
    v = Preview()
    v.screws(W)
    v.light(LINK_X, LINK_Y)
    for i in range(NUM_STAGES):
        x = X_START + i * X_STEP
        for y in (VOLT_Y, TIME_Y):
            v.rect(x + SLIDER_DX - 4, y - 25, 8, 50, "#28282c")
        v.light(x + SLIDER_DX - LED_DX, LED_Y)
        v.light(x + SLIDER_DX + LED_DX, LED_Y, "#b03030")
        for k, y in enumerate(BTN_Y):
            v.btn(x + BTN_DX[0], y)
            if k != 3:          # Reihe ENABLE hat nur einen Taster
                v.btn(x + BTN_DX[1], y)
        v.trim(x + CURVE_DX, CURVE_Y)
        v.btn(x + SHAPE_DX, CURVE_Y)
        v.rect(x + SUB_DX - 4.5, TRANGE_Y - 4.5, 9, 9, "#28282c")
        v.knob(x + SUB_DX, RANGE_Y, d=10.0)
    return v.layer()


if __name__ == "__main__":
    run("Scacchi", "res/Scacchi.svg", build, preview_layer, LAYOUT)
