#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Lucia (struct Marf248, Marf248CompactWidget, 53 HP).

Erzeugt res/Lucia.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsplatten, Trennlinien, Legende und alle
Beschriftungen. Regler, Buchsen, Taster und LEDs zeichnet weiterhin der
C++-Code darueber.

Stil, Farben, Schriftgroessen und Hilfsklassen kommen aus panel_common.py
(gleicher Ordner). Lucia ist Sofonisba mit nur EINEM sichtbaren Stage-Slot; Section A/B, EXT-Spalte, Legende und Presets sehen
genauso aus. Unterschiede: Buchsenspalte 24 mm breit (Platz fuer die
22-mm-BPM-Anzeige), VOUT-Spalte 16 mm breit, darunter in Section A die
Stage-Auswahl (Auswahl-Knopf + Aktivieren-Taster).

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/LuciaLayout.hpp, und Marf248CompactWidget (Sofonisba.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.

Aufruf:
    python3 make_panel_lucia.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_lucia.py --preview      # zusaetzlich Vorschau mit Bauteilen
"""

import math

from panel_common import (COL, FRAME_STROKE, FS_TITLE, FS_HEAD, FS_LABEL, FS_SMALL,
                          FS_BRAND_WIDE, FS_CTRL, LABEL_DY, PLUGIN_NAME, Layout, Panel,
                          Preview, run, panel_width)

# Texte auf den Teal-Feldern (Stage-Legende, Stage-Auswahl), groesser als die
# uebrigen Beschriftungen. FS_LEGEND gleich wie in make_panel_scacchi.py.
FS_LEGEND = 2.8
FS_STAGE_HEAD = 3.2    # STAGE ueber dem Auswahl-Knopf
FS_ACTIVATE = 2.4      # Beschriftung des Aktivieren-Tasters

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an Marf248CompactWidget)
# ---------------------------------------------------------------------------
LEGEND_W = 40.0                # Legendenbox
LEGEND_GAP = 1.0               # Luft zwischen Legende und Stage-Slot
frameWidthMM = 32.0
frameTopMM, frameBottomMM = 12.0, 126.0
colToControlsGap = 22.0        # wie Sofonisba
controlsFrameWidthMM = 20.0    # wie Sofonisba (vorher 14)
gapControlsToJacks = 24.0      # 10 + 12 + 2 mm Luft
jacksFrameWidthMM = 24.0       # BPM-Anzeige ist 22 mm breit
gapJacksToOutputs = 22.0       # 12 + 8 + 2 mm Luft
outputsFrameWidthMM = 16.0     # Platz fuer den 14-mm-Auswahl-Knopf
gapOutputsToStage = 26.0
stageLegendWidthMM = 42.0      # Platz fuer die Legende in der Spaltenrechnung
presetFrameWidthMM = 20.0
CTRL_ELEM_SHIFT = 2.5          # wie Sofonisba
CTRL_LABEL_AIR = 1.05          # wie Sofonisba
JACK_ELEM_SHIFT = 1.5          # wie Sofonisba

COL_EXT = 18.0
# Spaltenmitten von links nach rechts, je Section {A, B}
_ctrl_a = COL_EXT + colToControlsGap
_jack_a = _ctrl_a + gapControlsToJacks
_out_a = _jack_a + gapJacksToOutputs
X_START = _out_a + gapOutputsToStage + stageLegendWidthMM   # der eine Stage-Slot
_out_b = X_START + gapOutputsToStage
_jack_b = _out_b + gapJacksToOutputs
_ctrl_b = _jack_b + gapControlsToJacks
PRESET_X = _ctrl_b + colToControlsGap
COL_CTRL = (_ctrl_a, _ctrl_b)   # Mitte des Rahmens
COL_JACK = (_jack_a, _jack_b)   # Mitte des Rahmens
OUT_X = (_out_a, _out_b)

# HP aus dem Platzbedarf: rechte Preset-Rahmenkante + 10 mm Rand, aufgerundet.
# setPanel() uebernimmt die Breite aus dem SVG.
HP = int(math.ceil((PRESET_X + presetFrameWidthMM / 2.0 + 10.0) / 5.08))
W = panel_width(HP)
CX = W / 2.0

# Bauteilachsen je Section {A, B}: zur unbeschrifteten Seite versetzt
# (Section A nach rechts, Section B nach links)
CTRL_X = (COL_CTRL[0] + CTRL_ELEM_SHIFT, COL_CTRL[1] - CTRL_ELEM_SHIFT)
JACK_X = (COL_JACK[0] + JACK_ELEM_SHIFT, COL_JACK[1] - JACK_ELEM_SHIFT)
BPM_X = COL_JACK

# Zeilen der EXT-, Bedien-, Buchsen- und Ausgangsspalten
EXT_Y = (22.0, 44.0, 66.0, 88.0)            # EXT A-D
TEMPO_Y, ATTEN_Y, BEATS_Y = 20.0, 30.0, 38.0
RUN_Y, REV_Y, PEND_Y = 50.0, 64.0, 72.0
ADDR_Y, ADDR_EXT_Y, ADDR_CONT_Y = 83.0, 91.0, 99.0
STROBE_Y, RESET_Y = 107.0, 115.0
START_Y, STOP_Y, TEMPO_CV_Y = 20.0, 28.0, 41.0
BPM_Y, BEATS_CV_Y = 51.0, 63.0              # BPM-Anzeige 22 x 9 mm, mittig im Rahmen
P1_Y, P2_Y, ALL_Y = 76.0, 84.0, 92.0
ADDR_CV_Y, ADDR_CH_Y = 105.0, 113.0
OUT_Y = (20.0, 34.5, 49.0)                  # VOUT, TOUT, TIME

# Stage-Auswahl unter VOUT/TOUT/TIME von Section A (x = OUT_X[0])
SELECT_Y = 84.0                 # Auswahl-Knopf (14 mm)
ACTIVATE_Y = 106.0              # Aktivieren-Taster (8 mm)

# Verbindungs-Licht fuer Scacchi unter dem Modulnamen
LINK_X, LINK_Y = CX - 4.5, 10.0

# Stage-Spalte: *_DX relativ zur Spaltenmitte. Slider 8 x 50 mm (StageSlider)
SLIDER_DX = -10.0
VOLT_Y, TIME_Y = 42.0, 98.0
LED_DX, LED_Y = 1.5, 14.5   # Stage-LEDs A/B links/rechts der Slider-Achse,
                            # mittig zwischen Rahmenlinie (12) und Slider-Oberkante (17)
BTN_DX = (2.0, 10.0)
BTN_Y = (20.0, 28.0, 36.0, 44.0, 52.0, 60.0, 68.0, 76.0)
SUB_DX = 6.0                 # Mitte der Taster-Unterspalte (Shape/Curve, TRange, Range)
CURVE_DX, SHAPE_DX, CURVE_Y = SUB_DX - 4.0, SUB_DX + 4.0, 88.0
SHAPE_LED_DX = (SHAPE_DX - 3.0, SHAPE_DX + 3.0)   # EXP-/LOG-LED neben dem Shape-Taster
TRANGE_Y, RANGE_Y = 100.0, 115.0

# Kopfzeile: Clear, Reset Values, Auto-Fill rechts neben dem Modulnamen
TOP_X = tuple(CX + 18.0 + 12.0 * k for k in range(3))
TOP_Y = 6.0

# Preset-Spalte
ARM_Y = (20.0, 28.0, 36.0, 44.0)            # LOAD, SAVE, SCALE, KEY
SLOT_Y = tuple(53.0 + 6.3 * k for k in range(12))   # Taster 6,1 mm hoch: 0,2 mm Luft
PRESET_LINE_Y = 48.5                        # mittig zwischen KEY und Preset 1

# Werte, die der C++-Code braucht -> src/LuciaLayout.hpp
LAYOUT = Layout("src/LuciaLayout.hpp", "LuciaLayout",
                "COL_EXT EXT_Y CTRL_X JACK_X BPM_X OUT_X OUT_Y "
                "TEMPO_Y ATTEN_Y BEATS_Y RUN_Y REV_Y PEND_Y ADDR_Y ADDR_EXT_Y ADDR_CONT_Y "
                "STROBE_Y RESET_Y START_Y STOP_Y TEMPO_CV_Y BPM_Y BEATS_CV_Y P1_Y P2_Y "
                "ALL_Y ADDR_CV_Y ADDR_CH_Y "
                "SELECT_Y ACTIVATE_Y LINK_X LINK_Y X_START "
                "SLIDER_DX VOLT_Y TIME_Y LED_DX LED_Y BTN_DX BTN_Y CURVE_DX SHAPE_DX "
                "SHAPE_LED_DX CURVE_Y SUB_DX TRANGE_Y RANGE_Y "
                "TOP_X TOP_Y PRESET_X ARM_Y SLOT_Y",
                globals())

LEGEND_ROWS = tuple(zip(BTN_Y + (CURVE_Y, TRANGE_Y, RANGE_Y), (
    "PULSE 1 | 2", "SKIP | MUTE", "STOP | SUSTAIN", "ENABLE", "FIRST | LAST",
    "SLOPE | Q-GLIDE", "QUANT | VOLT EXT", "TIME EXT | NORM", "CURVE | SHAPE",
    "TIME RANGE", "RANGE")))


def build(te):
    p = Panel(te, W)

    # --- Kopfzeile: Modulname, Pluginname, Untertitel, Section-Namen
    p.text(CX, 3.5, "LUCIA", FS_TITLE, COL["ink"])
    p.text(LINK_X + 1.8, LINK_Y, "SCACCHI", FS_SMALL, COL["ink"], anchor="start")
    p.text(13.0, 5.0, PLUGIN_NAME, FS_BRAND_WIDE, COL["ink_soft"], anchor="start")
    p.text(W - 13.0, 5.0, "compact 16-stage function generator", FS_BRAND_WIDE,
           COL["ink_soft"], anchor="end")
    p.text(COL_JACK[0], 10.0, "SECTION A", FS_HEAD, COL["sec_a"])
    p.text(COL_JACK[1], 10.0, "SECTION B", FS_HEAD, COL["sec_b"])
    # Clear / Reset Values / Auto-Fill (Taster bei y=6)
    for x, s in zip(TOP_X, ("CLEAR", "RESET", "FILL")):
        p.text(x, 10.4, s, FS_SMALL, COL["ink"])

    # --- EXT-Spalte (geteilte Eingaenge A-D)
    p.frame(COL_EXT, 12.0, 108.0, 20.0)
    for y, s in zip(EXT_Y, ("EXT A", "EXT B", "EXT C", "EXT D")):
        p.text(COL_EXT, y + LABEL_DY, s, FS_LABEL, COL["stage"], valign="top")

    # --- Section A / B
    sections = (
        # (Rahmenmitte Bedien-/Buchsenspalte, Ausgangsspalte, Farbe,
        #  Seite der Beschriftung: -1 links, +1 rechts, Bauteilachsen e/je)
        (COL_CTRL[0], COL_JACK[0], OUT_X[0], COL["sec_a"], -1, CTRL_X[0], JACK_X[0]),
        (COL_CTRL[1], COL_JACK[1], OUT_X[1], COL["sec_b"], +1, CTRL_X[1], JACK_X[1]),
    )
    jw = jacksFrameWidthMM / 2.0
    for ctrl, jack, out, sc, side, e, je in sections:
        # Bedienspalte wie Sofonisba: Bauteile um CTRL_ELEM_SHIFT zur Seite
        # ohne Beschriftung versetzt.
        p.frame(ctrl, 12.0, 120.0, controlsFrameWidthMM, band=sc)
        for y in (44.0, 58.0, 77.0):
            p.line("Linien", e - 4.0, y, e + 4.0, y, COL["frame"])
        p.text(e, 10.0, "TEMPO", FS_CTRL, COL["ink"])
        ctrl_labels = ((ATTEN_Y, "ATT", 3.1), (BEATS_Y, "BEAT", 3.1), (RUN_Y, "RUN", 2.45),
                       (REV_Y, "REV", 2.45), (PEND_Y, "PEND", 2.45), (ADDR_Y, "ADDR", 3.1),
                       (ADDR_EXT_Y, "EXT", 2.45), (ADDR_CONT_Y, "CONT", 2.45),
                       (STROBE_Y, "STRB", 2.45), (RESET_Y, "RST", 2.45))
        for y, s, radius in ctrl_labels:
            gap = radius + CTRL_LABEL_AIR
            room = controlsFrameWidthMM / 2.0 + CTRL_ELEM_SHIFT - 0.5 - gap
            fs = FS_CTRL
            w = te.width(s, fs)
            if w > room:
                fs = fs * room / w
            p.text(e + side * gap, y, s, fs, COL["ink"],
                   anchor="end" if side < 0 else "start")

        # Buchsenspalte (24 mm) mit dunkler Platte fuer P1/P2/ALL; Rahmen,
        # Platte und Linien mittig, Buchsen um JACK_ELEM_SHIFT versetzt.
        p.frame(jack, 12.0, 121.0, jacksFrameWidthMM, band=sc)
        p.rect("Felder", jack - jw + 0.8, 69.2, jacksFrameWidthMM - 1.6, 27.0, COL["plate"], r=0.8)
        for y in (33.0, 97.0):
            p.line("Linien", jack - jw + 1.0, y, jack + jw - 1.0, y, COL["frame"])
        jack_labels = ((START_Y, "START", False), (STOP_Y, "STOP", False), (TEMPO_CV_Y, "CV", False),
                       (BEATS_CV_Y, "BEAT", False), (P1_Y, "P1", True), (P2_Y, "P2", True),
                       (ALL_Y, "ALL", True), (ADDR_CV_Y, "ADDR", False), (ADDR_CH_Y, "CH", False))
        for y, s, on_plate in jack_labels:
            gap = 5.4 if on_plate else 4.6
            edge = (jw - 0.8) if on_plate else jw - FRAME_STROKE / 2.0
            room = edge + JACK_ELEM_SHIFT - 0.5 - gap
            fs = FS_SMALL
            w = te.width(s, fs)
            if w > room:
                fs = fs * room / w
            p.text(je + side * gap, y, s, fs,
                   COL["plate_ink"] if on_plate else COL["ink"],
                   anchor="end" if side < 0 else "start")

        # Ausgangsspalte VOUT/TOUT/TIME als dunkle Platte
        p.frame(out, 12.0, 61.0, outputsFrameWidthMM, fill=COL["plate"])
        p.rect("Felder", out - outputsFrameWidthMM / 2.0 + 0.6, 12.6,
               outputsFrameWidthMM - 1.2, 1.1, sc, r=0.4)
        for y, s in zip(OUT_Y, ("VOUT", "TOUT", "TIME")):
            p.text(out, y + LABEL_DY, s, FS_LABEL, COL["plate_ink"], valign="top")

    # --- Stage-Auswahl unter VOUT/TOUT/TIME von Section A, im Legenden-Stil
    # (gehoert zum Stage-Slot und steht direkt neben der Legende)
    sx0 = OUT_X[0] - outputsFrameWidthMM / 2.0
    p.rect("Felder", sx0, 65.0, outputsFrameWidthMM, 113.0 - 65.0, COL["legend"],
           COL["stage"], sw=0.5, r=1.0)
    p.text(OUT_X[0], 72.0, "STAGE", FS_STAGE_HEAD, COL["stage"])
    p.text(OUT_X[0], (SELECT_Y + 7.0 + ACTIVATE_Y - 4.0) / 2.0, "ACTIVATE",
           FS_ACTIVATE, COL["stage"])

    # --- Stage-Legende (wie Sofonisba)
    boxW = LEGEND_W
    boxLeft = X_START - frameWidthMM / 2.0 - LEGEND_GAP - boxW
    p.rect("Felder", boxLeft, 12.0, boxW, 70.5 - 12.0, COL["legend"], COL["stage"], sw=0.5, r=1.0)
    p.rect("Felder", boxLeft, 73.5, boxW, 126.0 - 73.5, COL["legend"], COL["stage"], sw=0.5, r=1.0)
    rightX = boxLeft + boxW - 2.0
    for y, s in LEGEND_ROWS:
        p.text(rightX, y, s, FS_LEGEND, COL["stage"], anchor="end")
    vx = boxLeft + 4.5
    p.text(vx, VOLT_Y, "VOLTAGE", FS_LEGEND, COL["stage"], rotate=-90)
    p.text(vx, TIME_Y, "TIME", FS_LEGEND, COL["stage"], rotate=-90)

    # --- der eine Stage-Slot (ohne Nummer: die zeigt der Auswahl-Knopf)
    p.frame(X_START, frameTopMM, frameBottomMM, frameWidthMM)
    p.line("Linien", X_START + SUB_DX - 6.5, 82.0, X_START + SUB_DX + 6.5, 82.0, COL["frame"], sw=0.2)

    # --- Preset-Spalte (wie Sofonisba)
    p.frame(PRESET_X, 12.0, 127.0, presetFrameWidthMM)
    p.line("Linien", PRESET_X - 9.0, PRESET_LINE_Y, PRESET_X + 9.0, PRESET_LINE_Y, COL["frame"])
    p.text(PRESET_X + 6.0, (ARM_Y[0] + ARM_Y[-1]) / 2.0, "PRESETS", 3.4, COL["ink"], rotate=-90)
    p.text(PRESET_X + 6.0, (SLOT_Y[0] + SLOT_Y[-1]) / 2.0, "PRESET NR", 3.4, COL["ink"], rotate=-90)
    for y, s in zip(ARM_Y, ("LOAD", "SAVE", "SCALE", "KEY")):
        p.text(PRESET_X - 3.4, y, s, FS_SMALL, COL["ink"], anchor="end")
    for k, y in enumerate(SLOT_Y):
        p.text(PRESET_X - 4.0, y, str(k + 1), 2.9, COL["ink"], anchor="end")

    return p


# ---------------------------------------------------------------------------
# Vorschau mit Bauteilen (nur zum Pruefen, nie fuer Rack)
# ---------------------------------------------------------------------------
def preview_layer():
    v = Preview()
    v.screws(W)
    for y in EXT_Y:
        v.jack(COL_EXT, y)
    for s in range(2):
        v.knob(CTRL_X[s], TEMPO_Y, d=10.0)
        for y in (ATTEN_Y, BEATS_Y, ADDR_Y):
            v.trim(CTRL_X[s], y)
        for y in (RUN_Y, REV_Y, PEND_Y, ADDR_EXT_Y, ADDR_CONT_Y, STROBE_Y, RESET_Y):
            v.btn(CTRL_X[s], y)
        for y in (START_Y, STOP_Y, TEMPO_CV_Y, BEATS_CV_Y, P1_Y, P2_Y, ALL_Y, ADDR_CV_Y, ADDR_CH_Y):
            v.jack(JACK_X[s], y)
        v.rect(BPM_X[s] - 11, BPM_Y - 4.5, 22, 9, "#28282c")
        for y in OUT_Y:
            v.jack(OUT_X[s], y)
    v.light(LINK_X, LINK_Y)
    v.select(OUT_X[0], SELECT_Y)
    v.activate(OUT_X[0], ACTIVATE_Y)
    x = X_START
    for y in (VOLT_Y, TIME_Y):
        v.rect(x + SLIDER_DX - 4, y - 25, 8, 50, "#28282c")
    v.light(x + SLIDER_DX - LED_DX, LED_Y)
    v.light(x + SLIDER_DX + LED_DX, LED_Y, "#b03030")
    for k, y in enumerate(BTN_Y):
        v.btn(x + BTN_DX[0], y)
        if k != 3:          # Reihe ENABLE hat nur einen Taster
            v.btn(x + BTN_DX[1], y)
    v.trim(x + CURVE_DX, CURVE_Y)
    v.btn(x + SHAPE_DX, CURVE_Y)
    v.rect(x + SUB_DX - 4.5, TRANGE_Y - 4.5, 9, 9, "#28282c")
    v.knob(x + SUB_DX, RANGE_Y, d=10.0)
    for x in TOP_X:
        v.btn(x, TOP_Y)
    for y in ARM_Y + SLOT_Y:
        v.btn(PRESET_X, y)
    return v.layer()


if __name__ == "__main__":
    run("Lucia", "res/Lucia.svg", build, preview_layer, LAYOUT)
