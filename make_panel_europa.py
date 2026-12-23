#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Europa (vier Huellkurvengeneratoren mit VCA, 23 HP).

Erzeugt res/Europa.svg als Hintergrund-Panel fuer VCV Rack: Grundflaeche,
Rahmen (Kopfbereich, vier Stages, Buchsenblock, PHASOR- und OR-Streifen),
dunkle Namensbaender und Ausgangsplatten sowie alle festen Beschriftungen.

Weiterhin im C++-Code (EuropaWidget) gezeichnet, weil sie sich bewegen:
Regler, Schalter, Buchsen, GEN-Wahlknopf, ACTIVATE, Status-/Auswahl-LEDs,
blaue Zeilen-Hervorhebung des angezeigten Generators und die gruenen
ON-Felder hinter den Schalterstellungen. Die ON-Felder schreiben ihren Text
selbst noch einmal darueber (sonst wuerde das Feld die SVG-Schrift
verdecken) - Text und Position muessen deshalb hier und in
EuropaOnIndicator uebereinstimmen.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/EuropaLayout.hpp, und EuropaWidget (Europa.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Beschriftungen sind MITTIG an ihrer y-Position verankert (wie bisher
PanelLabel im C++). Die Buchsenbeschriftung bleibt UEBER der obersten
Buchsenreihe: die vier Reihen liegen nur 9,3 mm auseinander, darunter ist
kein Platz.

Aufruf:
    python3 make_panel_europa.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_europa.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_SMALL, FS_TINY, FS_BRAND,
                          PLUGIN_NAME, HP_MM, PANEL_H, Layout, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an EuropaWidget)
# ---------------------------------------------------------------------------
HP = 23
W = panel_width(HP)                    # 116,84 mm
MAIN_CX = 50.8                         # Mitte des 20-HP-Hauptblocks

# Kopfzeile: Name oben, Pluginname und Untertitel nebeneinander darunter
# (breites Modul, die Rahmen beginnen schon bei y = 10,5)
Y_TITLE = 3.5
Y_BRAND = 7.9
SUBTITLE = "quad function generator"
BRAND_GAP = 5.0                        # Abstand Pluginname | Untertitel (Punkt mittig)

LEFT, RIGHT = 2.3, 99.3                # Aussenkanten des Hauptblocks

# Kopfbereich (GEN-Block | Generator-Schalter)
HEAD_TOP, HEAD_BOT = 10.5, 29.5
GEN_BLOCK_X1 = 41.0
SW_BLOCK_X0 = 43.5
HEADER_Y, HEADER_LBL_Y = 18.5, 27.4
GEN_X, ACT_X = 14.0, 31.0
SW_X = (51.5, 72.5, 87.0)              # MODE, RETRIG D, LOOP
SIDE_DX = 4.5                          # Stellungsbeschriftung links ausgerichtet
POS_DY = 4.0                           # zweistufige Schalter
LOOP_DY = 4.5                          # dreistufiger LOOP-Schalter
ON_DX = 3.8                            # gruene ON-Felder: linke Kante neben dem Schalter
ON_W = (9.0, 4.0, 6.0)                 # Breite bei MODE, RETRIG D, LOOP
ON_H = 3.2

# Stages
STAGE_X = (13.3, 38.3, 63.3, 88.3)
STAGE_W = 22.0
STAGE_TOP, STAGE_H = 31.0, 52.3
BAND_INSET, BAND_H = 0.7, 6.2
NAME_Y = 34.3
LEVEL_Y, LEVEL_LBL_Y = 42.5, 47.6
TIME_Y, TIME_LBL_Y = 55.6, 62.6
RANGE_Y = 68.8
CURVE_Y, CURVE_LBL_Y = 76.3, 81.4
STAGE_NAMES = ("DELAY", "ATTACK", "HOLD", "RELEASE")

# Buchsenblock
JACK_TOP, JACK_BOT = 84.6, 126.3
PLATE_X0, PLATE_X1, PLATE_Y0, PLATE_Y1 = 68.0, 97.8, 85.4, 125.5
JACK_X = (13.0, 23.0, 33.0, 43.0, 53.0, 63.0, 73.0, 83.0, 93.0)
JACK_Y = (93.0, 102.3, 111.6, 120.9)
JACK_LBL_Y = 87.2
JACK_NAMES = ("T1/GATE", "TRIG", "TIME CV", "LEVEL CV", "HOLD CV", "VCA IN",
              "VCA OUT", "ENV", "EOC")
N_INPUT_COLS = 6
GEN_NUM_X = 7.6
LED_X = 5.0
LED_RUN_DY, LED_SEL_DY = -2.4, 2.2     # Status- / Auswahl-LED zur Buchsenreihe

