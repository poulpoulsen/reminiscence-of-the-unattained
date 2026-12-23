#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Asdrubale (Frequenzschieber + Balanced Modulator, 20 HP).

Erzeugt res/Asdrubale.svg als Hintergrund-Panel fuer VCV Rack: Grundflaeche,
Sektionsrahmen, Ausgangsplatten und alle Beschriftungen. Regler, Buchsen,
der INT/EXT-Schalter sowie Kanalwahl und ACTIVATE zeichnet weiterhin der
C++-Code darueber.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/AsdrubaleLayout.hpp, und AsdrubaleWidget (Asdrubale.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Beschriftungen sind hier MITTIG an der jeweiligen y-Position verankert
(wie bisher PanelLabel im C++), nicht ueber Panel.label(): die Regler-
abstaende (+6,2/+7,5 mm) sind im Rack abgenommen. Buchsenbeschriftung
siehe JACK_LBL.

Aufruf:
    python3 make_panel_asdrubale.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_asdrubale.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_BRAND, PLUGIN_NAME,
                          Layout, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an AsdrubaleWidget)
# ---------------------------------------------------------------------------
HP = 20
W = panel_width(HP)        # 101,6 mm
CX = W / 2.0

# Kopfzeile: Pluginname und Untertitel untereinander (zwischen Kanalwahl
# links und ACTIVATE rechts ist nur ca. 54 mm Platz)
Y_TITLE = 3.5
Y_PLUGIN = 6.9
Y_SUBTITLE = 9.3

# Kanalwahl neben dem Namen (gemeinsam fuer beide Sektionen)
SEL_X, ACT_X, SEL_Y = 17.0, W - 17.0, 11.0
CH_LABEL_Y = 19.5          # Rack-Test 2026-12-18: 19,0 lag zu knapp am Wahlknopf

# Raster beider Sektionen relativ zur Rahmenoberkante f
FX0, FX1 = 3.0, W - 3.0
HEAD_X = 6.5
HEAD_DY = 2.5              # Oberkante Sektionstitel (unter dem Kopfband)
KNOB_DY = 12.0
LBL_SMALL, LBL_BIG = 6.2, 7.5   # Mitte der Reglerbeschriftung unter der Reglermitte
# Mitte der Buchsenbeschriftung unter der Buchsenmitte. Im C++ lag PanelLabel
# UEBER der Buchse (4,8 mm); als Panel-SVG liegt die Schrift darunter und wuerde
# vom Buchsenrand angeschnitten. Rack-Test 2026-12-18: 5,4 mm liess zu viel Luft
# -> Mitte 5,0 mm (Oberkante ca. 4,2 mm, knapp unter dem Buchsenrand).
JACK_LBL = 5.0

# Frequenzschieber
FS_TOP, FS_H = 25.0, 54.5
FS_KNOB_X = (14.0, 38.0, 62.0)          # CTRL, REFERENCE, FM
GATE_X, REF_X = 78.0, 91.0
REF_SRC_X = 0.5 * (GATE_X + REF_X)      # Schalter REF SOURCE mittig darueber
FS_JACK_DY = 28.0
FS_JACK_X = (FS_KNOB_X[0], FS_KNOB_X[1], FS_KNOB_X[2], GATE_X, REF_X)
FS_JACK_LABELS = ("CTRL", "SIG", "MOD", "GATE", "REF")
FS_OUT_DY = 44.0
FS_PLATE = (5.0, W - 5.0)               # x0, x1; y: Ausgaenge -5 .. +8,5
FS_OUT_X = (20.0, 44.0, 82.0)
FS_OUT_LABELS = ("DIFF", "SUM", "REF OUT")

# Balanced Modulator
BM_TOP, BM_H = 82.0, 39.5
BM_KNOB_X = (16.0, 62.0)                # MODULATION, ZERO - RING
BM_JACK_DY = 29.0
BM_JACK_X = (16.0, 32.0, 48.0)
BM_JACK_LABELS = ("CTRL", "SIG", "REF")
BM_PLATE = (58.0, W - 5.0)
BM_OUT_X = (68.0, 86.0)
BM_OUT_LABELS = ("RING", "VAR")

PLATE_UP, PLATE_DOWN = 5.0, 8.5         # Platte relativ zur Ausgangsreihe


# Werte, die der C++-Code braucht -> src/AsdrubaleLayout.hpp
LAYOUT = Layout("src/AsdrubaleLayout.hpp", "AsdrubaleLayout",
                "SEL_X ACT_X SEL_Y KNOB_DY FS_TOP FS_KNOB_X REF_SRC_X FS_JACK_DY "
                "FS_JACK_X FS_OUT_DY FS_OUT_X BM_TOP BM_KNOB_X BM_JACK_DY BM_JACK_X "
                "BM_OUT_X",
                globals())


