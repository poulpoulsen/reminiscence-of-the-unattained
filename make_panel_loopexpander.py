#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Ritornello (struct Marf248LoopExpander, 12 HP).

Erzeugt res/SofonisbaLoopExpander.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsplatten, Konfigurationsfeld und alle
Beschriftungen. Buchsen, LINK-Licht und die beiden Ziffernanzeigen zeichnet
weiterhin der C++-Code darueber.

Gleicher Stil wie alle Panels: Farben, Schriftgroessen, Text als Pfade und
der Ablauf kommen aus panel_common.py (gleicher Ordner).
Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/RitornelloLayout.hpp, und Marf248LoopExpanderWidget (SofonisbaLoopExpander.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.

Text wird direkt beim Erzeugen in Pfade umgewandelt (fontTools), die Datei
ist damit sofort Rack-tauglich. Mit --keep-text bleibt echter Text stehen
(zum Nacharbeiten in Inkscape; dann vor dem Einsatz "Pfad > Objekt in Pfad").

Aufruf:
    python3 make_panel_loopexpander.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_loopexpander.py --preview   # zusaetzlich Vorschau mit Bauteilen

"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_SMALL, FS_CTRL,
                          FS_BRAND, LABEL_DY, PLUGIN_NAME, Layout, Panel, Preview, run)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an Marf248LoopExpanderWidget)
# ---------------------------------------------------------------------------
HP = 12
W = HP * 5.08          # 60,96 mm

CX = W / 2.0
COL_A = CX - 13.5      # 27-mm-Pitch wie Amilcare
COL_B = CX + 13.5

# Kopfzeile
Y_TITLE = 3.5
Y_PLUGIN = 6.9
Y_SUBTITLE = 9.3
Y_LINK = 12.0
LINK_LIGHT_X = CX - 3.5     # Licht-Mitte (C++: LINK_LIGHT)
LINK_TEXT_X = CX - 1.7      # linker Rand des Worts LINK

# Section-Felder (Kopf + Anzeige), je Spalte ein Rahmen mit Section-Band
SEC_W = 22.0
SEC_TOP, SEC_BOTTOM = 15.0, 35.0
Y_SEC_HEAD = 19.2
DISP_W, DISP_H = 19.0, 10.0
Y_DISP = 28.0               # Mitte der Ziffernanzeige

# Dunkle Ausgangsplatte je Section (REST / EXIT / DONE)
PLATE_TOP, PLATE_BOTTOM = 37.0, 79.0
Y_REST, Y_EXIT, Y_DONE = 44.0, 57.0, 70.0

# Konfigurationsfeld (gilt fuer beide Sections), Stil wie die Stage-Legende
CFG_LEFT, CFG_RIGHT = COL_A - SEC_W / 2.0, COL_B + SEC_W / 2.0
CFG_TOP, CFG_BOTTOM = 84.0, 120.5
Y_CFG_HEAD = 88.0
Y_BEGIN_END = 95.0
Y_COUNT = 110.0

# Werte, die der C++-Code braucht -> src/RitornelloLayout.hpp
LAYOUT = Layout("src/RitornelloLayout.hpp", "RitornelloLayout",
                "CX COL_A COL_B LINK_LIGHT_X Y_LINK DISP_W DISP_H Y_DISP Y_REST "
                "Y_EXIT Y_DONE Y_BEGIN_END Y_COUNT",
                globals())


# ---------------------------------------------------------------------------
# Panel-Aufbau
# ---------------------------------------------------------------------------
def build(te):
    p = Panel(te, W)

    # --- Kopfzeile: Modulname, Pluginname, Untertitel, LINK.
    # Bei 12 HP passen Pluginname und Untertitel nicht nebeneinander wie bei
    # Sofonisba/Amilcare, daher untereinander und zentriert.
    p.text(CX, Y_TITLE, "RITORNELLO", FS_TITLE, COL["ink"])
    p.text(CX, Y_PLUGIN, PLUGIN_NAME, FS_BRAND, COL["ink_soft"])
    p.text(CX, Y_SUBTITLE, "loop expander for sofonisba / lucia", FS_BRAND, COL["ink_soft"])
    p.text(LINK_TEXT_X, Y_LINK, "LINK", FS_CTRL, COL["ink"], anchor="start")

    # --- Section A / B: Kopf + Anzeige, darunter dunkle Ausgangsplatte
    for col, name, sc in ((COL_A, "SECTION A", COL["sec_a"]),
                          (COL_B, "SECTION B", COL["sec_b"])):
        p.frame(col, SEC_TOP, SEC_BOTTOM, SEC_W, band=sc)
        p.text(col, Y_SEC_HEAD, name, FS_HEAD, sc)

        p.frame(col, PLATE_TOP, PLATE_BOTTOM, SEC_W, fill=COL["plate"], band=sc)
        for y, s in ((Y_REST, "REST"), (Y_EXIT, "EXIT"), (Y_DONE, "DONE")):
            p.text(col, y + LABEL_DY, s, FS_LABEL, COL["plate_ink"], valign="top")

    # --- Konfigurationsfeld (beide Sections): Begin/End als Paar, Count mittig
    p.legend_box(CFG_LEFT, CFG_RIGHT, CFG_TOP, CFG_BOTTOM)
    p.text(CX, Y_CFG_HEAD, "LOOP", FS_HEAD, COL["stage"])
    p.text(CX, Y_BEGIN_END, "CH = STAGE", FS_SMALL, COL["stage"])
    for x, y, s in ((COL_A, Y_BEGIN_END, "BEGIN"), (COL_B, Y_BEGIN_END, "END"),
                    (CX, Y_COUNT, "COUNT")):
        p.text(x, y + LABEL_DY, s, FS_LABEL, COL["stage"], valign="top")

    return p


# ---------------------------------------------------------------------------
# Vorschau: Bauteile grob angedeutet (nur zum Pruefen, nie fuer Rack)
# ---------------------------------------------------------------------------
def preview_layer():
    v = Preview()
    v.screws(W, d=4.0)
    v.light(LINK_LIGHT_X, Y_LINK, "#2a6a2a")
    for col in (COL_A, COL_B):
        v.rect(col - DISP_W / 2, Y_DISP - DISP_H / 2, DISP_W, DISP_H, "#28282c", r=0.5)
        for y in (Y_REST, Y_EXIT, Y_DONE):
            v.jack(col, y)
    v.jack(COL_A, Y_BEGIN_END)
    v.jack(COL_B, Y_BEGIN_END)
    v.jack(CX, Y_COUNT)
    return v.layer()


if __name__ == "__main__":
    run("Ritornello", "res/SofonisbaLoopExpander.svg", build, preview_layer, LAYOUT)
