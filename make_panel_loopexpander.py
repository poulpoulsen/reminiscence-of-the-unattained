#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Ritornello (struct Marf248LoopExpander, 12 HP).

Erzeugt res/SofonisbaLoopExpander.svg als Hintergrund-Panel fuer VCV Rack:
Grundflaeche, Rahmen, Ausgangsplatten, Konfigurationsfeld und alle
Beschriftungen. Buchsen, LINK-Licht und die beiden Ziffernanzeigen zeichnet
weiterhin der C++-Code darueber.

Gleicher Stil wie make_panel_sofonisba.py / make_panel_amilcare.py (gleiche
Farbpalette, Schriftgroessen, Ebenen, Text als Pfade). Alle Positionen
stehen identisch in Marf248LoopExpanderWidget (SofonisbaLoopExpander.cpp).
Aendert sich dort eine Position, muss sie hier mitgezogen werden.

Text wird direkt beim Erzeugen in Pfade umgewandelt (fontTools), die Datei
ist damit sofort Rack-tauglich. Mit --keep-text bleibt echter Text stehen
(zum Nacharbeiten in Inkscape; dann vor dem Einsatz "Pfad > Objekt in Pfad").

Aufruf:
    python3 make_panel_loopexpander.py --font res/fonts/Nunito-Bold.ttf
    python3 make_panel_loopexpander.py --preview   # zusaetzlich Vorschau mit Bauteilen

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
    "stage":     "#0f6a63",   # Stage-/Legenden-Teal
    "legend":    "#d5e3df",   # Legenden-Hintergrund
    "plate":     "#2d2d31",   # dunkle Ausgangsplatte
    "plate_ink": "#f0ede4",   # Schrift auf der Ausgangsplatte
}

FRAME_STROKE = 0.3   # mm
FRAME_RADIUS = 1.0   # mm

# Schriftgroessen (Em-Hoehe in mm, wie Sofonisba)
FS_TITLE = 4.4
FS_HEAD = 2.5
FS_LABEL = 2.2
FS_SMALL = 1.7
FS_TINY = 1.9
FS_CTRL = 2.0

# ---------------------------------------------------------------------------
# Geometrie, identisch in Marf248LoopExpanderWidget
# ---------------------------------------------------------------------------
HP = 12
W = HP * 5.08          # 60,96 mm
H = 128.5

CX = W / 2.0
COL_A = CX - 13.5      # 27-mm-Pitch wie Amilcare
COL_B = CX + 13.5

# Kopfzeile
Y_TITLE = 3.5
Y_PLUGIN = 6.9
Y_SUBTITLE = 9.1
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

LABEL_DY = 5.5              # Beschriftung unter der Buchse (Oberkante), wie Sofonisba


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
# Panel-Aufbau (Hilfsklasse unveraendert aus make_panel_sofonisba.py)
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

    # --- Kopfzeile: Modulname, Pluginname, Untertitel, LINK.
    # Bei 12 HP passen Pluginname und Untertitel nicht nebeneinander wie bei
    # Sofonisba/Amilcare, daher untereinander und zentriert.
    p.text(CX, Y_TITLE, "RITORNELLO", FS_TITLE, COL["ink"])
    p.text(CX, Y_PLUGIN, "reminiscence of the unattained", FS_TINY, COL["ink_soft"])
    p.text(CX, Y_SUBTITLE, "loop expander for sofonisba / lucia", FS_TINY, COL["ink_soft"])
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
    p.rect("Felder", CFG_LEFT, CFG_TOP, CFG_RIGHT - CFG_LEFT, CFG_BOTTOM - CFG_TOP,
           COL["legend"], COL["stage"], sw=0.5, r=1.0)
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
    els = []

    def circ(x, y, d, fill, stroke="#111", sw=0.25):
        els.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{d/2:.3f}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')

    def jack(x, y):
        circ(x, y, 8.0, "#c9c9c9")
        circ(x, y, 3.6, "#1a1a1a")

    def screw(x, y):
        circ(x, y, 4.0, "#bdbdbd")

    # Schrauben (C++: RACK_GRID_WIDTH-Raster)
    for x in (5.08 + 2.54, W - 2 * 5.08 + 2.54):
        for y in (2.54, H - 2.54):
            screw(x, y)
    circ(LINK_LIGHT_X, Y_LINK, 2.0, "#2a6a2a")
    for col in (COL_A, COL_B):
        els.append(f'<rect x="{col - DISP_W/2:.3f}" y="{Y_DISP - DISP_H/2:.3f}" '
                   f'width="{DISP_W:.3f}" height="{DISP_H:.3f}" rx="0.5" fill="#28282c"/>')
        for y in (Y_REST, Y_EXIT, Y_DONE):
            jack(col, y)
    jack(COL_A, Y_BEGIN_END)
    jack(COL_B, Y_BEGIN_END)
    jack(CX, Y_COUNT)
    return '<g id="Vorschau-Bauteile">' + "\n".join(els) + '</g>'


def main():
    ap = argparse.ArgumentParser(description="Panel-SVG fuer Ritornello erzeugen")
    ap.add_argument("--font", default="res/fonts/Nunito-Bold.ttf",
                    help="TTF fuer die Beschriftung (Standard: res/fonts/Nunito-Bold.ttf)")
    ap.add_argument("--out", default="res/SofonisbaLoopExpander.svg")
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
