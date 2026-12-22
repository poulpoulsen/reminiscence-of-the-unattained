#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Lucia (struct Marf248, Marf248CompactWidget, 53 HP).

Erzeugt res/Lucia.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsplatten, Trennlinien, Legende und alle
Beschriftungen. Regler, Buchsen, Taster und LEDs zeichnet weiterhin der
C++-Code darueber.

Stil, Farben, Schriftgroessen und Hilfsklassen sind 1:1 aus
make_panel_sofonisba.py uebernommen. Lucia ist Sofonisba mit nur EINEM
sichtbaren Stage-Slot; Section A/B, EXT-Spalte, Legende und Presets sehen
genauso aus. Unterschiede: Buchsenspalte 24 mm breit (Platz fuer die
22-mm-BPM-Anzeige), VOUT-Spalte 16 mm breit, darunter in Section A die
Stage-Auswahl (Auswahl-Knopf + Aktivieren-Taster).

Alle Positionen sind 1:1 aus Marf248CompactWidget (Sofonisba.cpp)
uebernommen. Aendert sich dort eine Position, muss sie hier mitgezogen
werden. Auch die HP-Rechnung ist dieselbe wie im C++-Code.

Aufruf:
    python3 make_panel_lucia.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_lucia.py --preview      # zusaetzlich Vorschau mit Bauteilen

