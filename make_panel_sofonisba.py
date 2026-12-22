#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Sofonisba (struct Marf248, 136 HP).

Erzeugt res/Sofonisba.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsplatten, Trennlinien, Legende und alle
Beschriftungen. Regler, Buchsen, Taster und LEDs zeichnet weiterhin der
C++-Code darueber.

Alle Positionen sind 1:1 aus Marf248Widget (Sofonisba.cpp) uebernommen.
Aendert sich dort eine Position, muss sie hier mitgezogen werden.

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
                          FS_BRAND_WIDE, FS_CTRL, PLUGIN_NAME, Panel, Preview, run)

# ---------------------------------------------------------------------------
# Geometrie, 1:1 aus Marf248Widget
# ---------------------------------------------------------------------------
# 158 -> 136: OBERGRENZE. Bei 400% Zoom legt Rack einen Framebuffer von
# 16 x Panelbreite (px) an, die Texturgrenze liegt meist bei 32768 px
# (136 HP = 2040 px -> 32640 px). Mehr als 136 HP wird dort nicht gezeichnet.
HP = 136
W = HP * 5.08
NUM_STAGES = 16

LEGEND_BOX_W = 32.0         # Legendenbox (40 -> 32)
LEGEND_GAP = 1.0            # Luft zwischen Legende und Stage 1
STAGE_LEGEND_WIDTH_MM = LEGEND_BOX_W + LEGEND_GAP
xStep = 30.0                # 36 -> 30
frameWidthMM = 28.0         # 32 -> 28
SLIDER_X = -8.6             # sliderColOffsetX
BTN_X = (0.5, 8.5)          # buttonColOffsets
SUB_X = 4.5                 # Mitte der Taster-Unterspalte (Shape/Curve, TRange, Range)
frameTopMM, frameBottomMM = 12.0, 126.0
gapControlsToJacks = 22.0   # 19 -> 22 (breitere Bedienspalte)
gapJacksToOutputs = 18.0
gapOutputsToStage = 24.0    # 26 -> 24
outputsFrameWidthMM = 12.0
controlsFrameWidthMM = 20.0  # 14 -> 20
CTRL_ELEM_SHIFT = 2.5        # Bauteile der Bedienspalte aus der Mitte versetzt
CTRL_LABEL_AIR = 1.05        # Luft zwischen Bauteilrand und Beschriftung (vorher 0,25)
JACK_ELEM_SHIFT = 1.5        # Buchsen der Jacks-Spalte aus der Mitte versetzt (wie CTRL_ELEM_SHIFT)
colExt = 18.0
colToControlsGap = 22.0     # 19 -> 22 (breitere Bedienspalte)

colAControls = colExt + colToControlsGap
colAJacks = colAControls + gapControlsToJacks
colAOutputs = colAJacks + gapJacksToOutputs
xStart = colAOutputs + gapOutputsToStage + STAGE_LEGEND_WIDTH_MM
colBOutputs = xStart + (NUM_STAGES - 1) * xStep + gapOutputsToStage
colBJacks = colBOutputs + gapJacksToOutputs
colBControls = colBJacks + gapControlsToJacks
colPresets = colBControls + colToControlsGap

titleCenterMM = W / 2.0
colClear = titleCenterMM + 24.0

