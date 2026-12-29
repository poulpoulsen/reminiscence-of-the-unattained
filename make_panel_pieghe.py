#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Pieghe (Expander fuer Panneggio, 14 HP).

Erzeugt res/Pieghe.svg: Grundflaeche, Rahmen und Beschriftung. Regler, Buchsen,
LINK-Licht und die Kanalnummer zeichnet der C++-Code darueber.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/PiegheLayout.hpp, und PiegheWidget (Pieghe.cpp) liest sie von dort.
Position aendern: hier, Skript ausfuehren, Plugin neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Aufbau: eine Zeile je Faltung (Nummer in der Mitte), links POSITION, rechts
AMOUNT, jeweils Regler, Abschwaecher (ATT) und CV-Buchse.

Aufruf:
    python3 make_panel_pieghe.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_pieghe.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_BRAND, FS_CTRL,
                          PLUGIN_NAME, Layout, Panel, Preview, run, panel_width,
                          HP_MM, PANEL_H)

HP = 14
W = panel_width(HP)        # 71,12 mm
CX = W / 2.0

Y_TITLE = 3.5
Y_PLUGIN = 6.9
Y_SUBTITLE = 9.3

# Schrauben etwas weiter innen als Racks Standard: oben auf Hoehe des Namens,
# unten mit gleichem Abstand zum Rand. Seitlich buendig mit den Rahmen (3 mm),
# die Schraube ist 1 HP breit
SCREW_X = (3.0 + HP_MM / 2, W - 3.0 - HP_MM / 2)
SCREW_Y = (Y_TITLE, PANEL_H - Y_TITLE)

# LINK-Licht und Nummer des angezeigten Kanals
LINK_Y = 14.5
LINK_LIGHT_X = CX - 14.0
LINK_LABEL_X = LINK_LIGHT_X + 2.3
CH_LABEL_X = CX + 1.5
CH_NUMBER_X = CX + 14.2

# Zwei Rahmen, dazwischen die Nummern der Faltungen
FRAME_W = 29.6
FRAME_X0 = (3.0, W - 3.0 - FRAME_W)
FRAME_TOP, FRAME_BOTTOM = 18.5, 121.5
KNOB_X = tuple(x + 6.4 for x in FRAME_X0)
ATT_X = tuple(x + 15.7 for x in FRAME_X0)
CV_X = tuple(x + 24.0 for x in FRAME_X0)
HEAD_Y = 21.2              # Oberkante Rahmentitel
COLHEAD_Y = 27.6
ROW_Y0, ROW_STEP = 36.0, 19.0
NUM_FOLDS = 5
FS_NUMBER = 3.4

LAYOUT = Layout("src/PiegheLayout.hpp", "PiegheLayout",
                "SCREW_X SCREW_Y LINK_LIGHT_X LINK_Y CH_NUMBER_X KNOB_X ATT_X CV_X ROW_Y0 ROW_STEP",
                globals())

HEADS = ("POSITION", "AMOUNT")


def build(te):
    p = Panel(te, W)
    blue = COL["sec_a"]    # gehoert zum Falter, wie bei Panneggio

    p.text(CX, Y_TITLE, "PIEGHE", FS_TITLE, COL["ink"])
    p.text(CX, Y_PLUGIN, PLUGIN_NAME, FS_BRAND, COL["ink_soft"])
    p.text(CX, Y_SUBTITLE, "single folds", FS_BRAND, COL["ink_soft"])
    p.text(LINK_LABEL_X, LINK_Y, "LINK", FS_CTRL, COL["stage"], anchor="start")
    p.text(CH_LABEL_X, LINK_Y, "CHANNEL", FS_LABEL, COL["ink"], anchor="start")

    for i, head in enumerate(HEADS):
        x0 = FRAME_X0[i]
        p.frame_box(x0, x0 + FRAME_W, FRAME_TOP, FRAME_BOTTOM, band=blue)
        p.text(x0 + FRAME_W / 2.0, HEAD_Y, head, FS_HEAD, blue, valign="top")
        p.text(ATT_X[i], COLHEAD_Y, "ATT", FS_LABEL, blue)
        p.text(CV_X[i], COLHEAD_Y, "CV", FS_LABEL, blue)
        for k in range(1, NUM_FOLDS):
            y = ROW_Y0 + (k - 0.5) * ROW_STEP
            p.line("Linien", x0 + 2.0, y, x0 + FRAME_W - 2.0, y, "#c9c5ba", sw=0.2)
    for k in range(NUM_FOLDS):
        p.text(CX, ROW_Y0 + k * ROW_STEP, str(k + 1), FS_NUMBER, COL["ink"])
    return p


def preview_layer():
    v = Preview()
    v.screws(W, xs=SCREW_X, ys=SCREW_Y)
    v.light(LINK_LIGHT_X, LINK_Y)
    v.nvg_text(CH_NUMBER_X + 1.0, LINK_Y, "1", 11.0, COL["ink"])
    for k in range(NUM_FOLDS):
        y = ROW_Y0 + k * ROW_STEP
        for i, value in enumerate((0.5, 1.0)):
            v.knob(KNOB_X[i], y, d=10.0, value=value)
            v.trim(ATT_X[i], y)
            v.jack(CV_X[i], y)
    return v.layer()


if __name__ == "__main__":
    run("Pieghe", "res/Pieghe.svg", build, preview_layer, LAYOUT)
