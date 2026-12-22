#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Bianca (struct Marf248CvExpander, 12 HP).

Erzeugt res/Bianca.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsfelder und alle Beschriftungen. Buchsen,
Regler und LINK-Licht zeichnet weiterhin der C++-Code darueber.

Stil, Farben, Schriftgroessen und Hilfsklassen sind 1:1 aus
make_panel_sofonisba.py uebernommen, damit alle Panels gleich aussehen.

Alle Positionen muessen mit Marf248CvExpanderWidget (SofonisbaCvExpander.cpp)
uebereinstimmen: COL_TIME/COL_CENTER/COL_CURVE, die Reihen ROW_* und
LINK_X/LINK_Y. Aendert sich dort eine Position, muss sie hier mitgezogen werden.

Aufbau (wie Sofonisba: Ueberschrift ueber dem Rahmen, kurze Beschriftung darin):
    TIME | CURVE        CV, Attenuverter, Offset bzw. Bias
    RATCHET WARP        CV, Attenuverter, Blend
    GATE A | GATE B     dunkle Ausgangsfelder mit Section-Band

Aufruf:
    python3 make_panel_bianca.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_bianca.py --preview      # zusaetzlich Vorschau mit Bauteilen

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
FS_BRAND = 2.1    # Pluginname (wie panel_common.py)

# ---------------------------------------------------------------------------
# Geometrie, 1:1 aus Marf248CvExpanderWidget
# ---------------------------------------------------------------------------
HP = 12
W = HP * 5.08
H = 128.5

COL_CENTER = W / 2.0
COL_TIME = COL_CENTER - 15.0
COL_CURVE = COL_CENTER + 15.0
FRAME_HALF = 11.0          # Spaltenrahmen 22 mm breit

ROW_CV, ROW_ATTEN, ROW_OFFSET = 23.0, 40.5, 58.0   # TIME/CURVE
ROW_WARP = 85.0                                    # RATCHET WARP
ROW_GATE = 110.0                                   # GATE A/B

LINK_X = COL_CENTER - 3.0
LINK_Y = 10.0

LABEL_DY = 5.5            # Beschriftung unter Buchse/Trimpot
LABEL_DY_KNOB = 6.6       # Reihen mit RoundBlackKnob (groesserer Durchmesser)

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

    # --- Kopfzeile: Modulname, darunter Pluginname (12 HP: kein Platz fuer
    # Pluginname links / Untertitel rechts wie bei Sofonisba), LINK
    p.text(W / 2.0, 3.5, "BIANCA", FS_TITLE, COL["ink"])
    p.text(W / 2.0, 7.0, "reminiscence of the unattained", FS_BRAND, COL["ink_soft"])
    p.text(LINK_X + 1.8, LINK_Y, "LINK", FS_SMALL, COL["ink"], anchor="start")

    # --- TIME / CURVE: zwei Spalten mit Ueberschrift ueber dem Rahmen
    top = 12.0
    bottom = ROW_OFFSET + LABEL_DY_KNOB + 3.4
    for x, head, labels in (
        (COL_TIME, "TIME", ("CV", "ATTEN", "OFFSET")),
        (COL_CURVE, "CURVE", ("CV", "ATTEN", "BIAS")),
    ):
        frame_box(p, x - FRAME_HALF, x + FRAME_HALF, top, bottom)
        p.text(x, 10.0, head, FS_HEAD, COL["stage"])
        for y, s, dy in zip((ROW_CV, ROW_ATTEN, ROW_OFFSET), labels,
                            (LABEL_DY, LABEL_DY, LABEL_DY_KNOB)):
            p.text(x, y + dy, s, FS_LABEL, COL["stage"], valign="top")

    # --- RATCHET WARP: ein Feld ueber beide Spalten
    wy0 = bottom + 5.5
    wy1 = ROW_WARP + LABEL_DY_KNOB + 3.4
    frame_box(p, COL_TIME - FRAME_HALF, COL_CURVE + FRAME_HALF, wy0, wy1)
    p.text(COL_CENTER, wy0 - 2.0, "RATCHET WARP", FS_HEAD, COL["stage"])
    for x, s in ((COL_TIME, "CV"), (COL_CENTER, "ATTEN"), (COL_CURVE, "BLEND")):
        p.text(x, ROW_WARP + LABEL_DY_KNOB, s, FS_LABEL, COL["stage"], valign="top")

    # --- GATE A / GATE B: dunkle Ausgangsfelder mit Section-Band
    gy0 = ROW_GATE - 8.0
    gy1 = ROW_GATE + 8.6
    for x, s, band in ((COL_TIME, "GATE A", COL["sec_a"]), (COL_CURVE, "GATE B", COL["sec_b"])):
        frame_box(p, x - FRAME_HALF, x + FRAME_HALF, gy0, gy1, fill=COL["plate"], band=band)
        p.text(x, ROW_GATE + LABEL_DY, s, FS_LABEL, COL["plate_ink"], valign="top")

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

    def trim(x, y):
        circ(x, y, 6.2, "#3a3a3e")

    def knob(x, y):
        circ(x, y, 10.0, "#232326")

    for x in (COL_TIME, COL_CURVE):
        jack(x, ROW_CV)
        trim(x, ROW_ATTEN)
    trim(COL_TIME, ROW_OFFSET)
    knob(COL_CURVE, ROW_OFFSET)
    jack(COL_TIME, ROW_WARP)
    trim(COL_CENTER, ROW_WARP)
    knob(COL_CURVE, ROW_WARP)
    jack(COL_TIME, ROW_GATE)
    jack(COL_CURVE, ROW_GATE)
    circ(LINK_X, LINK_Y, 2.0, "#3c9a3c", sw=0.15)
    for sx in (5.08, W - 10.16):
        for sy in (0.0, 128.5 - 5.08):
            circ(sx + 2.54, sy + 2.54, 4.6, "#bdbdbd")
    return '<g id="Vorschau-Bauteile">' + "\n".join(els) + '</g>'


def main():
    ap = argparse.ArgumentParser(description="Panel-SVG fuer Bianca erzeugen")
    ap.add_argument("--font", default="res/fonts/Nunito-Bold.ttf",
                    help="TTF fuer die Beschriftung (Standard: res/fonts/Nunito-Bold.ttf)")
    ap.add_argument("--out", default="res/Bianca.svg")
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