# ---------------------------------------------------------------------------
# Panel-Aufbau
# ---------------------------------------------------------------------------
def build(te):
    p = Panel(te, W)

    # --- Kopfzeile: Modulname, Pluginname, Untertitel, Section-Namen
    p.text(titleCenterMM, 3.5, "SOFONISBA", FS_TITLE, COL["ink"])
    p.text(13.0, 5.0, PLUGIN_NAME, FS_BRAND_WIDE, COL["ink_soft"], anchor="start")
    p.text(W - 13.0, 5.0, "dual 16-stage arbitrary function generator", FS_BRAND_WIDE,
           COL["ink_soft"], anchor="end")
    p.text(colAJacks, 10.0, "SECTION A", FS_HEAD, COL["sec_a"])
    p.text(colBJacks, 10.0, "SECTION B", FS_HEAD, COL["sec_b"])
    # Clear / Reset Values / Auto-Fill (Taster bei y=6)
    for dx, s in ((0, "CLEAR"), (12, "RESET"), (24, "FILL")):
        p.text(colClear + dx, 10.4, s, FS_SMALL, COL["ink"])

    # --- EXT-Spalte (geteilte Eingaenge A-D)
    p.frame(colExt, 12.0, 108.0, 20.0)
    for y, s in ((22, "EXT A"), (44, "EXT B"), (66, "EXT C"), (88, "EXT D")):
        p.text(colExt, y + 5.5, s, FS_LABEL, COL["stage"], valign="top")

    # --- Section A / B
    sections = (
        # (ctrl, jack, out, Farbe, Seite der Beschriftung: -1 links, +1 rechts)
        (colAControls, colAJacks, colAOutputs, COL["sec_a"], -1),
        (colBControls, colBJacks, colBOutputs, COL["sec_b"], +1),
    )
    for ctrl, jack, out, sc, side in sections:
        # Controls-Spalte. Die Bauteile sitzen um CTRL_ELEM_SHIFT zur Seite ohne
        # Beschriftung versetzt, damit Bauteil + Beschriftung als Gruppe mittig
        # in der Spalte stehen (Section A: Bauteile nach rechts, Section B nach links).
        e = ctrl - side * CTRL_ELEM_SHIFT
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
        ctrl_labels = ((30, "ATT", 3.1), (38, "BEAT", 3.1), (50, "RUN", 2.45),
                       (64, "REV", 2.45), (72, "PEND", 2.45), (83, "ADDR", 3.1),
                       (91, "EXT", 2.45), (99, "CONT", 2.45), (107, "STRB", 2.45),
                       (115, "RST", 2.45))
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
        je = jack - side * JACK_ELEM_SHIFT
        p.frame(jack, 12.0, 121.0, 20.0, band=sc)
        p.rect("Felder", jack - 9.2, 69.2, 18.4, 27.0, COL["plate"], r=0.8)
        for y in (33.0, 97.0):
            p.line("Linien", jack - 9.0, y, jack + 9.0, y, COL["frame"])
        jack_labels = ((20, "START", False), (28, "STOP", False), (41, "CV", False),
                       (63, "BEAT", False), (76, "P1", True), (84, "P2", True),
                       (92, "ALL", True), (105, "ADDR", False), (113, "CH", False))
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
        for y, s in ((20, "VOUT"), (34.5, "TOUT"), (49, "TIME")):
            p.text(out, y + 5.5, s, FS_LABEL, COL["plate_ink"], valign="top")

    # --- Stage-Legende (wie addStageLegend)
    boxW = LEGEND_BOX_W
    boxLeft = xStart - frameWidthMM / 2.0 - LEGEND_GAP - boxW
    p.rect("Felder", boxLeft, 12.0, boxW, 70.5 - 12.0, COL["legend"], COL["stage"], sw=0.5, r=1.0)
    p.rect("Felder", boxLeft, 73.5, boxW, 126.0 - 73.5, COL["legend"], COL["stage"], sw=0.5, r=1.0)
    rightX = boxLeft + boxW - 2.0
    rows = ((20, "PULSE 1 | 2"), (28, "SKIP | MUTE"), (36, "STOP | SUSTAIN"),
            (44, "ENABLE"), (52, "FIRST | LAST"), (60, "SLOPE | Q-GLIDE"),
            (68, "QUANT | VOLT EXT"), (76, "TIME EXT | NORM"), (88, "CURVE | SHAPE"),
            (100, "TIME RANGE"), (115, "RANGE"))
    for y, s in rows:
        p.text(rightX, y, s, FS_LABEL, COL["stage"], anchor="end")
    vx = boxLeft + 4.5
    p.text(vx, 42.0, "VOLTAGE", FS_LABEL, COL["stage"], rotate=-90)
    p.text(vx, 98.0, "TIME", FS_LABEL, COL["stage"], rotate=-90)

    # --- 16 Stage-Spalten mit Nummer
    for i in range(NUM_STAGES):
        x = xStart + i * xStep
        p.frame(x, frameTopMM, frameBottomMM, frameWidthMM)
        p.text(x + SUB_X, 14.7, str(i + 1), FS_HEAD, COL["stage"])
        # feine Trennlinie zwischen Taster-Block und Shape/Curve-Block
        p.line("Linien", x + SUB_X - 6.5, 82.0, x + SUB_X + 6.5, 82.0, COL["frame"], sw=0.2)

    # --- Preset-Spalte
    p.frame(colPresets, 12.0, 127.0, 20.0)
    p.line("Linien", colPresets - 9.0, 49.0, colPresets + 9.0, 49.0, COL["frame"])
    p.text(colPresets + 6.0, 32.0, "PRESETS", 3.4, COL["ink"], rotate=-90)
    p.text(colPresets + 6.0, (55.0 + 55.0 + 66.0) / 2.0, "PRESET NR", 3.4, COL["ink"], rotate=-90)
    for y, s in ((20, "LOAD"), (28, "SAVE"), (36, "SCALE"), (44, "KEY")):
        p.text(colPresets - 3.4, y, s, FS_SMALL, COL["ink"], anchor="end")
    for k in range(12):
        p.text(colPresets - 4.0, 55.0 + 6.0 * k, str(k + 1), 2.9, COL["ink"], anchor="end")

    return p


