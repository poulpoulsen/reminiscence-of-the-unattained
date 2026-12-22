#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Elena (Kennlinien-Sektionen A/B + Slew-Sektionen C-H, 42 HP).

Erzeugt res/Elena.svg als Hintergrund-Panel fuer VCV Rack: Grundflaeche,
Rahmen, Ausgangsplatten, Trennlinien und alle festen Beschriftungen. Regler,
Buchsen, Schalter, LEDs, Kennlinien-Anzeigen sowie Kanalwahl/ACTIVATE
zeichnet weiterhin der C++-Code darueber.

NICHT im SVG: die Beschriftung der Regler "0 V"/"10 V" der Sektionen A/B.
Sie wechselt mit dem Eingangsbereich (Kontextmenue) und wird deshalb vom
C++-Code gezeichnet (ElenaRangeLabel, gleiche Schrift/Groesse/Farbe).

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/ElenaLayout.hpp, und ElenaWidget (Elena.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Aufruf:
    python3 make_panel_elena.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_elena.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_BRAND, PLUGIN_NAME,
                          Layout, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an ElenaWidget)
# ---------------------------------------------------------------------------
HP = 42
W = panel_width(HP)        # 213,36 mm
CX = W / 2.0

# Kanalwahl (gilt nur fuer A/B): mittig ueber den A/B-Rahmen, Beschriftung daneben
SEL_X, ACT_X, SEL_Y = 46.0, 70.0, 15.8
SEL_R, ACT_R = 7.0, 4.0     # halbe Groesse Knopf (14 mm) / Taster (8 mm)
SIDE_GAP = 1.5              # Luft zwischen Bauteil und Beschriftung

FRAME_TOP = 24.0
PAIR_H = 33.0               # Hoehe eines Slew-Paar-Blocks
FRAME_BOTTOM = FRAME_TOP + 3 * PAIR_H   # 123 mm, alle Rahmen gleich hoch

# Sektionen A/B
AB_X = (3.0, 59.0)
AB_W = 54.0
AB_CX = tuple(x + AB_W / 2.0 for x in AB_X)   # Mitten der beiden Rahmen
DISP_DX, DISP_DY = -17.0, 6.5   # Kennlinien-Anzeige, linke obere Ecke (34 x 20 mm)
HEAD_DY = 3.8               # SECTION A/B (Mitte), unter dem Section-Band
KNOB_LABEL_DY = 6.2         # Oberkante Reglerbeschriftung unter der Reglermitte
# (dx, dy relativ zur Rahmenmitte/-oberkante, Beschriftung; None = dynamisch im C++)
AB_KNOBS = ((-13.0, 35.0, None), (13.0, 35.0, None),
            (-13.0, 51.0, "BP IN"), (13.0, 51.0, "BP OUT"),
            (-13.0, 67.0, "SELECT"))
AB_KNOB_DX = tuple(k[0] for k in AB_KNOBS)      # Reihenfolge: 0 V, 10 V, BP IN, BP OUT, SELECT
AB_KNOB_DY = tuple(k[1] for k in AB_KNOBS)
BP_DY = 51.0                # Breakpoint-Schalter, Rahmenmitte
SEL_CV = (13.0, 67.0)
SEL_CV_DX, SEL_CV_DY = SEL_CV
JACK_DY = 85.0              # Buchsenreihe A1 / A2 / OUT
JACK_DX = (-16.0, 0.0, 16.0)
PLATE_W = 12.0              # Platte um OUT
PLATE_DY0, PLATE_DY1 = 77.5, 93.5