# Rechter Streifen (PHASOR oben, OR unten)
OR_PLATE_W = 10.0
OR_PAD = 1.5
OR_STRIP_W = OR_PLATE_W + 2 * OR_PAD
OR_STRIP_X = W - 2.3 - OR_STRIP_W     # 101,54
OR_X = OR_STRIP_X + OR_STRIP_W / 2.0   # 108,04
OR_BLOCK_TOP = (85.4, 105.4)
OR_NAMES = ("OR 1+2", "OR 3+4")
OR_JACK_DY, OR_QUAD_DY = 9.5, 17.0     # Buchse / QUAD-Taster unter OR_BLOCK_TOP
PH_TOP, PH_BOT = 10.5, 82.6
PH_LABELS = ((13.6, "PHASOR", "ink"), (28.6, "OUT", "ink"),
             (42.4, "NUM", "stage"), (55.4, "DEN", "stage"), (68.4, "OFFSET", "stage"))


PH_SW_Y, PH_OUT_Y = 21.0, 35.0         # Schalter PHASOR, Taster OUT
PH_TRIM_Y = (48.0, 61.0, 74.0)         # Trimmer NUM, DEN, OFFSET
PEND_DX, PEND_Y = 4.2, 52.0            # gelbe LED (Ratio-Wechsel steht an)
SCREW_MARGIN = 1.0                     # Schrauben 1 mm vom Seitenrand

# Werte, die der C++-Code braucht -> src/EuropaLayout.hpp
LAYOUT = Layout("src/EuropaLayout.hpp", "EuropaLayout",
                "RIGHT STAGE_X LEVEL_Y TIME_Y RANGE_Y CURVE_Y HEADER_Y GEN_X ACT_X "
                "SW_X POS_DY LOOP_DY ON_DX ON_W ON_H JACK_X JACK_Y LED_X LED_RUN_DY "
                "LED_SEL_DY OR_X OR_BLOCK_TOP OR_JACK_DY OR_QUAD_DY PH_SW_Y PH_OUT_Y "
                "PH_TRIM_Y PEND_DX PEND_Y SCREW_MARGIN",
                globals())


def build(te):
    p = Panel(te, W)
    ink, stage, plate_ink = COL["ink"], COL["stage"], COL["plate_ink"]

    # --- Kopfzeile: Name ueber dem Hauptblock wie bisher (x = 50,8)
    p.text(MAIN_CX, Y_TITLE, "EUROPA", FS_TITLE, ink)
    w1 = te.width(PLUGIN_NAME, FS_BRAND)
    w2 = te.width(SUBTITLE, FS_BRAND)
    x0 = W / 2.0 - (w1 + BRAND_GAP + w2) / 2.0
    p.text(x0, Y_BRAND, PLUGIN_NAME, FS_BRAND, COL["ink_soft"], anchor="start")
    p.add("Beschriftung", f'<circle cx="{x0 + w1 + BRAND_GAP / 2:.3f}" cy="{Y_BRAND:.3f}" '
                          f'r="0.35" fill="{COL["ink_soft"]}"/>')
    p.text(x0 + w1 + BRAND_GAP, Y_BRAND, SUBTITLE, FS_BRAND, COL["ink_soft"], anchor="start")

    # --- Kopfbereich
    p.frame_box(LEFT, GEN_BLOCK_X1, HEAD_TOP, HEAD_BOT)
    p.frame_box(SW_BLOCK_X0, RIGHT, HEAD_TOP, HEAD_BOT)
    p.text(GEN_X, HEADER_LBL_Y, "GEN", FS_LABEL, ink)
    p.text(ACT_X, HEADER_LBL_Y, "ACTIVATE", FS_LABEL, ink)
    for x, s in zip(SW_X, ("MODE", "RETRIG D", "LOOP")):
        p.text(x, HEADER_LBL_Y, s, FS_LABEL, ink)
    # Stellungen (MODE, RETRIG D: oben/unten; LOOP: drei Stellungen).
    # Gleicher Text wie in EuropaOnIndicator (ON-Feld schreibt ihn neu).
    for x, top, bot in ((SW_X[0], "SUSTAIN", "ONE-SHOT"), (SW_X[1], "ON", "OFF")):
        p.text(x + SIDE_DX, HEADER_Y - POS_DY, top, FS_SMALL, ink, anchor="start")
        p.text(x + SIDE_DX, HEADER_Y + POS_DY, bot, FS_SMALL, ink, anchor="start")
    for dy, s in ((-LOOP_DY, "FREE"), (0.0, "GATE"), (LOOP_DY, "OFF")):
        p.text(SW_X[2] + SIDE_DX, HEADER_Y + dy, s, FS_SMALL, ink, anchor="start")

    # --- Stages
    for x, name in zip(STAGE_X, STAGE_NAMES):
        fx0, fx1 = x - STAGE_W / 2.0, x + STAGE_W / 2.0
        p.frame_box(fx0, fx1, STAGE_TOP, STAGE_TOP + STAGE_H)
        p.plate_box(fx0 + BAND_INSET, fx1 - BAND_INSET,
                    STAGE_TOP + BAND_INSET, STAGE_TOP + BAND_INSET + BAND_H)
        p.text(x, NAME_Y, name, FS_HEAD, plate_ink)
        p.text(x, LEVEL_LBL_Y, "LEVEL", FS_LABEL, stage)
        p.text(x, TIME_LBL_Y, "TIME", FS_LABEL, stage)
        p.text(x, CURVE_LBL_Y, "CURVE", FS_LABEL, stage)

    # --- Buchsenblock
    p.frame_box(LEFT, RIGHT, JACK_TOP, JACK_BOT)
    p.plate_box(PLATE_X0, PLATE_X1, PLATE_Y0, PLATE_Y1)
    for i, (x, s) in enumerate(zip(JACK_X, JACK_NAMES)):
        p.text(x, JACK_LBL_Y, s, FS_SMALL, ink if i < N_INPUT_COLS else plate_ink)
    for g, y in enumerate(JACK_Y):
        p.text(GEN_NUM_X, y, str(g + 1), FS_HEAD, ink)

    # --- PHASOR-Streifen
    p.frame_box(OR_STRIP_X, OR_STRIP_X + OR_STRIP_W, PH_TOP, PH_BOT)
    for y, s, c in PH_LABELS:
        p.text(OR_X, y, s, FS_TINY, COL[c])

    # --- OR-Streifen
    p.frame_box(OR_STRIP_X, OR_STRIP_X + OR_STRIP_W, JACK_TOP, JACK_BOT)
    p.plate_box(OR_X - OR_PLATE_W / 2.0, OR_X + OR_PLATE_W / 2.0, PLATE_Y0, PLATE_Y1)
    for t, s in zip(OR_BLOCK_TOP, OR_NAMES):
        p.text(OR_X, t + 3.0, s, FS_SMALL, plate_ink)

    return p


