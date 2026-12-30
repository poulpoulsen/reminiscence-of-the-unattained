#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Bianca (struct Marf248CvExpander, 16 HP).

Erzeugt res/Bianca.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsfelder und alle Beschriftungen. Buchsen,
Regler und LINK-Licht zeichnet weiterhin der C++-Code darueber.

Stil, Farben, Schriftgroessen und Hilfsklassen kommen aus panel_common.py
(gleicher Ordner), damit alle Panels gleich aussehen.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/BiancaLayout.hpp, und Marf248CvExpanderWidget (SofonisbaCvExpander.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.

Aufbau (wie Sofonisba: Ueberschrift ueber dem Rahmen, kurze Beschriftung darin):
    TIME | CURVE | GATE LENGTH   CV, Attenuverter, Offset / Bias / Laenge A und B
    RATCHET WARP        CV, Attenuverter, Blend
    SECTION A | SECTION B   dunkle Ausgangsfelder mit Section-Band, je GATE und PHASOR

Aufruf:
    python3 make_panel_bianca.py --font fonts/Nunito-Bold.ttf
    python3 make_panel_bianca.py --preview      # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_SMALL, FS_BRAND, LABEL_DY,
                          PLUGIN_NAME, Layout, Panel, Preview, run)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an Marf248CvExpanderWidget)
# ---------------------------------------------------------------------------
HP = 16
W = HP * 5.08

COL_CENTER = W / 2.0
COL_TIME = COL_CENTER - 26.0
COL_CURVE = COL_CENTER
COL_LEN = COL_CENTER + 26.0
COL_LEN_A, COL_LEN_B = COL_LEN - 5.25, COL_LEN + 5.25   # Gate-Laenge je Section
FRAME_HALF = 11.0          # Spaltenrahmen 22 mm breit

ROW_CV, ROW_ATTEN, ROW_OFFSET = 23.0, 40.5, 58.0   # TIME/CURVE/GATE LENGTH
ROW_WARP = 85.0                                    # RATCHET WARP
ROW_GATE = 110.0                                   # GATE und PHASOR je Section

# je Section ein Feld ueber die halbe Breite (2 mm Abstand zur Mitte), darin
# zwei Buchsen, 14 mm Abstand, mittig
SEC_GAP = 2.0
SEC_W = 26.0 + FRAME_HALF - SEC_GAP
COL_SEC_A = COL_CENTER - SEC_GAP - SEC_W / 2.0
COL_SEC_B = COL_CENTER + SEC_GAP + SEC_W / 2.0
OUT_HALF = 7.0
COL_GATE_A, COL_PHASOR_A = COL_SEC_A - OUT_HALF, COL_SEC_A + OUT_HALF
COL_GATE_B, COL_PHASOR_B = COL_SEC_B - OUT_HALF, COL_SEC_B + OUT_HALF

LINK_X = COL_CENTER - 13.0 - 3.0      # zwischen den Ueberschriften TIME und CURVE
LINK_Y = 10.0

LABEL_DY_KNOB = 6.6       # Reihen mit RoundBlackKnob (groesserer Durchmesser)


# Werte, die der C++-Code braucht -> src/BiancaLayout.hpp
LAYOUT = Layout("src/BiancaLayout.hpp", "BiancaLayout",
                "COL_TIME COL_CURVE COL_LEN COL_LEN_A COL_LEN_B ROW_CV ROW_ATTEN ROW_OFFSET ROW_WARP "
                "ROW_GATE COL_GATE_A COL_PHASOR_A COL_GATE_B COL_PHASOR_B LINK_X LINK_Y",
                globals())