# Sektionen C-H
SLEW_X0 = 116.0
SLEW_X1 = W - 3.0
BX = SLEW_X0 + 2.0          # Bezugskante der Elemente im Block
PAIR_SHIFT = 3.0            # Inhalt je Block unter den Paartitel geschoben
TITLE_DY = 2.5              # Oberkante Paartitel unter der Blockoberkante
ROW_DY = (6.5, 21.5)        # Reihen im Block (relativ zu blockTop + PAIR_SHIFT)
X_POS, X_NEG = BX + 8.0, BX + 23.0
X_TOGGLE = BX + 38.0
TOGGLE_DY = (8.0, 20.0)     # TIME/RATE und AUTO
X_IN, X_OUT, X_PULSE, X_LED = BX + 52.0, BX + 65.0, BX + 78.0, BX + 86.6
LED_DY = 2.4                # LEDs ueber/unter der Reihenmitte
SLEW_PLATE_X0 = X_OUT - 6.5
SLEW_PLATE_X1 = SLEW_X1 - 1.2
SLEW_PLATE_DY0, SLEW_PLATE_DY1 = 2.0, 32.3   # relativ zur Blockoberkante

PAIR_TITLES = ("SECTIONS C/D", "SECTIONS E/F", "SECTIONS G/H")


# Werte, die der C++-Code braucht -> src/ElenaLayout.hpp
LAYOUT = Layout("src/ElenaLayout.hpp", "ElenaLayout",
                "SEL_X ACT_X SEL_Y FRAME_TOP PAIR_H AB_CX DISP_DX DISP_DY AB_KNOB_DX "
                "AB_KNOB_DY KNOB_LABEL_DY BP_DY SEL_CV_DX SEL_CV_DY JACK_DX JACK_DY "
                "PAIR_SHIFT ROW_DY X_POS X_NEG X_TOGGLE TOGGLE_DY X_IN X_OUT X_PULSE "
                "X_LED LED_DY",
                globals())


def build(te):
    p = Panel(te, W)
    ink, stage = COL["ink"], COL["stage"]

    # --- Kopfzeile wie Sofonisba/Amilcare
    p.text(CX, 3.5, "ELENA", FS_TITLE, ink)
    p.text(13.0, 6.3, PLUGIN_NAME, FS_BRAND, COL["ink_soft"], anchor="start")
    p.text(W - 13.0, 6.3, "transfer curves & slew limiters", FS_BRAND, COL["ink_soft"], anchor="end")
    p.text(SEL_X - SEL_R - SIDE_GAP, SEL_Y, "CHANNEL", FS_LABEL, ink, anchor="end")
    p.text(ACT_X + ACT_R + SIDE_GAP, SEL_Y, "ACTIVATE", FS_LABEL, ink, anchor="start")

    # --- Sektionen A/B
    for fx, name, ckey in ((AB_X[0], "SECTION A", "sec_a"), (AB_X[1], "SECTION B", "sec_b")):
        sc = COL[ckey]
        cx = fx + AB_W / 2.0
        p.frame_box(fx, fx + AB_W, FRAME_TOP, FRAME_BOTTOM, band=sc)
        p.text(cx, FRAME_TOP + HEAD_DY, name, FS_HEAD, sc)
        for dx, dy, s in AB_KNOBS:
            if s:
                p.text(cx + dx, FRAME_TOP + dy + KNOB_LABEL_DY, s, FS_LABEL, sc, valign="top")
        # SEL CV steht in einer Reihe mit SELECT: gleiche Hoehe wie die Reglerbeschriftung
        p.text(cx + SEL_CV[0], FRAME_TOP + SEL_CV[1] + KNOB_LABEL_DY, "SEL CV", FS_LABEL, sc, valign="top")

        jy = FRAME_TOP + JACK_DY
        ox = cx + JACK_DX[2]
        p.plate_box(ox - PLATE_W / 2, ox + PLATE_W / 2, FRAME_TOP + PLATE_DY0, FRAME_TOP + PLATE_DY1, band=sc)
        p.label(cx + JACK_DX[0], jy, "A1", sc)
        p.label(cx + JACK_DX[1], jy, "A2", sc)
        p.label(ox, jy, "OUT", COL["plate_ink"])

    # --- Sektionen C-H: ein Rahmen, drei Paar-Bloecke mit Trennlinien
    p.frame_box(SLEW_X0, SLEW_X1, FRAME_TOP, FRAME_BOTTOM, band=stage)
    for k in (1, 2):
        y = FRAME_TOP + k * PAIR_H
        p.line("Linien", SLEW_X0 + 1.0, y, SLEW_X1 - 1.0, y, COL["frame"])

    for pi, title in enumerate(PAIR_TITLES):
        top = FRAME_TOP + pi * PAIR_H
        by = top + PAIR_SHIFT
        p.text(SLEW_X0 + 3.5, top + TITLE_DY, title, FS_HEAD, stage, anchor="start", valign="top")

        p.text(X_POS, by + ROW_DY[0] + KNOB_LABEL_DY, "POS", FS_LABEL, stage, valign="top")
        p.text(X_NEG, by + ROW_DY[0] + KNOB_LABEL_DY, "NEG", FS_LABEL, stage, valign="top")
        p.label(X_POS, by + ROW_DY[1], "POS CV", stage)
        p.label(X_NEG, by + ROW_DY[1], "NEG CV", stage)

        p.plate_box(SLEW_PLATE_X0, SLEW_PLATE_X1, top + SLEW_PLATE_DY0, top + SLEW_PLATE_DY1, band=stage)
        for j in (0, 1):
            letter = "CDEFGH"[pi * 2 + j]
            y = by + ROW_DY[j]
            p.label(X_IN, y, f"{letter} IN", stage)
            p.label(X_OUT, y, f"{letter} OUT", COL["plate_ink"])
            p.label(X_PULSE, y, f"{letter} PLS", COL["plate_ink"])

    return p


