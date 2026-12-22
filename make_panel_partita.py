#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Partita (polyphone 10-Band-Filterbank, 22 HP).

Erzeugt res/Partita.svg als Hintergrund-Panel fuer VCV Rack: Grundflaeche,
Rahmen, Ausgangsplatten und alle Beschriftungen. Pegelregler, Buchsen sowie
Kanalwahl und ACTIVATE zeichnet weiterhin der C++-Code darueber.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/PartitaLayout.hpp, und PartitaWidget (Partita.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Beschriftungen sind MITTIG an der jeweiligen y-Position verankert (wie
bisher PanelLabel im C++). Die Rahmen mischen ODD- und EVEN-Baender und
haben deshalb kein farbiges Kopfband; die Bandfarbe tragen Buchstabe und
Frequenz jeder Spalte (Schachbrett).

Aufruf:
    python3 make_panel_partita.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_partita.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_BRAND, PLUGIN_NAME,
                          Layout, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an PartitaWidget)
# ---------------------------------------------------------------------------
HP = 22
W = panel_width(HP)        # 111,76 mm
CX = W / 2.0

# Kopfzeile (Pluginname und Untertitel untereinander wie Minerva)
Y_TITLE = 3.5
Y_PLUGIN = 6.9
Y_SUBTITLE = 9.3

# Kanalwahl, Mitte y = 19 mm (wie Minerva)
SEL_X, ACT_X, SEL_Y = CX - 18.0, CX + 18.0, 19.0
CH_LABEL_Y = 27.5          # Rack-Test 2026-12-18: 27,0 lag zu knapp am Wahlknopf

# Zehn Spalten A-J im 10-mm-Raster
NUM_BANDS = 10
COL_X0 = (W - 9 * 10.0) / 2.0
COL_STEP = 10.0
LETTERS = ("A", "B", "C", "D", "E", "F", "G", "H", "I", "J")
FREQS = ("100", "200", "350", "500", "700", "1k", "1k4", "2k", "3k2", "7k")
LETTER_Y, FREQ_Y, KNOB_Y, CV_Y, OUT_Y = 32.0, 36.0, 44.0, 60.0, 76.0
BAND_FRAME = (3.0, W - 3.0, 29.5, 29.5 + 54.0)
BAND_PLATE = (5.0, W - 5.0, OUT_Y - 5.0, OUT_Y + 5.0)

# Untere Reihe: Eingaenge links, Ausgaenge rechts
IO_TOP, IO_H = 88.0, 24.0
IO_Y = 100.0
IO_LABEL_Y = IO_Y + 5.0    # Buchsenbeschriftung 5,0 mm unter der Mitte wie Asdrubale (vorher 106)
IO_HEAD_Y = 90.0           # Oberkante Rahmentitel
IN_W, OUT_W = 32.0, 70.0
IN_X, LVL_X = 11.0, 27.0
OUT_L = W - 3.0 - OUT_W
OUT_PLATE = (OUT_L + 2.5, OUT_L + OUT_W - 2.5, 94.5, 94.5 + 15.0)
BANDS_X = W - 63.0
ODD_X, EVEN_X, SUM_X = W - 47.0, W - 31.0, W - 15.0


# Werte, die der C++-Code braucht -> src/PartitaLayout.hpp
LAYOUT = Layout("src/PartitaLayout.hpp", "PartitaLayout",
                "SEL_X ACT_X SEL_Y COL_X0 COL_STEP KNOB_Y CV_Y OUT_Y IO_Y IN_X LVL_X "
                "BANDS_X ODD_X EVEN_X SUM_X",
                globals())


def band_x(b):
    return COL_X0 + b * COL_STEP


def is_odd(b):
    """ODD-Baender A C E G I (Index 0, 2, 4 ...), wie partita::isOdd()."""
    return b % 2 == 0


def build(te):
    p = Panel(te, W)

    def lab(x, y, s, color, size=FS_LABEL):
        p.text(x, y, s, size, color)

    # --- Kopfzeile
    p.text(CX, Y_TITLE, "PARTITA", FS_TITLE, COL["ink"])
    p.text(CX, Y_PLUGIN, PLUGIN_NAME, FS_BRAND, COL["ink_soft"])
    p.text(CX, Y_SUBTITLE, "10-band filter bank", FS_BRAND, COL["ink_soft"])

    # --- Kanalwahl
    lab(SEL_X, CH_LABEL_Y, "CHANNEL", COL["ink"])
    lab(ACT_X, CH_LABEL_Y, "ACTIVATE", COL["ink"])

    # --- Baender A-J
    p.frame_box(*BAND_FRAME)
    p.plate_box(*BAND_PLATE)
    for b in range(NUM_BANDS):
        x = band_x(b)
        col = COL["sec_a"] if is_odd(b) else COL["sec_b"]
        lab(x, LETTER_Y, LETTERS[b], col, FS_HEAD)
        lab(x, FREQ_Y, FREQS[b], col)
    # Zeilenbeschriftung mittig zwischen den Reihen
    lab(CX, (KNOB_Y + CV_Y) / 2.0 + 0.5, "LEVEL CV", COL["ink"])
    lab(CX, (CV_Y + OUT_Y) / 2.0 + 0.5, "BAND OUT", COL["ink"])

    # --- Eingaenge
    p.frame_box(3.0, 3.0 + IN_W, IO_TOP, IO_TOP + IO_H)
    p.text(6.5, IO_HEAD_Y, "INPUTS", FS_HEAD, COL["ink"], anchor="start", valign="top")
    lab(IN_X, IO_LABEL_Y, "IN", COL["ink"])
    lab(LVL_X, IO_LABEL_Y, "LVL POLY", COL["ink"])

    # --- Ausgaenge
    p.frame_box(OUT_L, OUT_L + OUT_W, IO_TOP, IO_TOP + IO_H)
    p.text(OUT_L + 3.5, IO_HEAD_Y, "OUTPUTS", FS_HEAD, COL["ink"], anchor="start", valign="top")
    p.plate_box(*OUT_PLATE)
    lab(BANDS_X, IO_LABEL_Y, "BANDS", COL["plate_ink"])
    lab(ODD_X, IO_LABEL_Y, "ODD", COL["plate_a"])
    lab(EVEN_X, IO_LABEL_Y, "EVEN", COL["plate_b"])
    lab(SUM_X, IO_LABEL_Y, "SUM", COL["plate_ink"])

    return p


def preview_layer():
    v = Preview()
    v.screws(W)
    v.knob(SEL_X, SEL_Y, d=14.0)
    v.rect(ACT_X - 4, SEL_Y - 4, 8, 8, "#5ad86e", r=0.5)
    for b in range(NUM_BANDS):
        x = band_x(b)
        v.knob(x, KNOB_Y, d=8.0)
        v.jack(x, CV_Y)
        v.jack(x, OUT_Y)
    for x in (IN_X, LVL_X, BANDS_X, ODD_X, EVEN_X, SUM_X):
        v.jack(x, IO_Y)
    return v.layer()


if __name__ == "__main__":
    run("Partita", "res/Partita.svg", build, preview_layer, LAYOUT)