Benoetigt: python3-fonttools (sudo apt install python3-fonttools
oder pip install fonttools).
"""

import argparse
import math
import os
import sys

# ---------------------------------------------------------------------------
# Farben (identisch zu make_panel_sofonisba.py)
# ---------------------------------------------------------------------------
COL = {
    "bg":        "#e4e1d8",   # Grundflaeche, warmes Silber
    "frame_fill": "#ece9e2",  # Innenflaeche der Rahmen
    "frame":     "#6b6b73",   # Rahmenlinie
    "ink":       "#26262a",   # Standard-Schrift
    "ink_soft":  "#5c5a55",   # Nebenschrift (Pluginname, Untertitel)
    "sec_a":     "#1d5c86",   # Section A
    "sec_b":     "#a3402a",   # Section B
    "stage":     "#0f6a63",   # Stage-/Legenden-Teal
    "legend":    "#d5e3df",   # Legenden-Hintergrund
    "plate":     "#2d2d31",   # dunkle Ausgangsplatte
    "plate_ink": "#f0ede4",   # Schrift auf der Ausgangsplatte
}

FRAME_STROKE = 0.3   # mm
FRAME_RADIUS = 1.0   # mm

# Schriftgroessen (Em-Hoehe in mm), wie Sofonisba
FS_TITLE = 4.4
FS_HEAD = 2.5
FS_LABEL = 2.2
FS_SMALL = 1.7
FS_BRAND_WIDE = 2.5  # Pluginname/Untertitel (wie panel_common.py)
FS_CTRL = 2.0
# Texte auf den Teal-Feldern (Stage-Legende, Stage-Auswahl), groesser als die
# uebrigen Beschriftungen. FS_LEGEND gleich wie in make_panel_scacchi.py.
FS_LEGEND = 2.8
FS_STAGE_HEAD = 3.2    # STAGE ueber dem Auswahl-Knopf
FS_ACTIVATE = 2.4      # Beschriftung des Aktivieren-Tasters

# ---------------------------------------------------------------------------
# Geometrie, 1:1 aus Marf248CompactWidget
# ---------------------------------------------------------------------------
STAGE_LEGEND_WIDTH_MM = 42.0
frameWidthMM = 32.0
frameTopMM, frameBottomMM = 12.0, 126.0
colToControlsGap = 22.0        # wie Sofonisba
controlsFrameWidthMM = 20.0    # wie Sofonisba (vorher 14)
gapControlsToJacks = 24.0      # 10 + 12 + 2 mm Luft
jacksFrameWidthMM = 24.0       # BPM-Anzeige ist 22 mm breit
gapJacksToOutputs = 22.0       # 12 + 8 + 2 mm Luft
outputsFrameWidthMM = 16.0     # Platz fuer den 14-mm-Auswahl-Knopf
gapOutputsToStage = 26.0
presetFrameWidthMM = 20.0
CTRL_ELEM_SHIFT = 2.5          # wie Sofonisba
CTRL_LABEL_AIR = 1.05          # wie Sofonisba
JACK_ELEM_SHIFT = 1.5          # wie Sofonisba

colExt = 18.0
colAControls = colExt + colToControlsGap
colAJacks = colAControls + gapControlsToJacks
colAOutputs = colAJacks + gapJacksToOutputs
xStart = colAOutputs + gapOutputsToStage + STAGE_LEGEND_WIDTH_MM   # der eine Stage-Slot
colBOutputs = xStart + gapOutputsToStage
colBJacks = colBOutputs + gapJacksToOutputs
colBControls = colBJacks + gapControlsToJacks
colPresets = colBControls + colToControlsGap

# HP wie im C++-Code: rechte Preset-Rahmenkante + 10 mm Rand, aufgerundet
HP = int(math.ceil((colPresets + presetFrameWidthMM / 2.0 + 10.0) / 5.08))
W = HP * 5.08
H = 128.5

titleCenterMM = W / 2.0
btnX0 = titleCenterMM + 18.0     # Clear; Reset und Auto-Fill im 12-mm-Abstand

SELECT_KNOB_Y = 84.0             # Auswahl-Knopf (14 mm)
ACTIVATE_Y = 106.0               # Aktivieren-Taster (8 mm)

# ---------------------------------------------------------------------------
# Text -> Pfad (fontTools)
# ---------------------------------------------------------------------------
class TextEngine:
    def __init__(self, font_path, keep_text):
        self.keep_text = keep_text
        self.font_path = font_path
        self.family = "Nunito"
        if keep_text:
            return
        try:
            from fontTools.ttLib import TTFont
        except ImportError:
            sys.exit("fontTools fehlt: sudo apt install python3-fonttools "
                     "(oder --keep-text verwenden)")
        self.font = TTFont(font_path)
        self.glyphs = self.font.getGlyphSet()
        self.cmap = self.font.getBestCmap()
        self.upem = self.font["head"].unitsPerEm
        self.hmtx = self.font["hmtx"]
        os2 = self.font["OS/2"]
        self.cap = getattr(os2, "sCapHeight", 0) or int(self.upem * 0.7)

    def width(self, text, size):
        """Textbreite in mm (fuer Ausrichtung und Kollisionspruefung)."""
        if self.keep_text:
            return len(text) * size * 0.6
        total = 0
        for ch in text:
            g = self.cmap.get(ord(ch))
            if g:
                total += self.hmtx[g][0]
        return total * size / self.upem

    def render(self, x, y, text, size, color, anchor="middle", valign="middle", rotate=0.0):
        """Gibt ein SVG-Element zurueck. (x, y) = Ankerpunkt in mm.
        anchor: start/middle/end, valign: middle (Versalhoehe mittig) oder top."""
        w = self.width(text, size)
        dx = {"start": 0.0, "middle": -w / 2.0, "end": -w}[anchor]
        cap = (self.cap / self.upem * size) if not self.keep_text else size * 0.7
        dy = cap / 2.0 if valign == "middle" else cap
        rot = f' transform="rotate({rotate:.3f} {x:.3f} {y:.3f})"' if rotate else ""

        if self.keep_text:
            return (f'<text x="{x + dx:.3f}" y="{y + dy:.3f}" font-family="{self.family}" '
                    f'font-weight="bold" font-size="{size:.3f}" fill="{color}"{rot}>'
                    f'{escape(text)}</text>')

        from fontTools.pens.svgPathPen import SVGPathPen
        from fontTools.pens.transformPen import TransformPen
        s = size / self.upem
        pen = SVGPathPen(self.glyphs)
        cursor = 0
        for ch in text:
            g = self.cmap.get(ord(ch))
            if not g:
                continue
            # Fontkoordinaten (y nach oben) -> Panel-mm (y nach unten)
            t = (s, 0, 0, -s, x + dx + cursor * s, y + dy)
            self.glyphs[g].draw(TransformPen(pen, t))
            cursor += self.hmtx[g][0]
        d = pen.getCommands()
        if not d:
            return ""
        return f'<path d="{d}" fill="{color}"{rot}/>'


def escape(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


# ---------------------------------------------------------------------------
# Panel-Aufbau
# ---------------------------------------------------------------------------
class Panel:
    def __init__(self, te):
        self.te = te
        self.layers = {}
        self.order = []

    def add(self, layer, el):
        if layer not in self.layers:
            self.layers[layer] = []
            self.order.append(layer)
        if el:
            self.layers[layer].append(el)

    def rect(self, layer, x, y, w, h, fill, stroke=None, sw=FRAME_STROKE, r=0.0):
        st = f' stroke="{stroke}" stroke-width="{sw}"' if stroke else ""
        rr = f' rx="{r}" ry="{r}"' if r else ""
        self.add(layer, f'<rect x="{x:.3f}" y="{y:.3f}" width="{w:.3f}" height="{h:.3f}"{rr} fill="{fill}"{st}/>')

    def line(self, layer, x1, y1, x2, y2, color, sw=FRAME_STROKE):
        self.add(layer, f'<line x1="{x1:.3f}" y1="{y1:.3f}" x2="{x2:.3f}" y2="{y2:.3f}" '
                        f'stroke="{color}" stroke-width="{sw}" stroke-linecap="round"/>')

    def text(self, x, y, s, size, color, **kw):
        self.add("Beschriftung", self.te.render(x, y, s, size, color, **kw))

    def frame(self, cx, top, bottom, width, fill=None, band=None):
        """Rahmen wie StageFrame, optional mit farbigem Kopfband (Section)."""
        x = cx - width / 2.0
        self.rect("Felder", x, top, width, bottom - top, fill or COL["frame_fill"],
                  COL["frame"], r=FRAME_RADIUS)
        if band:
            self.rect("Felder", x + 0.6, top + 0.6, width - 1.2, 1.1, band, r=0.4)

    def svg(self, extra_layers=""):
        out = [f'<?xml version="1.0" encoding="UTF-8"?>',
               f'<svg xmlns="http://www.w3.org/2000/svg" '
               f'xmlns:inkscape="http://www.inkscape.org/namespaces/inkscape" '
               f'width="{W:.2f}mm" height="{H}mm" viewBox="0 0 {W:.2f} {H}">']
        for name in self.order:
            out.append(f'<g id="{name}" inkscape:groupmode="layer" inkscape:label="{name}">')
            out.extend(self.layers[name])
            out.append('</g>')
        out.append(extra_layers)
        out.append('</svg>')
        return "\n".join(out)


def build(te):
    p = Panel(te)
    for layer in ("Hintergrund", "Felder", "Linien", "Beschriftung"):
        p.add(layer, None)

    # --- Hintergrund
    p.rect("Hintergrund", 0, 0, W, H, COL["bg"])

    # --- Kopfzeile: Modulname, Pluginname, Untertitel, Section-Namen
    p.text(titleCenterMM, 3.5, "LUCIA", FS_TITLE, COL["ink"])
    # Verbindungs-Licht fuer Scacchi, sitzt bei (titleCenterMM - 4.5, 10)
    p.text(titleCenterMM - 2.7, 10.0, "SCACCHI", FS_SMALL, COL["ink"], anchor="start")
    p.text(13.0, 5.0, "reminiscence of the unattained", FS_BRAND_WIDE, COL["ink_soft"], anchor="start")
    p.text(W - 13.0, 5.0, "compact 16-stage function generator", FS_BRAND_WIDE,
           COL["ink_soft"], anchor="end")
    p.text(colAJacks, 10.0, "SECTION A", FS_HEAD, COL["sec_a"])
    p.text(colBJacks, 10.0, "SECTION B", FS_HEAD, COL["sec_b"])
    # Clear / Reset Values / Auto-Fill (Taster bei y=6)
    for dx, s in ((0, "CLEAR"), (12, "RESET"), (24, "FILL")):
        p.text(btnX0 + dx, 10.4, s, FS_SMALL, COL["ink"])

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
    jw = jacksFrameWidthMM / 2.0
    for ctrl, jack, out, sc, side in sections:
        # Bedienspalte wie Sofonisba: Bauteile um CTRL_ELEM_SHIFT zur Seite
        # ohne Beschriftung versetzt.
        e = ctrl - side * CTRL_ELEM_SHIFT
        p.frame(ctrl, 12.0, 120.0, controlsFrameWidthMM, band=sc)
        for y in (44.0, 58.0, 77.0):
            p.line("Linien", e - 4.0, y, e + 4.0, y, COL["frame"])
        p.text(e, 10.0, "TEMPO", FS_CTRL, COL["ink"])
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

        # Buchsenspalte (24 mm) mit dunkler Platte fuer P1/P2/ALL; Rahmen,
        # Platte und Linien mittig, Buchsen um JACK_ELEM_SHIFT versetzt.
        je = jack - side * JACK_ELEM_SHIFT
        p.frame(jack, 12.0, 121.0, jacksFrameWidthMM, band=sc)
        p.rect("Felder", jack - jw + 0.8, 69.2, jacksFrameWidthMM - 1.6, 27.0, COL["plate"], r=0.8)
        for y in (33.0, 97.0):
            p.line("Linien", jack - jw + 1.0, y, jack + jw - 1.0, y, COL["frame"])
        jack_labels = ((20, "START", False), (28, "STOP", False), (41, "CV", False),
                       (63, "BEAT", False), (76, "P1", True), (84, "P2", True),
                       (92, "ALL", True), (105, "ADDR", False), (113, "CH", False))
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
        for y, s in ((20, "VOUT"), (34.5, "TOUT"), (49, "TIME")):
            p.text(out, y + 5.5, s, FS_LABEL, COL["plate_ink"], valign="top")

    # --- Stage-Auswahl unter VOUT/TOUT/TIME von Section A, im Legenden-Stil
    # (gehoert zum Stage-Slot und steht direkt neben der Legende)
    sx0 = colAOutputs - outputsFrameWidthMM / 2.0
    p.rect("Felder", sx0, 65.0, outputsFrameWidthMM, 113.0 - 65.0, COL["legend"],
           COL["stage"], sw=0.5, r=1.0)
    p.text(colAOutputs, 72.0, "STAGE", FS_STAGE_HEAD, COL["stage"])
    p.text(colAOutputs, (SELECT_KNOB_Y + 7.0 + ACTIVATE_Y - 4.0) / 2.0, "ACTIVATE",
           FS_ACTIVATE, COL["stage"])

    # --- Stage-Legende (wie Sofonisba)
    boxW = 40.0
    boxLeft = xStart - 16.0 - 1.0 - boxW
    p.rect("Felder", boxLeft, 12.0, boxW, 70.5 - 12.0, COL["legend"], COL["stage"], sw=0.5, r=1.0)
    p.rect("Felder", boxLeft, 73.5, boxW, 126.0 - 73.5, COL["legend"], COL["stage"], sw=0.5, r=1.0)
    rightX = boxLeft + boxW - 2.0
    rows = ((20, "PULSE 1 | 2"), (28, "SKIP | MUTE"), (36, "STOP | SUSTAIN"),
            (44, "ENABLE"), (52, "FIRST | LAST"), (60, "SLOPE | Q-GLIDE"),
            (68, "QUANT | VOLT EXT"), (76, "TIME EXT | NORM"), (88, "CURVE | SHAPE"),
            (100, "TIME RANGE"), (115, "RANGE"))
    for y, s in rows:
        p.text(rightX, y, s, FS_LEGEND, COL["stage"], anchor="end")
    vx = boxLeft + 4.5
    p.text(vx, 42.0, "VOLTAGE", FS_LEGEND, COL["stage"], rotate=-90)
    p.text(vx, 98.0, "TIME", FS_LEGEND, COL["stage"], rotate=-90)

    # --- der eine Stage-Slot (ohne Nummer: die zeigt der Auswahl-Knopf)
    p.frame(xStart, frameTopMM, frameBottomMM, frameWidthMM)
    p.line("Linien", xStart - 0.5, 82.0, xStart + 12.5, 82.0, COL["frame"], sw=0.2)

    # --- Preset-Spalte (wie Sofonisba)
    p.frame(colPresets, 12.0, 127.0, presetFrameWidthMM)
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
    els = []

    def circ(x, y, d, fill, stroke="#111", sw=0.25):
        els.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{d/2:.3f}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')

    def jack(x, y):
        circ(x, y, 8.0, "#c9c9c9")
        circ(x, y, 3.6, "#1a1a1a")

    def btn(x, y):
        circ(x, y, 4.9, "#b8b8b8")

    def trim(x, y):
        circ(x, y, 6.2, "#3a3a3e")

    def knob(x, y, d=9.6):
        circ(x, y, d, "#232326")

    def rect(x, y, w, h, fill):
        els.append(f'<rect x="{x:.3f}" y="{y:.3f}" width="{w:.3f}" height="{h:.3f}" rx="0.7" fill="{fill}"/>')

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
    knob(colAOutputs, SELECT_KNOB_Y, 14.0)
    rect(colAOutputs - 4.0, ACTIVATE_Y - 4.0, 8.0, 8.0, "#5ad66e")
    x = xStart
    sx = x - 10.0
    rect(sx - 4, 42 - 25, 8, 50, "#28282c")
    rect(sx - 4, 98 - 25, 8, 50, "#28282c")
    for k, y in enumerate((20, 28, 36, 44, 52, 60, 68, 76)):
        btn(x + 2, y)
        if k != 3:
            btn(x + 10, y)
    btn(x + 10, 88)
    trim(x + 2, 88)
    rect(x + 1.5, 95.5, 9, 9, "#28282c")
    knob(x + 6, 115)
    for dx in (0, 12, 24):
        btn(btnX0 + dx, 6)
    for y in (20, 28, 36, 44):
        btn(colPresets, y)
    for k in range(12):
        btn(colPresets, 55 + 6 * k)
    for scx in (5.08, W - 10.16):
        for scy in (0.0, 128.5 - 5.08):
            circ(scx + 2.54, scy + 2.54, 4.6, "#bdbdbd")
    return '<g id="Vorschau-Bauteile">' + "\n".join(els) + '</g>'


def main():
    ap = argparse.ArgumentParser(description="Panel-SVG fuer Lucia erzeugen")
    ap.add_argument("--font", default="res/fonts/Nunito-Bold.ttf",
                    help="TTF fuer die Beschriftung (Standard: res/fonts/Nunito-Bold.ttf)")
    ap.add_argument("--out", default="res/Lucia.svg")
    ap.add_argument("--keep-text", action="store_true",
                    help="Text nicht in Pfade umwandeln (zum Nacharbeiten in Inkscape)")
    ap.add_argument("--preview", action="store_true",
                    help="zusaetzlich <out>_preview.svg mit angedeuteten Bauteilen")
    a = ap.parse_args()

    if not a.keep_text and not os.path.exists(a.font):
        sys.exit(f"Schrift nicht gefunden: {a.font}")

    te = TextEngine(a.font, a.keep_text)
    panel = build(te)
    os.makedirs(os.path.dirname(a.out) or ".", exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write(panel.svg())
    print(f"geschrieben: {a.out}  ({W:.2f} x {H} mm, {HP} HP)")

    if a.preview:
        pv = os.path.splitext(a.out)[0] + "_preview.svg"
        with open(pv, "w", encoding="utf-8") as f:
            f.write(panel.svg(preview_layer()))
        print(f"geschrieben: {pv}")


if __name__ == "__main__":
    main()