def preview_layer():
    v = Preview()
    # Schrauben wie in EuropaWidget
    for sx in (SCREW_MARGIN, W - SCREW_MARGIN - HP_MM):
        for sy in (0.0, PANEL_H - HP_MM):
            v.circ(sx + HP_MM / 2, sy + HP_MM / 2, 4.6, "#bdbdbd")
    v.knob(GEN_X, HEADER_Y, d=14.0)
    v.rect(ACT_X - 4, HEADER_Y - 4, 8, 8, "#5ad86e", r=0.5)
    for x in SW_X[:2]:
        v.rect(x - 1.7, HEADER_Y - 3.6, 3.4, 7.2, "#9a9a9a", r=0.4)
    v.rect(SW_X[2] - 1.7, HEADER_Y - 4.8, 3.4, 9.6, "#9a9a9a", r=0.4)
    # ON-Felder wie bei MODE = SUSTAIN, LOOP = FREE (Lage pruefen)
    v.rect(SW_X[0] + ON_DX, HEADER_Y - POS_DY - ON_H / 2, ON_W[0], ON_H, "#5adc6e88", r=0.3)
    v.rect(SW_X[2] + ON_DX, HEADER_Y - LOOP_DY - ON_H / 2, ON_W[2], ON_H, "#5adc6e88", r=0.3)
    for x in STAGE_X:
        v.trim(x, LEVEL_Y)
        v.knob(x, TIME_Y, d=8.0)
        v.rect(x - 4.5, RANGE_Y - 3.0, 9.0, 6.0, "#28282c", r=0.8)
        v.trim(x, CURVE_Y)
    for y in JACK_Y:
        for x in JACK_X:
            v.jack(x, y)
        v.light(LED_X, y + LED_RUN_DY)
        v.light(LED_X, y + LED_SEL_DY, "#2866ff")
    v.rect(OR_X - 1.7, PH_SW_Y - 3.6, 3.4, 7.2, "#9a9a9a", r=0.4)
    v.rect(OR_X - 3, PH_OUT_Y - 3, 6, 6, "#28282c", r=0.8)
    for y in PH_TRIM_Y:
        v.trim(OR_X, y)
    v.light(OR_X + PEND_DX, PEND_Y, "#e6c228")
    for t in OR_BLOCK_TOP:
        v.jack(OR_X, t + OR_JACK_DY)
        v.rect(OR_X - 3, t + OR_QUAD_DY - 3, 6, 6, "#28282c", r=0.8)
    return v.layer()


if __name__ == "__main__":
    run("Europa", "res/Europa.svg", build, preview_layer, LAYOUT)
