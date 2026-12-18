#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Amilcare (struct Marf248TriggerExpander, 42 HP).

Erzeugt res/Amilcare.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsplatten, Trennlinien und alle Beschriftungen.
Buchsen und LINK-Licht zeichnet weiterhin der C++-Code darueber.

Stil, Farben, Schriftgroessen und Hilfsklassen sind 1:1 aus
make_panel_sofonisba.py uebernommen, damit alle Panels gleich aussehen.

Alle Positionen muessen mit Marf248TriggerExpanderWidget
(SofonisbaTriggerExpander.cpp) uebereinstimmen: COL_X, ROW_Y, LINK_X/LINK_Y.
Aendert sich dort eine Position, muss sie hier mitgezogen werden.

Raster: 7 Spalten (A-G) im 27-mm-Abstand, symmetrisch um die Panelmitte,
7 Reihen ab y = 20 mm im 15-mm-Abstand; die Ausgangsreihen 3 und 4 haben
16,5 mm Abstand, damit ueber den Buchsen Platz fuer das Section-Band der
dunklen Platten bleibt.

Aufruf:
    python3 make_panel_amilcare.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_amilcare.py --preview      # zusaetzlich Vorschau mit Bauteilen

Benoetigt: python3-fonttools (sudo apt install python3-fonttools
oder pip install fonttools).
"""

import argparse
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
    "stage":     "#0f6a63",   # Stage-Modifier (pro Stage wirkend)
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
FS_TINY = 1.9

# ---------------------------------------------------------------------------
# Geometrie, 1:1 aus Marf248TriggerExpanderWidget
# ---------------------------------------------------------------------------
HP = 42
W = HP * 5.08
H = 128.5

COL_PITCH = 27.0
COL_X = [W / 2.0 + (i - 3) * COL_PITCH for i in range(7)]   # Spalten A-G
ROW_Y = [20.0, 35.0, 51.5, 68.0, 83.0, 98.0, 113.0]          # Reihen 1-7

LINK_X = W / 2.0 - 3.0    # LINK-Licht unter dem Modulnamen
LINK_Y = 10.0

LABEL_DY = 5.5            # Beschriftung: Oberkante 5,5 mm unter Buchsenmitte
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
# Text -> Pfad (fontTools), unveraendert aus make_panel_sofonisba.py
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
# Panel-Aufbau, Hilfsklasse unveraendert aus make_panel_sofonisba.py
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


def frame_box(p, x0, x1, y0, y1, fill=None, band=None):
    """Rahmen von x0 bis x1, y0 bis y1, optional mit Kopfband (Section-Farbe)."""
    p.rect("Felder", x0, y0, x1 - x0, y1 - y0, fill or COL["frame_fill"],
           COL["frame"], r=FRAME_RADIUS)
    if band:
        p.rect("Felder", x0 + 0.6, y0 + 0.6, x1 - x0 - 1.2, 1.1, band, r=0.4)


def plate_box(p, x0, x1, y0, y1, band=None):
    """Dunkle Ausgangsplatte innerhalb eines Rahmens, optional mit Kopfband."""
    p.rect("Felder", x0, y0, x1 - x0, y1 - y0, COL["plate"], r=0.8)
    if band:
        p.rect("Felder", x0 + 0.6, y0 + 0.6, x1 - x0 - 1.2, 1.1, band, r=0.4)


def build(te):
    p = Panel(te)
    for layer in ("Hintergrund", "Felder", "Linien", "Beschriftung"):
        p.add(layer, None)

    # --- Hintergrund
    p.rect("Hintergrund", 0, 0, W, H, COL["bg"])

    # --- Kopfzeile wie Sofonisba: Modulname, Pluginname, Untertitel, LINK
    p.text(W / 2.0, 3.5, "AMILCARE", FS_TITLE, COL["ink"])
    p.text(13.0, 6.3, "reminiscence of the unattained", FS_TINY, COL["ink_soft"], anchor="start")
    p.text(W - 13.0, 6.3, "trigger & modifier expander", FS_TINY, COL["ink_soft"], anchor="end")
    p.text(LINK_X + 1.8, LINK_Y, "LINK", FS_SMALL, COL["ink"], anchor="start")

    top = 12.0
    bottom = ry(7) + LABEL_DY + 4.0          # unter der Beschriftung der Reihe 7
    sep = lambda r: ry(r) + SEP_DY            # Trennlinie unter Reihe r
    out_top = lambda r: ry(r) - 7.6           # Ausgangsfeld: Band + Luft ueber der Buchse
    out_bottom = lambda r: ry(r) + 7.8        # Ausgangsfeld: knapp unter der Beschriftung

    # --- Hauptfeld Spalte A-E
    xa0, xa1 = cx("A") - CELL_HALF, cx("E") + CELL_HALF
    frame_box(p, xa0, xa1, top, bottom)
    # Trennlinien zwischen den Funktionsgruppen:
    # 1 System/Run | 2 Scale/Key | 3 Zyklus-Ausgaenge + 4 Strobe/Recall | 5-7 Stage-Modifier
    # (zwischen Reihe 2 und 3 trennen die Ausgangsplatten selbst)
    for r in (1, 4):
        p.line("Linien", xa0 + 1.0, sep(r), xa1 - 1.0, sep(r), COL["frame"])
    # Platten fuer SOC/EOC in Reihe 3: Section A (Spalte A-B), Section B (Spalte C-D)
    py0, py1 = out_top(3), out_bottom(3)
    plate_box(p, xa0 + 0.8, cx("B") + 13.0, py0, py1, band=COL["sec_a"])
    plate_box(p, cx("C") - 13.0, cx("D") + 13.0, py0, py1, band=COL["sec_b"])

    # --- Spalte F: Stage Address (Reihe 1-4) und Ratchet (Reihe 5-7)
    xf0, xf1 = cx("F") - CELL_HALF, cx("F") + CELL_HALF
    frame_box(p, xf0, xf1, top, bottom)
    p.line("Linien", xf0 + 1.0, sep(4), xf1 - 1.0, sep(4), COL["frame"])

    # --- Spalte G: End of Stage A/B als dunkle Ausgangsfelder mit Section-Band
    xg0, xg1 = cx("G") - CELL_HALF, cx("G") + CELL_HALF
    frame_box(p, xg0, xg1, out_top(3), out_bottom(3), fill=COL["plate"], band=COL["sec_a"])
    frame_box(p, xg0, xg1, out_top(4), out_bottom(4), fill=COL["plate"], band=COL["sec_b"])

    # --- Beschriftungen unter den Buchsen
    for row, col, s, color, _out in JACKS:
        p.text(cx(col), ry(row) + LABEL_DY, s, FS_LABEL, COL[color], valign="top")

    return p


# ---------------------------------------------------------------------------
# Vorschau: Bauteile grob angedeutet (nur zum Pruefen, nie fuer Rack)
# ---------------------------------------------------------------------------
def preview_layer():
    els = []

    def circ(x, y, d, fill, stroke="#111", sw=0.25):
        els.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{d/2:.3f}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')

    for row, col, _s, _c, _o in JACKS:
        circ(cx(col), ry(row), 8.0, "#c9c9c9")
        circ(cx(col), ry(row), 3.6, "#1a1a1a")
    circ(LINK_X, LINK_Y, 2.0, "#3c9a3c", sw=0.15)
    # Schrauben (Rack-Standardposition)
    for sx in (5.08, W - 10.16):
        for sy in (0.0, 128.5 - 5.08):
            circ(sx + 2.54, sy + 2.54, 4.6, "#bdbdbd")
    return '<g id="Vorschau-Bauteile">' + "\n".join(els) + '</g>'


def main():
    ap = argparse.ArgumentParser(description="Panel-SVG fuer Amilcare erzeugen")
    ap.add_argument("--font", default="res/fonts/Nunito-Bold.ttf",
                    help="TTF fuer die Beschriftung (Standard: res/fonts/Nunito-Bold.ttf)")
    ap.add_argument("--out", default="res/Amilcare.svg")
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
