#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Minerva (Dual-Spannungsprozessor, 14 HP).

Erzeugt res/Minerva.svg als Hintergrund-Panel fuer VCV Rack: Grundflaeche,
Rahmen, Ausgangsplatten und alle Beschriftungen. Regler, Buchsen, der
"+5 Vb"-Schalter sowie Kanalwahl und ACTIVATE zeichnet weiterhin der
C++-Code darueber.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/MinervaLayout.hpp, und MinervaWidget (Minerva.cpp) liest sie von dort.
Position aendern: hier, Skript ausfuehren, Plugin neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Aufruf:
    python3 make_panel_minerva.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_minerva.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_BRAND, PLUGIN_NAME,
                          Layout, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an MinervaWidget)
# ---------------------------------------------------------------------------
HP = 14
W = panel_width(HP)        # 71,12 mm
CX = W / 2.0

# Kopfzeile (schmales Modul: Pluginname und Untertitel untereinander)
Y_TITLE = 3.5
Y_PLUGIN = 6.9
Y_SUBTITLE = 9.3

# Rahmen links/rechts (alle Felder gleich breit)
FX0, FX1 = 3.0, W - 3.0

# Kanalwahl (gemeinsam fuer beide Sektionen)
CH_TOP, CH_BOTTOM = 12.0, 31.0
SEL_X, ACT_X, SEL_Y = 22.0, 49.0, 20.0
CH_LABEL_Y = 27.8           # Oberkante CHANNEL/ACTIVATE (unter Knopf 14 mm / Taster 8 mm)

# Sektionen A/B: Rahmenoberkante, Hoehe, Elemente relativ zur Oberkante
SEC_TOP = (33.0, 78.0)
SEC_H = 42.0
HEAD_DY = 5.0               # SECTION A/B und "+5 Vb"-Schalter (Mitte)
KNOB_DY = 14.5              # Reglerreihe K / M / OSET
KNOB_LABEL_DY = 6.2         # Oberkante Reglerbeschriftung unter der Reglermitte
JACK_DY = 31.0              # Buchsenreihe Va / Vb / M CV / Vc / OUT
KNOB_X = (15.0, CX, W - 15.0)
PLUS5_X = KNOB_X[2]         # "+5 Vb" ueber der rechten Reglerspalte
JACK_X = (9.5, 22.5, CX, W - 22.5, W - 9.5)

# Dunkle Ausgangsplatte um OUT (relativ zur Rahmenoberkante)
PLATE_W = 11.0
PLATE_DY0, PLATE_DY1 = 24.0, 40.5

# Werte, die Minerva.cpp braucht -> src/MinervaLayout.hpp
LAYOUT = Layout("src/MinervaLayout.hpp", "MinervaLayout",
                "SEL_X ACT_X SEL_Y SEC_TOP HEAD_DY KNOB_DY KNOB_X PLUS5_X JACK_DY JACK_X",
                globals())

SECTIONS = (("SECTION A", "sec_a"), ("SECTION B", "sec_b"))
KNOB_LABELS = ("K", "M", "OSET")
KNOB_VALUES = (0.5, 0.5, 0.0)   # Grundstellung (0 = Linksanschlag), nur Vorschau
JACK_LABELS = ("Va", "Vb", "M CV", "Vc")


def build(te):
    p = Panel(te, W)

    # --- Kopfzeile
    p.text(CX, Y_TITLE, "MINERVA", FS_TITLE, COL["ink"])
    p.text(CX, Y_PLUGIN, PLUGIN_NAME, FS_BRAND, COL["ink_soft"])
    p.text(CX, Y_SUBTITLE, "dual voltage processor", FS_BRAND, COL["ink_soft"])

    # --- Kanalwahl
    p.frame_box(FX0, FX1, CH_TOP, CH_BOTTOM)
    p.text(SEL_X, CH_LABEL_Y, "CHANNEL", FS_LABEL, COL["ink"], valign="top")
    p.text(ACT_X, CH_LABEL_Y, "ACTIVATE", FS_LABEL, COL["ink"], valign="top")

    # --- Sektionen
    for top, (name, ckey) in zip(SEC_TOP, SECTIONS):
        sc = COL[ckey]
        p.frame_box(FX0, FX1, top, top + SEC_H, band=sc)
        p.text(FX0 + 3.5, top + HEAD_DY, name, FS_HEAD, sc, anchor="start")

        ky = top + KNOB_DY
        for x, s in zip(KNOB_X, KNOB_LABELS):
            p.text(x, ky + KNOB_LABEL_DY, s, FS_LABEL, sc, valign="top")

        jy = top + JACK_DY
        for x, s in zip(JACK_X, JACK_LABELS):
            p.label(x, jy, s, sc)

        ox = JACK_X[4]
        p.plate_box(ox - PLATE_W / 2, ox + PLATE_W / 2, top + PLATE_DY0, top + PLATE_DY1, band=sc)
        p.label(ox, jy, "OUT", COL["plate_ink"])

    return p


def preview_layer():
    v = Preview()
    v.screws(W)
    v.select(SEL_X, SEL_Y)
    v.activate(ACT_X, SEL_Y)
    for top in SEC_TOP:
        v.toggle(PLUS5_X, top + HEAD_DY, 13, 5, "+5 Vb")
        for x, value in zip(KNOB_X, KNOB_VALUES):
            v.knob(x, top + KNOB_DY, d=8.0, value=value)
        for x in JACK_X:
            v.jack(x, top + JACK_DY)
    return v.layer()


if __name__ == "__main__":
    run("Minerva", "res/Minerva.svg", build, preview_layer, LAYOUT)
