#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Amilcare (struct Marf248TriggerExpander, 42 HP).

Erzeugt res/Amilcare.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsplatten, Trennlinien und alle Beschriftungen.
Buchsen und LINK-Licht zeichnet weiterhin der C++-Code darueber.

Stil, Farben, Schriftgroessen und Hilfsklassen kommen aus panel_common.py
(gleicher Ordner), damit alle Panels gleich aussehen.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/AmilcareLayout.hpp, und Marf248TriggerExpanderWidget (SofonisbaTriggerExpander.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.

Raster: 7 Spalten (A-G) im 27-mm-Abstand, symmetrisch um die Panelmitte,
7 Reihen ab y = 20 mm im 15-mm-Abstand; die Ausgangsreihen 3 und 4 haben
16,5 mm Abstand, damit ueber den Buchsen Platz fuer das Section-Band der
dunklen Platten bleibt.

Aufruf:
    python3 make_panel_amilcare.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_amilcare.py --preview      # zusaetzlich Vorschau mit Bauteilen

"""

from panel_common import (COL, FS_TITLE, FS_LABEL, FS_SMALL, FS_BRAND, LABEL_DY,
                          PLUGIN_NAME, Layout, Panel, Preview, run)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an Marf248TriggerExpanderWidget)
# ---------------------------------------------------------------------------
HP = 42
W = HP * 5.08

COL_PITCH = 27.0
COL_X = [W / 2.0 + (i - 3) * COL_PITCH for i in range(7)]   # Spalten A-G
ROW_Y = [20.0, 35.0, 51.5, 68.0, 83.0, 98.0, 113.0]          # Reihen 1-7

LINK_X = W / 2.0 - 3.0    # LINK-Licht unter dem Modulnamen
LINK_Y = 10.0

# Werte, die der C++-Code braucht -> src/AmilcareLayout.hpp
LAYOUT = Layout("src/AmilcareLayout.hpp", "AmilcareLayout",
                "COL_X ROW_Y LINK_X LINK_Y",
                globals())

CELL_HALF = 12.5          # halbe Rahmenbreite um eine Spalte (2 mm Luft zum Nachbarn)
SEP_DY = 9.0              # Trennlinie 9 mm unter einer Reihe (zwischen Label und naechster Buchse)

# Belegung: (Reihe 1-7, Spalte "A"-"G", Beschriftung, Farbe, Ausgang?)
# Farben wie bisher nach Funktion: System/Musikalisch = ink (wie SCALE/KEY auf
# Sofonisba), Section A/B, Stage-Modifier = stage. Ausgaenge stehen auf Platten.
JACKS = [
    # Reihe 1: System + Run Gates + Adress-CV
    (1, "A", "CLEAR",         "ink",   False),
    (1, "B", "RESET VAL",     "ink",   False),
    (1, "C", "PRESET",        "ink",   False),
    (1, "D", "RUN GATE A",    "sec_a", False),
    (1, "E", "RUN GATE B",    "sec_b", False),
    (1, "F", "ADDR CV",       "stage", False),
    # Reihe 2: Scale/Key + Range CV + Int/Ext
    (2, "A", "SCALE MAJ",     "ink",   False),
    (2, "B", "SCALE MIN",     "ink",   False),
    (2, "C", "SCALE CHR",     "ink",   False),
    (2, "D", "KEY CV",        "ink",   False),
    (2, "E", "RANGE CV",      "stage", False),
    (2, "F", "ADDR INT/EXT",  "stage", False),
    # Reihe 3: Start/End of Cycle (Ausgaenge) + Quant Glide + Continuous + EOS A
    (3, "A", "SOC A",         "plate_ink", True),
    (3, "B", "EOC A",         "plate_ink", True),
    (3, "C", "SOC B",         "plate_ink", True),
    (3, "D", "EOC B",         "plate_ink", True),
    (3, "E", "QUANT GLIDE",   "stage", False),
    (3, "F", "ADDR CONT",     "stage", False),
    (3, "G", "EOS A",         "plate_ink", True),
    # Reihe 4: Strobe + Address Recall + Volt Ext CH + Freeze + EOS B
    (4, "A", "STROBE A",      "sec_a", False),
    (4, "B", "STROBE B",      "sec_b", False),
    (4, "C", "ADDR RECALL A", "sec_a", False),
    (4, "D", "ADDR RECALL B", "sec_b", False),
    (4, "E", "VOLT EXT CH",   "stage", False),
    (4, "F", "ADDR FREEZE",   "stage", False),
    (4, "G", "EOS B",         "plate_ink", True),
    # Reihe 5: Advance + Skip/First/Last + Ratchet Offset
    (5, "A", "ADVANCE A",     "sec_a", False),
    (5, "B", "ADVANCE B",     "sec_b", False),
    (5, "C", "SKIP",          "stage", False),
    (5, "D", "FIRST",         "stage", False),
    (5, "E", "LAST",          "stage", False),
    (5, "F", "RATCHET OFS",   "stage", False),
    # Reihe 6: Stop/Sustain/Enable/Pulse + Ratchet
    (6, "A", "STOP",          "stage", False),
    (6, "B", "SUSTAIN",       "stage", False),
    (6, "C", "ENABLE",        "stage", False),
    (6, "D", "PULSE1",        "stage", False),
    (6, "E", "PULSE2",        "stage", False),
    (6, "F", "RATCHET",       "stage", False),
    # Reihe 7: Slope/Mute + Address Store + Time Ext CH + Ratchet Count
    (7, "A", "SLOPE",         "stage", False),
    (7, "B", "MUTE",          "stage", False),
    (7, "C", "ADDR STORE A",  "sec_a", False),
    (7, "D", "ADDR STORE B",  "sec_b", False),
    (7, "E", "TIME EXT CH",   "stage", False),
    (7, "F", "RATCHET CT",    "stage", False),
]


def cx(col):
    return COL_X["ABCDEFG".index(col)]


def ry(row):
    return ROW_Y[row - 1]


# ---------------------------------------------------------------------------
# Panel-Aufbau
# ---------------------------------------------------------------------------
def build(te):
    p = Panel(te, W)

    # --- Kopfzeile wie Sofonisba: Modulname, Pluginname, Untertitel, LINK
    p.text(W / 2.0, 3.5, "AMILCARE", FS_TITLE, COL["ink"])
    p.text(13.0, 6.3, PLUGIN_NAME, FS_BRAND, COL["ink_soft"], anchor="start")
    p.text(W - 13.0, 6.3, "trigger & modifier expander", FS_BRAND, COL["ink_soft"], anchor="end")
    p.text(LINK_X + 1.8, LINK_Y, "LINK", FS_SMALL, COL["ink"], anchor="start")

    top = 12.0
    bottom = ry(7) + LABEL_DY + 4.0          # unter der Beschriftung der Reihe 7
    sep = lambda r: ry(r) + SEP_DY            # Trennlinie unter Reihe r
    out_top = lambda r: ry(r) - 7.6           # Ausgangsfeld: Band + Luft ueber der Buchse
    out_bottom = lambda r: ry(r) + 7.8        # Ausgangsfeld: knapp unter der Beschriftung

    # --- Hauptfeld Spalte A-E
    xa0, xa1 = cx("A") - CELL_HALF, cx("E") + CELL_HALF
    p.frame_box(xa0, xa1, top, bottom)
    # Trennlinien zwischen den Funktionsgruppen:
    # 1 System/Run | 2 Scale/Key | 3 Zyklus-Ausgaenge + 4 Strobe/Recall | 5-7 Stage-Modifier
    # (zwischen Reihe 2 und 3 trennen die Ausgangsplatten selbst)
    for r in (1, 4):
        p.line("Linien", xa0 + 1.0, sep(r), xa1 - 1.0, sep(r), COL["frame"])
    # Platten fuer SOC/EOC in Reihe 3: Section A (Spalte A-B), Section B (Spalte C-D)
    py0, py1 = out_top(3), out_bottom(3)
    p.plate_box(xa0 + 0.8, cx("B") + 13.0, py0, py1, band=COL["sec_a"])
    p.plate_box(cx("C") - 13.0, cx("D") + 13.0, py0, py1, band=COL["sec_b"])

    # --- Spalte F: Stage Address (Reihe 1-4) und Ratchet (Reihe 5-7)
    xf0, xf1 = cx("F") - CELL_HALF, cx("F") + CELL_HALF
    p.frame_box(xf0, xf1, top, bottom)
    p.line("Linien", xf0 + 1.0, sep(4), xf1 - 1.0, sep(4), COL["frame"])

    # --- Spalte G: End of Stage A/B als dunkle Ausgangsfelder mit Section-Band
    xg0, xg1 = cx("G") - CELL_HALF, cx("G") + CELL_HALF
    p.frame_box(xg0, xg1, out_top(3), out_bottom(3), fill=COL["plate"], band=COL["sec_a"])
    p.frame_box(xg0, xg1, out_top(4), out_bottom(4), fill=COL["plate"], band=COL["sec_b"])

    # --- Beschriftungen unter den Buchsen
    for row, col, s, color, _out in JACKS:
        p.text(cx(col), ry(row) + LABEL_DY, s, FS_LABEL, COL[color], valign="top")

    return p


# ---------------------------------------------------------------------------
# Vorschau: Bauteile grob angedeutet (nur zum Pruefen, nie fuer Rack)
# ---------------------------------------------------------------------------
def preview_layer():
    v = Preview()
    for row, col, _s, _c, _o in JACKS:
        v.jack(cx(col), ry(row))
    v.light(LINK_X, LINK_Y)
    v.screws(W)
    return v.layer()


if __name__ == "__main__":
    run("Amilcare", "res/Amilcare.svg", build, preview_layer, LAYOUT)