def preview_layer():
    v = Preview()
    v.screws(W)
    v.knob(SEL_X, SEL_Y, d=14.0)
    v.rect(ACT_X - ACT_R, SEL_Y - ACT_R, 8, 8, "#5ad86e", r=0.5)
    for fx in AB_X:
        cx = fx + AB_W / 2.0
        v.rect(cx + DISP_DX, FRAME_TOP + DISP_DY, 34, 20, "#1e2024", r=0.7)
        for dx, dy, s in AB_KNOBS:
            v.knob(cx + dx, FRAME_TOP + dy, d=8.0)
            if s is None:
                # Platzhalter fuer die dynamische Beschriftung aus dem C++-Code
                t = "0 V" if dx < 0 else "10 V"
                v.els.append(f'<text x="{cx + dx:.3f}" y="{FRAME_TOP + dy + KNOB_LABEL_DY + 1.55:.3f}" '
                             f'font-family="DejaVu Sans" font-weight="bold" font-size="2.2" '
                             f'text-anchor="middle" fill="#888">{t}</text>')
        v.rect(cx - 5.5, FRAME_TOP + BP_DY - 2.75, 11, 5.5, "#cdcdc8", r=0.5)
        v.jack(cx + SEL_CV[0], FRAME_TOP + SEL_CV[1])
        for dx in JACK_DX:
            v.jack(cx + dx, FRAME_TOP + JACK_DY)
    for pi in range(3):
        by = FRAME_TOP + pi * PAIR_H + PAIR_SHIFT
        v.knob(X_POS, by + ROW_DY[0], d=8.0)
        v.knob(X_NEG, by + ROW_DY[0], d=8.0)
        v.jack(X_POS, by + ROW_DY[1])
        v.jack(X_NEG, by + ROW_DY[1])
        v.rect(X_TOGGLE - 5.5, by + TOGGLE_DY[0] - 2.75, 11, 5.5, "#cdcdc8", r=0.5)
        v.rect(X_TOGGLE - 5.5, by + TOGGLE_DY[1] - 2.75, 11, 5.5, "#cdcdc8", r=0.5)
        for j in (0, 1):
            y = by + ROW_DY[j]
            for x in (X_IN, X_OUT, X_PULSE):
                v.jack(x, y)
            v.light(X_LED, y - LED_DY, "#c83c3c")
            v.light(X_LED, y + LED_DY, "#3c64c8")
    return v.layer()


if __name__ == "__main__":
    run("Elena", "res/Elena.svg", build, preview_layer, LAYOUT)
