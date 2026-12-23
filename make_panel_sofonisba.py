#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Sofonisba (struct Marf248, 136 HP).

Erzeugt res/Sofonisba.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsplatten, Trennlinien, Legende und alle
Beschriftungen. Regler, Buchsen, Taster und LEDs zeichnet weiterhin der
C++-Code darueber.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/SofonisbaLayout.hpp, und Marf248Widget (Sofonisba.cpp)
liest sie von dort. Position aendern: hier, Skript ausfuehren, neu kompilieren.

Text wird direkt beim Erzeugen in Pfade umgewandelt (fontTools), die Datei
ist damit sofort Rack-tauglich. Ohne Umwandlung (--keep-text) bleibt echter
Text stehen, z.B. zum Nacharbeiten in Inkscape; dann vor dem Einsatz in
Rack "Pfad > Objekt in Pfad" ausfuehren.

Aufruf:
    python3 make_panel_sofonisba.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_sofonisba.py --preview      # zusaetzlich Vorschau mit Bauteilen

Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py
im selben Ordner.
"""

from panel_common import (COL, FRAME_STROKE, FS_TITLE, FS_HEAD, FS_LABEL, FS_SMALL,
                          FS_BRAND_WIDE, FS_CTRL, LABEL_DY, PLUGIN_NAME, Layout, Panel, Preview, run)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an Marf248Widget)
# ---------------------------------------------------------------------------
# 158 -> 136: OBERGRENZE. Bei 400% Zoom legt Rack einen Framebuffer von
# 16 x Panelbreite (px) an, die Texturgrenze liegt meist bei 32768 px
# (136 HP = 2040 px -> 32640 px). Mehr als 136 HP wird dort nicht gezeichnet.
HP = 136
W = HP * 5.08
CX = W / 2.0
NUM_STAGES = 16

LEGEND_BOX_W = 32.0         # Legendenbox (40 -> 32)
LEGEND_GAP = 1.0            # Luft zwischen Legende und Stage 1
STAGE_LEGEND_WIDTH_MM = LEGEND_BOX_W + LEGEND_GAP
X_STEP = 30.0               # 36 -> 30
frameWidthMM = 28.0         # 32 -> 28
frameTopMM, frameBottomMM = 12.0, 126.0
gapControlsToJacks = 22.0   # 19 -> 22 (breitere Bedienspalte)
gapJacksToOutputs = 18.0
gapOutputsToStage = 22.5    # 24 -> 22,5: rueckt die Preset-Spalte 3 mm nach links,
                            # weg von der Schraube unten rechts
outputsFrameWidthMM = 12.0
controlsFrameWidthMM = 20.0  # 14 -> 20
CTRL_ELEM_SHIFT = 2.5        # Bauteile der Bedienspalte aus der Mitte versetzt
CTRL_LABEL_AIR = 1.05        # Luft zwischen Bauteilrand und Beschriftung (vorher 0,25)
JACK_ELEM_SHIFT = 1.5        # Buchsen der Jacks-Spalte aus der Mitte versetzt (wie CTRL_ELEM_SHIFT)
COL_EXT = 18.0
colToControlsGap = 22.0     # 19 -> 22 (breitere Bedienspalte)

# Spaltenmitten von links nach rechts, je Section {A, B}
_ctrl_a = COL_EXT + colToControlsGap
_jack_a = _ctrl_a + gapControlsToJacks
_out_a = _jack_a + gapJacksToOutputs
X_START = _out_a + gapOutputsToStage + STAGE_LEGEND_WIDTH_MM     # Mitte Stage 1
_out_b = X_START + (NUM_STAGES - 1) * X_STEP + gapOutputsToStage
_jack_b = _out_b + gapJacksToOutputs
_ctrl_b = _jack_b + gapControlsToJacks
PRESET_X = _ctrl_b + colToControlsGap
COL_CTRL = (_ctrl_a, _ctrl_b)   # Mitte des Rahmens
COL_JACK = (_jack_a, _jack_b)   # Mitte des Rahmens
OUT_X = (_out_a, _out_b)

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

# Stage-Spalte: *_DX relativ zur Spaltenmitte. Slider 8 x 50 mm (StageSlider)
SLIDER_DX = -8.6
VOLT_Y, TIME_Y = 42.0, 98.0
LED_DX, LED_Y = 1.5, 14.5   # Stage-LEDs A/B links/rechts der Slider-Achse,
                            # mittig zwischen Rahmenlinie (12) und Slider-Oberkante (17)
BTN_DX = (0.5, 8.5)
BTN_Y = (20.0, 28.0, 36.0, 44.0, 52.0, 60.0, 68.0, 76.0)
SUB_DX = 4.5                 # Mitte der Taster-Unterspalte (Shape/Curve, TRange, Range)
CURVE_DX, SHAPE_DX, CURVE_Y = SUB_DX - 4.0, SUB_DX + 4.0, 88.0
SHAPE_LED_DX = (SHAPE_DX - 3.0, SHAPE_DX + 3.0)   # EXP-/LOG-LED neben dem Shape-Taster
TRANGE_Y, RANGE_Y = 100.0, 115.0

# Kopfzeile: Clear, Reset Values, Auto-Fill rechts neben dem Modulnamen
TOP_X = tuple(CX + 24.0 + 12.0 * k for k in range(3))
TOP_Y = 6.0

# Preset-Spalte
ARM_Y = (20.0, 28.0, 36.0, 44.0)            # LOAD, SAVE, SCALE, KEY
SLOT_Y = tuple(53.0 + 6.3 * k for k in range(12))   # Taster 6,1 mm hoch: 0,2 mm Luft
PRESET_LINE_Y = 48.5                        # mittig zwischen KEY und Preset 1

# Werte, die der C++-Code braucht -> src/SofonisbaLayout.hpp
LAYOUT = Layout("src/SofonisbaLayout.hpp", "SofonisbaLayout",
                "COL_EXT EXT_Y CTRL_X JACK_X BPM_X OUT_X OUT_Y "
                "TEMPO_Y ATTEN_Y BEATS_Y RUN_Y REV_Y PEND_Y ADDR_Y ADDR_EXT_Y ADDR_CONT_Y "
                "STROBE_Y RESET_Y START_Y STOP_Y TEMPO_CV_Y BPM_Y BEATS_CV_Y P1_Y P2_Y "
                "ALL_Y ADDR_CV_Y ADDR_CH_Y "
                "X_START X_STEP "
                "SLIDER_DX VOLT_Y TIME_Y LED_DX LED_Y BTN_DX BTN_Y CURVE_DX SHAPE_DX "
                "SHAPE_LED_DX CURVE_Y SUB_DX TRANGE_Y RANGE_Y "
                "TOP_X TOP_Y PRESET_X ARM_Y SLOT_Y",
                globals())

LEGEND_ROWS = tuple(zip(BTN_Y + (CURVE_Y, TRANGE_Y, RANGE_Y), (
    "PULSE 1 | 2", "SKIP | MUTE", "STOP | SUSTAIN", "ENABLE", "FIRST | LAST",
    "SLOPE | Q-GLIDE", "QUANT | VOLT EXT", "TIME EXT | NORM", "CURVE | SHAPE",
    "TIME RANGE", "RANGE")))

# ---------------------------------------------------------------------------
# Panel-Aufbau
# ---------------------------------------------------------------------------
def build(te):
    p = Panel(te, W)

    # --- Kopfzeile: Modulname, Pluginname, Untertitel, Section-Namen
    p.text(CX, 3.5, "SOFONISBA", FS_TITLE, COL["ink"])
    p.text(13.0, 5.0, PLUGIN_NAME, FS_BRAND_WIDE, COL["ink_soft"], anchor="start")
    p.text(W - 13.0, 5.0, "dual 16-stage arbitrary function generator", FS_BRAND_WIDE,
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
    for ctrl, jack, out, sc, side, e, je in sections:
        # Controls-Spalte. Die Bauteile sitzen um CTRL_ELEM_SHIFT zur Seite ohne
        # Beschriftung versetzt, damit Bauteil + Beschriftung als Gruppe mittig
        # in der Spalte stehen (Section A: Bauteile nach rechts, Section B nach links).
        p.frame(ctrl, 12.0, 120.0, controlsFrameWidthMM, band=sc)
        # TEMPO ueber dem Rahmen: der Tempo-Knopf (y=20) laesst im Rahmen keinen Platz
        for y in (44.0, 58.0, 77.0):
            p.line("Linien", e - 4.0, y, e + 4.0, y, COL["frame"])
        p.text(e, 10.0, "TEMPO", FS_CTRL, COL["ink"])
        # Abstand = Bauteilradius + CTRL_LABEL_AIR (Trimpot ca. 3,1 mm, LEDButton
        # ca. 2,45 mm). Mit 0,25 mm Luft klebten die Beschriftungen am Bauteil,
        # jetzt sitzen sie mittiger im freien Raum zwischen Bauteil und Rahmen.
        # Passt ein Text nicht zwischen Bauteil und Rahmenkante (0,5 mm Luft),
        # wird die Schrift fuer dieses Label verkleinert.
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

        # Jacks-Spalte mit dunkler Platte fuer P1/P2/ALL. Rahmen, Platte und
        # Linien bleiben mittig (jack), die Buchsen sitzen um JACK_ELEM_SHIFT
        # zur unbeschrifteten Seite versetzt (je), damit die Beschriftung
        # daneben Platz bis zur Rahmenlinie hat.
        p.frame(jack, 12.0, 121.0, 20.0, band=sc)
        p.rect("Felder", jack - 9.2, 69.2, 18.4, 27.0, COL["plate"], r=0.8)
        for y in (33.0, 97.0):
            p.line("Linien", jack - 9.0, y, jack + 9.0, y, COL["frame"])
        jack_labels = ((START_Y, "START", False), (STOP_Y, "STOP", False), (TEMPO_CV_Y, "CV", False),
                       (BEATS_CV_Y, "BEAT", False), (P1_Y, "P1", True), (P2_Y, "P2", True),
                       (ALL_Y, "ALL", True), (ADDR_CV_Y, "ADDR", False), (ADDR_CH_Y, "CH", False))
        for y, s, on_plate in jack_labels:
            gap = 5.4 if on_plate else 4.6
            # Wie in der TEMPO-Spalte: passt ein Wort nicht zwischen Buchse und
            # Rahmenlinie (bzw. Plattenkante) mit 0,5 mm Luft, wird nur dieses
            # Wort verkleinert. Seit dem Buchsenversatz passt alles in voller
            # Groesse, die Regel bleibt als Sicherung fuer neue Beschriftungen.
            edge = 9.2 if on_plate else 10.0 - FRAME_STROKE / 2.0
            room = edge + JACK_ELEM_SHIFT - 0.5 - gap
            fs = FS_SMALL
            w = te.width(s, fs)
            if w > room:
                fs = fs * room / w
            p.text(je + side * gap, y, s, fs,
                   COL["plate_ink"] if on_plate else COL["ink"],
                   anchor="end" if side < 0 else "start")

        # Ausgangsspalte VOUT/TOUT/TIME komplett als dunkle Platte
        p.frame(out, 12.0, 61.0, outputsFrameWidthMM, fill=COL["plate"])
        p.rect("Felder", out - 5.4, 12.6, 10.8, 1.1, sc, r=0.4)
        for y, s in zip(OUT_Y, ("VOUT", "TOUT", "TIME")):
            p.text(out, y + LABEL_DY, s, FS_LABEL, COL["plate_ink"], valign="top")

    # --- Stage-Legende (wie addStageLegend)
    boxW = LEGEND_BOX_W
    boxLeft = X_START - frameWidthMM / 2.0 - LEGEND_GAP - boxW
    p.rect("Felder", boxLeft, 12.0, boxW, 70.5 - 12.0, COL["legend"], COL["stage"], sw=0.5, r=1.0)
    p.rect("Felder", boxLeft, 73.5, boxW, 126.0 - 73.5, COL["legend"], COL["stage"], sw=0.5, r=1.0)
    rightX = boxLeft + boxW - 2.0
    for y, s in LEGEND_ROWS:
        p.text(rightX, y, s, FS_LABEL, COL["stage"], anchor="end")
    vx = boxLeft + 4.5
    p.text(vx, VOLT_Y, "VOLTAGE", FS_LABEL, COL["stage"], rotate=-90)
    p.text(vx, TIME_Y, "TIME", FS_LABEL, COL["stage"], rotate=-90)

    # --- 16 Stage-Spalten mit Nummer
    for i in range(NUM_STAGES):
        x = X_START + i * X_STEP
        p.frame(x, frameTopMM, frameBottomMM, frameWidthMM)
        p.text(x + SUB_DX, 14.7, str(i + 1), FS_HEAD, COL["stage"])
        # feine Trennlinie zwischen Taster-Block und Shape/Curve-Block
        p.line("Linien", x + SUB_DX - 6.5, 82.0, x + SUB_DX + 6.5, 82.0, COL["frame"], sw=0.2)

    # --- Preset-Spalte
    p.frame(PRESET_X, 12.0, 127.0, 20.0)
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
    for i in range(NUM_STAGES):
        x = X_START + i * X_STEP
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
    run("Sofonisba", "res/Sofonisba.svg", build, preview_layer, LAYOUT)
