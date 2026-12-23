#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Campi (Expander fuer Partita: Bandfolger + Bandbreite, 16 HP).

Erzeugt res/Campi.svg als Hintergrund-Panel fuer VCV Rack: Grundflaeche,
Rahmen, Ausgangsplatte und alle Beschriftungen. Regler, Buchsen und das
LINK-Licht zeichnet weiterhin der C++-Code darueber.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/CampiLayout.hpp, und CampiWidget (Campi.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Beschriftungen sind MITTIG an der jeweiligen y-Position verankert (wie
bisher PanelLabel im C++). Die Rahmen mischen ODD- und EVEN-Baender und
haben deshalb kein farbiges Kopfband.

Aufruf:
    python3 make_panel_campi.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_campi.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_BRAND, FS_CTRL,
                          PLUGIN_NAME, Layout, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an CampiWidget)
# ---------------------------------------------------------------------------
HP = 16
W = panel_width(HP)        # 81,28 mm
HALF = W / 2.0             # linke Haelfte = bisheriges 8-HP-Panel (40,64 mm)
CX = W / 2.0               # Mitte des ganzen Panels (Name, LINK)
LCX = HALF / 2.0           # Mitte der linken Haelfte

# Kopfzeile (Pluginname und Untertitel untereinander wie Minerva)
Y_TITLE = 3.5
Y_PLUGIN = 6.9
Y_SUBTITLE = 9.3

# LINK-Licht mittig unter dem Namen, Beschriftung rechts daneben
LINK_LIGHT_X, LINK_Y = CX - 4.0, 15.0
LINK_LABEL_X = CX - 1.5

# Linke Haelfte: Folger
COL_ODD, COL_EVEN = LCX - 9.0, LCX + 9.0
KNOB_FRAME = (2.5, HALF - 2.5, 19.0, 19.0 + 19.5)
KNOB_Y = 27.0
# Mitte der Beschriftung unter Regler/Buchse. Im C++ lag PanelLabel UEBER dem
# Bauteil; als Panel-SVG liegt die Schrift darunter -> Oberkante knapp unter
# dem Rand (RoundBlackKnob r 5 mm, Buchse r ~ 4,2 mm).
KNOB_LABEL_DY = 6.4        # vorher 5,8
ENV_FRAME = (2.5, HALF - 2.5, 42.0, 42.0 + 80.0)
ENV_HEAD_Y = 43.5          # Oberkante Rahmentitel
ENV_PLATE = (4.5, HALF - 4.5, 47.0, 47.0 + 72.5)
OUT_Y0, OUT_STEP = 52.5, 14.5
OUT_LABEL_DY = 5.0         # wie Asdrubale (Rack-Test 2026-12-18, zwischendurch 5,4)
NAMES = ("A 100", "B 200", "C 350", "D 500", "E 700",
         "F 1k", "G 1k4", "H 2k", "I 3k2", "J 7k")
NUM_BANDS = 10

# Rechte Haelfte: Bandbreite B-I
BX0 = HALF + 0.5
BW = W - 2.5 - BX0
BW_FRAME = (BX0, BX0 + BW, 19.0, 19.0 + 103.0)
BW_HEAD_Y = 20.5           # Oberkante Rahmentitel
NAME_X, KNOB_X, CV_X = BX0 + 7.0, BX0 + 19.0, BX0 + BW - 8.0
BW_COLHEAD_Y = 26.5
ROW_Y0, ROW_STEP = 33.5, 11.5
NUM_BW = 8
BAND_B = 1


# Werte, die der C++-Code braucht -> src/CampiLayout.hpp
LAYOUT = Layout("src/CampiLayout.hpp", "CampiLayout",
                "LINK_LIGHT_X LINK_Y COL_ODD COL_EVEN KNOB_Y OUT_Y0 OUT_STEP KNOB_X "
                "CV_X ROW_Y0 ROW_STEP",
                globals())


def is_odd(b):
    """ODD-Baender A C E G I (Index 0, 2, 4 ...), wie partita::isOdd()."""
    return b % 2 == 0


def out_pos(b):
    x = COL_ODD if is_odd(b) else COL_EVEN
    return x, OUT_Y0 + (b // 2) * OUT_STEP


def build(te):
    p = Panel(te, W)

    def lab(x, y, s, color):
        p.text(x, y, s, FS_LABEL, color)

    # --- Kopfzeile
    p.text(CX, Y_TITLE, "CAMPI", FS_TITLE, COL["ink"])
    p.text(CX, Y_PLUGIN, PLUGIN_NAME, FS_BRAND, COL["ink_soft"])
    p.text(CX, Y_SUBTITLE, "band follower & bandwidth", FS_BRAND, COL["ink_soft"])
    p.text(LINK_LABEL_X, LINK_Y, "LINK", FS_CTRL, COL["stage"], anchor="start")

    # --- Folger: ATTACK / RELEASE
    p.frame_box(*KNOB_FRAME)
    lab(COL_ODD, KNOB_Y + KNOB_LABEL_DY, "ATTACK", COL["ink"])
    lab(COL_EVEN, KNOB_Y + KNOB_LABEL_DY, "RELEASE", COL["ink"])

    # --- Folger-Ausgaenge A-J auf dunkler Platte
    p.frame_box(*ENV_FRAME)
    p.text(LCX, ENV_HEAD_Y, "ENVELOPE OUT", FS_HEAD, COL["ink"], valign="top")
    p.plate_box(*ENV_PLATE)
    for b in range(NUM_BANDS):
        x, y = out_pos(b)
        lab(x, y + OUT_LABEL_DY, NAMES[b], COL["plate_a"] if is_odd(b) else COL["plate_b"])

    # --- Bandbreite B-I
    p.frame_box(*BW_FRAME)
    p.text(BX0 + BW / 2.0, BW_HEAD_Y, "BANDWIDTH", FS_HEAD, COL["ink"], valign="top")
    lab(KNOB_X, BW_COLHEAD_Y, "Q", COL["ink"])
    lab(CV_X, BW_COLHEAD_Y, "Q CV", COL["ink"])
    for i in range(NUM_BW):
        b = BAND_B + i
        y = ROW_Y0 + i * ROW_STEP
        lab(NAME_X, y, NAMES[b], COL["sec_a"] if is_odd(b) else COL["sec_b"])

    return p


def preview_layer():
    v = Preview()
    v.screws(W)
    v.light(LINK_LIGHT_X, LINK_Y)
    v.knob(COL_ODD, KNOB_Y, d=10.0)
    v.knob(COL_EVEN, KNOB_Y, d=10.0)
    for b in range(NUM_BANDS):
        v.jack(*out_pos(b))
    for i in range(NUM_BW):
        y = ROW_Y0 + i * ROW_STEP
        v.knob(KNOB_X, y, d=8.0)
        v.jack(CV_X, y)
    return v.layer()


if __name__ == "__main__":
    run("Campi", "res/Campi.svg", build, preview_layer, LAYOUT)
