#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Panneggio (Wavefolder, 12 HP).

Erzeugt res/Panneggio.svg als Hintergrund-Panel fuer VCV Rack: Grundflaeche,
Rahmen, Ausgangsplatte und alle Beschriftungen. Regler, Buchsen sowie
Kanalwahl und ACTIVATE zeichnet der C++-Code darueber.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/PanneggioLayout.hpp, und PanneggioWidget (Panneggio.cpp) liest sie von dort.
Position aendern: hier, Skript ausfuehren, Plugin neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Aufbau: drei gleiche Spalten TIMBRE / SYMMETRY / ORDER, jede von oben nach
unten Regler, Abschwaecher (ATT), CV-Buchse. Darunter IN, TRI und OUT.
Farben: Blau = Falter (IN, TIMBRE, SYMMETRY), Rot = zweiter Former (TRI, ORDER).

Aufruf:
    python3 make_panel_panneggio.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_panneggio.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_BRAND, PLUGIN_NAME,
                          Layout, Panel, Preview, run, panel_width,
                          HP_MM, PANEL_H)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an PanneggioWidget)
# ---------------------------------------------------------------------------
HP = 12
W = panel_width(HP)        # 60,96 mm
CX = W / 2.0

Y_TITLE = 3.5
Y_PLUGIN = 6.9
Y_SUBTITLE = 9.3

FX0, FX1 = 3.0, W - 3.0

# Schrauben wie bei Pieghe: oben auf Hoehe des Namens, unten mit gleichem Abstand
# zum Rand, seitlich buendig mit den Rahmen (die Schraube ist 1 HP breit)
SCREW_X = (FX0 + HP_MM / 2, FX1 - HP_MM / 2)
SCREW_Y = (Y_TITLE, PANEL_H - Y_TITLE)

# Kanalwahl (wie Minerva)
CH_TOP, CH_BOTTOM = 12.0, 31.0
SEL_X, ACT_X, SEL_Y = 18.5, 42.5, 20.0
CH_LABEL_Y = 27.8          # Oberkante CHANNEL/ACTIVATE

# Drei Spalten
COL_TOP, COL_BOTTOM = 33.0, 97.0
COL_GAP = 0.9
COL_W = (FX1 - FX0 - 2 * COL_GAP) / 3.0
COL_X0 = tuple(FX0 + i * (COL_W + COL_GAP) for i in range(3))   # linke Rahmenkanten
COL_X = tuple(x + COL_W / 2.0 for x in COL_X0)                  # Spaltenmitten
HEAD_DY = 2.8              # Oberkante Spaltentitel (unter dem Kopfband)
KNOB_Y = 50.0
ATT_Y = 69.0
CV_Y = 85.5

# Untere Reihe, Buchsen in den Spaltenmitten
IO_TOP, IO_BOTTOM = 99.0, 121.5
IO_Y = 109.0
PLATE_UP, PLATE_DOWN = 6.6, 9.0

LBL_TRIM = 4.9
JACK_LBL = 6.1             # Mitte der Buchsenbeschriftung (Rack-Test 2026-12-28: 5,6 mm etwas zu hoch)

# Werte, die Panneggio.cpp braucht -> src/PanneggioLayout.hpp
LAYOUT = Layout("src/PanneggioLayout.hpp", "PanneggioLayout",
                "SCREW_X SCREW_Y SEL_X ACT_X SEL_Y COL_X KNOB_Y ATT_Y CV_Y IO_Y",
                globals())

COLUMNS = (("TIMBRE", "sec_a"), ("SYMMETRY", "sec_a"), ("ORDER", "sec_b"))
KNOB_VALUES = (0.0, 0.5, 0.0)   # Grundstellung, nur Vorschau


def build(te):
    p = Panel(te, W)

    # --- Kopfzeile
    p.text(CX, Y_TITLE, "PANNEGGIO", FS_TITLE, COL["ink"])
    p.text(CX, Y_PLUGIN, PLUGIN_NAME, FS_BRAND, COL["ink_soft"])
    p.text(CX, Y_SUBTITLE, "wavefolder", FS_BRAND, COL["ink_soft"])

    # --- Kanalwahl
    p.frame_box(FX0, FX1, CH_TOP, CH_BOTTOM)
    p.text(SEL_X, CH_LABEL_Y, "CHANNEL", FS_LABEL, COL["ink"], valign="top")
    p.text(ACT_X, CH_LABEL_Y, "ACTIVATE", FS_LABEL, COL["ink"], valign="top")

    # --- Spalten
    for x0, x, (title, ckey) in zip(COL_X0, COL_X, COLUMNS):
        sc = COL[ckey]
        p.frame_box(x0, x0 + COL_W, COL_TOP, COL_BOTTOM, band=sc)
        p.text(x, COL_TOP + HEAD_DY, title, FS_HEAD, sc, valign="top")
        p.text(x, ATT_Y + LBL_TRIM, "ATT", FS_LABEL, sc)
        p.text(x, CV_Y + JACK_LBL, "CV", FS_LABEL, sc)

    # --- Ein- und Ausgang
    p.frame_box(FX0, FX1, IO_TOP, IO_BOTTOM)
    p.text(COL_X[0], IO_Y + JACK_LBL, "IN", FS_LABEL, COL["sec_a"])
    p.text(COL_X[1], IO_Y + JACK_LBL, "TRI", FS_LABEL, COL["sec_b"])
    p.plate_box(COL_X0[2] + 1.4, FX1 - 1.4, IO_Y - PLATE_UP, IO_Y + PLATE_DOWN)
    p.text(COL_X[2], IO_Y + JACK_LBL, "OUT", FS_LABEL, COL["plate_ink"])
    return p


def preview_layer():
    v = Preview()
    v.screws(W, xs=SCREW_X, ys=SCREW_Y)
    v.select(SEL_X, SEL_Y)
    v.activate(ACT_X, SEL_Y)
    for x, value in zip(COL_X, KNOB_VALUES):
        v.knob(x, KNOB_Y, d=12.9, value=value, cls="RoundLargeBlackKnob")
        v.trim(x, ATT_Y)
        v.jack(x, CV_Y)
        v.jack(x, IO_Y)
    return v.layer()


if __name__ == "__main__":
    run("Panneggio", "res/Panneggio.svg", build, preview_layer, LAYOUT)