def build(te):
    p = Panel(te, W)

    def lab(x, y, s, color):
        p.text(x, y, s, FS_LABEL, color)

    # --- Kopfzeile
    p.text(CX, Y_TITLE, "ASDRUBALE", FS_TITLE, COL["ink"])
    p.text(CX, Y_PLUGIN, PLUGIN_NAME, FS_BRAND, COL["ink_soft"])
    p.text(CX, Y_SUBTITLE, "frequency shifter / balanced modulator", FS_BRAND, COL["ink_soft"])

    # --- Kanalwahl
    lab(SEL_X, CH_LABEL_Y, "CHANNEL", COL["ink"])
    lab(ACT_X, CH_LABEL_Y, "ACTIVATE", COL["ink"])

    # --- Frequenzschieber
    f = FS_TOP
    sc = COL["sec_a"]
    p.frame_box(FX0, FX1, f, f + FS_H, band=sc)
    p.text(HEAD_X, f + HEAD_DY, "FREQUENCY SHIFTER", FS_HEAD, sc, anchor="start", valign="top")
    ky = f + KNOB_DY
    lab(FS_KNOB_X[0], ky + LBL_SMALL, "CTRL", sc)
    lab(FS_KNOB_X[1], ky + LBL_BIG, "REFERENCE", sc)
    lab(FS_KNOB_X[2], ky + LBL_SMALL, "FM", sc)
    lab(REF_SRC_X, ky + LBL_SMALL, "REF SOURCE", sc)
    jy = f + FS_JACK_DY
    for x, s in zip(FS_JACK_X, FS_JACK_LABELS):
        lab(x, jy + JACK_LBL, s, sc)
    oy = f + FS_OUT_DY
    p.plate_box(FS_PLATE[0], FS_PLATE[1], oy - PLATE_UP, oy + PLATE_DOWN)
    for x, s in zip(FS_OUT_X, FS_OUT_LABELS):
        lab(x, oy + JACK_LBL, s, COL["plate_ink"])

    # --- Balanced Modulator
    f = BM_TOP
    sc = COL["sec_b"]
    p.frame_box(FX0, FX1, f, f + BM_H, band=sc)
    p.text(HEAD_X, f + HEAD_DY, "BALANCED MODULATOR", FS_HEAD, sc, anchor="start", valign="top")
    ky = f + KNOB_DY
    lab(BM_KNOB_X[0], ky + LBL_SMALL, "MODULATION", sc)
    lab(BM_KNOB_X[1], ky + LBL_BIG, "ZERO - RING", sc)
    jy = f + BM_JACK_DY
    for x, s in zip(BM_JACK_X, BM_JACK_LABELS):
        lab(x, jy + JACK_LBL, s, sc)
    p.plate_box(BM_PLATE[0], BM_PLATE[1], jy - PLATE_UP, jy + PLATE_DOWN)
    for x, s in zip(BM_OUT_X, BM_OUT_LABELS):
        lab(x, jy + JACK_LBL, s, COL["plate_ink"])

    return p


def preview_layer():
    v = Preview()
    v.screws(W)
    v.knob(SEL_X, SEL_Y, d=14.0)
    v.rect(ACT_X - 4, SEL_Y - 4, 8, 8, "#5ad86e", r=0.5)

    f = FS_TOP
    ky = f + KNOB_DY
    v.knob(FS_KNOB_X[0], ky, d=8.0)
    v.knob(FS_KNOB_X[1], ky, d=10.0)
    v.knob(FS_KNOB_X[2], ky, d=8.0)
    v.rect(REF_SRC_X - 5.5, ky - 2.5, 11, 5, "#cdcdc8", r=0.5)
    for x in FS_JACK_X:
        v.jack(x, f + FS_JACK_DY)
    for x in FS_OUT_X:
        v.jack(x, f + FS_OUT_DY)

    f = BM_TOP
    ky = f + KNOB_DY
    v.knob(BM_KNOB_X[0], ky, d=8.0)
    v.knob(BM_KNOB_X[1], ky, d=10.0)
    for x in BM_JACK_X + BM_OUT_X:
        v.jack(x, f + BM_JACK_DY)
    return v.layer()


if __name__ == "__main__":
    run("Asdrubale", "res/Asdrubale.svg", build, preview_layer, LAYOUT)