def build(te):
    p = Panel(te, W)

    # --- Kopfzeile: Modulname, darunter Pluginname (16 HP: kein Platz fuer
    # Pluginname links / Untertitel rechts wie bei Sofonisba), LINK
    p.text(W / 2.0, 3.5, "BIANCA", FS_TITLE, COL["ink"])
    p.text(W / 2.0, 7.0, PLUGIN_NAME, FS_BRAND, COL["ink_soft"])
    p.text(LINK_X + 1.8, LINK_Y, "LINK", FS_SMALL, COL["ink"], anchor="start")

    # --- TIME / CURVE / GATE LENGTH: drei Spalten mit Ueberschrift ueber dem Rahmen
    top = 12.0
    bottom = ROW_OFFSET + LABEL_DY_KNOB + 3.4
    for x, head, labels in (
        (COL_TIME, "TIME", ("CV", "ATTEN", "OFFSET")),
        (COL_CURVE, "CURVE", ("CV", "ATTEN", "BIAS")),
        (COL_LEN, "GATE LENGTH", ()),
    ):
        p.frame_box(x - FRAME_HALF, x + FRAME_HALF, top, bottom)
        p.text(x, 10.0, head, FS_HEAD, COL["stage"])
        for y, s, dy in zip((ROW_CV, ROW_ATTEN, ROW_OFFSET), labels,
                            (LABEL_DY, LABEL_DY, LABEL_DY_KNOB)):
            p.text(x, y + dy, s, FS_LABEL, COL["stage"], valign="top")

    for x, s, col in ((COL_LEN_A, "A", COL["sec_a"]), (COL_LEN_B, "B", COL["sec_b"])):
        p.text(x, ROW_CV + LABEL_DY, "CV " + s, FS_LABEL, col, valign="top")
        p.text(x, ROW_ATTEN + LABEL_DY, "ATT " + s, FS_LABEL, col, valign="top")
        p.text(x, ROW_OFFSET + LABEL_DY_KNOB, s, FS_LABEL, col, valign="top")

    # --- RATCHET WARP: ein Feld ueber alle Spalten
    wy0 = bottom + 5.5
    wy1 = ROW_WARP + LABEL_DY_KNOB + 3.4
    p.frame_box(COL_TIME - FRAME_HALF, COL_LEN + FRAME_HALF, wy0, wy1)
    p.text(COL_CENTER, wy0 - 2.0, "RATCHET WARP", FS_HEAD, COL["stage"])
    for x, s in ((COL_TIME, "CV"), (COL_CURVE, "ATTEN"), (COL_LEN, "BLEND")):
        p.text(x, ROW_WARP + LABEL_DY_KNOB, s, FS_LABEL, COL["stage"], valign="top")

    # --- SECTION A / B: dunkle Ausgangsfelder mit Section-Band, je GATE und PHASOR
    gy0 = ROW_GATE - 8.0
    gy1 = ROW_GATE + 8.6
    for x, s, band, xg, xp in (
        (COL_SEC_A, "SECTION A", COL["sec_a"], COL_GATE_A, COL_PHASOR_A),
        (COL_SEC_B, "SECTION B", COL["sec_b"], COL_GATE_B, COL_PHASOR_B),
    ):
        p.frame_box(x - SEC_W / 2.0, x + SEC_W / 2.0, gy0, gy1, fill=COL["plate"], band=band)
        p.text(x, gy0 - 2.0, s, FS_HEAD, band)
        p.text(xg, ROW_GATE + LABEL_DY, "GATE", FS_LABEL, COL["plate_ink"], valign="top")
        p.text(xp, ROW_GATE + LABEL_DY, "PHASOR", FS_LABEL, COL["plate_ink"], valign="top")

    return p


# ---------------------------------------------------------------------------
# Vorschau mit Bauteilen (nur zum Pruefen, nie fuer Rack)
# ---------------------------------------------------------------------------
def preview_layer():
    v = Preview()
    v.screws(W)
    v.light(LINK_X, LINK_Y)
    for x in (COL_TIME, COL_CURVE, COL_LEN_A, COL_LEN_B):
        v.jack(x, ROW_CV)
        v.trim(x, ROW_ATTEN)
    v.trim(COL_TIME, ROW_OFFSET)
    v.knob(COL_CURVE, ROW_OFFSET, d=10.0)
    v.knob(COL_LEN_A, ROW_OFFSET, d=8.0, value=1.0)
    v.knob(COL_LEN_B, ROW_OFFSET, d=8.0, value=1.0)
    v.jack(COL_TIME, ROW_WARP)
    v.trim(COL_CURVE, ROW_WARP)
    v.knob(COL_LEN, ROW_WARP, d=10.0)
    for x in (COL_GATE_A, COL_PHASOR_A, COL_GATE_B, COL_PHASOR_B):
        v.jack(x, ROW_GATE)
    return v.layer()


if __name__ == "__main__":
    run("Bianca", "res/Bianca.svg", build, preview_layer, LAYOUT)