# ---------------------------------------------------------------------------
# Vorschau: Bauteile grob angedeutet (nur zum Pruefen, nie fuer Rack)
# ---------------------------------------------------------------------------
def preview_layer():
    v = Preview()
    jack, btn, trim, knob = v.jack, v.btn, v.trim, v.knob

    def rect(x, y, w, h, fill):
        v.rect(x, y, w, h, fill)

    for y in (22, 44, 66, 88):
        jack(colExt, y)
    for ctrl0, jk, out, side in ((colAControls, colAJacks, colAOutputs, -1), (colBControls, colBJacks, colBOutputs, 1)):
        ctrl = ctrl0 - side * CTRL_ELEM_SHIFT
        knob(ctrl, 20)
        trim(ctrl, 30)
        trim(ctrl, 38)
        for y in (50, 64, 72, 91, 99, 107, 115):
            btn(ctrl, y)
        trim(ctrl, 83)
        for y in (20, 28, 41, 63, 76, 84, 92, 105, 113):
            jack(jk - side * JACK_ELEM_SHIFT, y)
        rect(jk - 11, 46.5, 22, 9, "#28282c")
        for y in (20, 34.5, 49):
            jack(out, y)
    for i in range(NUM_STAGES):
        x = xStart + i * xStep
        sx = x + SLIDER_X
        rect(sx - 4, 42 - 25, 8, 50, "#28282c")
        rect(sx - 4, 98 - 25, 8, 50, "#28282c")
        for k, y in enumerate((20, 28, 36, 44, 52, 60, 68, 76)):
            btn(x + BTN_X[0], y)
            if k != 3:
                btn(x + BTN_X[1], y)
        btn(x + SUB_X + 4, 88)
        trim(x + SUB_X - 4, 88)
        rect(x + SUB_X - 4.5, 95.5, 9, 9, "#28282c")
        knob(x + SUB_X, 115)
    for dx in (0, 12, 24):
        btn(colClear + dx, 6)
    for y in (20, 28, 36, 44):
        btn(colPresets, y)
    for k in range(12):
        btn(colPresets, 55 + 6 * k)
    return v.layer()


if __name__ == "__main__":
    run("Sofonisba", "res/Sofonisba.svg", build, preview_layer)
