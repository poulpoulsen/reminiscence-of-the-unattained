# -*- coding: utf-8 -*-
"""
Gemeinsamer Teil aller Panel-Generatoren (make_panel_*.py).

Hier stehen Farbpalette, Schriftgroessen, Text->Pfad-Umwandlung (fontTools),
die Panel-Hilfsklasse mit Rahmen/Platten, Vorschau-Bauteile und der
gemeinsame Kommandozeilen-Ablauf. Die Modulskripte enthalten nur noch
Geometrie und Beschriftung ihres Moduls.

Aendert sich hier eine Farbe oder Schriftgroesse, aendern sich ALLE Panels
beim naechsten Erzeugen - danach alle Skripte neu laufen lassen.

Benoetigt: python3-fonttools (sudo apt install python3-fonttools
oder pip install fonttools).
"""

import argparse
import os
import sys

# ---------------------------------------------------------------------------
# Farben
# ---------------------------------------------------------------------------
COL = {
    "bg":        "#e4e1d8",   # Grundflaeche, warmes Silber
    "frame_fill": "#ece9e2",  # Innenflaeche der Rahmen
    "frame":     "#6b6b73",   # Rahmenlinie
    "ink":       "#26262a",   # Standard-Schrift
    "ink_soft":  "#5c5a55",   # Nebenschrift (Pluginname, Untertitel)
    "sec_a":     "#1d5c86",   # Section A
    "sec_b":     "#a3402a",   # Section B
    "stage":     "#0f6a63",   # Stage-Modifier / Teal
    "legend":    "#d5e3df",   # Legenden-Hintergrund
    "plate":     "#2d2d31",   # dunkle Ausgangsplatte
    "plate_ink": "#f0ede4",   # Schrift auf der Ausgangsplatte
    "plate_a":   "#78aff0",   # Section A aufgehellt, Schrift auf der Platte (ODD)
    "plate_b":   "#f5aa5a",   # Section B aufgehellt, Schrift auf der Platte (EVEN)
}

FRAME_STROKE = 0.3   # mm
FRAME_RADIUS = 1.0   # mm

# Schriftgroessen (Em-Hoehe in mm)
FS_TITLE = 4.4    # Modulname
FS_HEAD = 2.5     # SECTION A/B, Gruppenkoepfe
FS_LABEL = 2.2    # Buchsen-/Reglerbeschriftung
FS_SMALL = 1.7
FS_TINY = 1.9     # Pluginname/Untertitel nebeneinander (breite Module)
FS_CTRL = 2.0     # Bedienspalten Sofonisba, LINK
FS_BRAND = 2.1    # Pluginname/Untertitel untereinander (schmale Module)

PLUGIN_NAME = "reminiscence of the unattained"

HP_MM = 5.08
PANEL_H = 128.5
LABEL_DY = 5.5    # Buchsenbeschriftung: Oberkante 5,5 mm unter Buchsenmitte


def panel_width(hp):
    return hp * HP_MM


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
    LAYERS = ("Hintergrund", "Felder", "Linien", "Beschriftung")

    def __init__(self, te, width, height=PANEL_H):
        self.te = te
        self.W = width
        self.H = height
        self.layers = {}
        self.order = []
        for layer in self.LAYERS:
            self.add(layer, None)
        self.rect("Hintergrund", 0, 0, width, height, COL["bg"])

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

    def label(self, x, jack_y, s, color, size=FS_LABEL):
        """Beschriftung unter einer Buchse/einem Regler (Oberkante jack_y + LABEL_DY)."""
        self.text(x, jack_y + LABEL_DY, s, size, color, valign="top")

    def frame(self, cx, top, bottom, width, fill=None, band=None):
        """Rahmen um eine Spalte (Mitte cx), optional mit farbigem Kopfband."""
        self.frame_box(cx - width / 2.0, cx + width / 2.0, top, bottom, fill, band)

    def frame_box(self, x0, x1, y0, y1, fill=None, band=None):
        """Rahmen von x0 bis x1, y0 bis y1, optional mit Kopfband (Section-Farbe)."""
        self.rect("Felder", x0, y0, x1 - x0, y1 - y0, fill or COL["frame_fill"],
                  COL["frame"], r=FRAME_RADIUS)
        if band:
            self.rect("Felder", x0 + 0.6, y0 + 0.6, x1 - x0 - 1.2, 1.1, band, r=0.4)

    def plate_box(self, x0, x1, y0, y1, band=None):
        """Dunkle Ausgangsplatte innerhalb eines Rahmens, optional mit Kopfband."""
        self.rect("Felder", x0, y0, x1 - x0, y1 - y0, COL["plate"], r=0.8)
        if band:
            self.rect("Felder", x0 + 0.6, y0 + 0.6, x1 - x0 - 1.2, 1.1, band, r=0.4)

    def legend_box(self, x0, x1, y0, y1):
        """Teal-Feld wie die Stage-Legende (Stage-Struktur, gilt fuer beide Sections)."""
        self.rect("Felder", x0, y0, x1 - x0, y1 - y0, COL["legend"], COL["stage"], sw=0.5, r=1.0)

    def svg(self, extra_layers=""):
        out = [f'<?xml version="1.0" encoding="UTF-8"?>',
               f'<svg xmlns="http://www.w3.org/2000/svg" '
               f'xmlns:inkscape="http://www.inkscape.org/namespaces/inkscape" '
               f'width="{self.W:.2f}mm" height="{self.H}mm" viewBox="0 0 {self.W:.2f} {self.H}">']
        for name in self.order:
            out.append(f'<g id="{name}" inkscape:groupmode="layer" inkscape:label="{name}">')
            out.extend(self.layers[name])
            out.append('</g>')
        out.append(extra_layers)
        out.append('</svg>')
        return "\n".join(out)


# ---------------------------------------------------------------------------
# Vorschau: Bauteile grob angedeutet (nur zum Pruefen, nie fuer Rack)
# ---------------------------------------------------------------------------
class Preview:
    def __init__(self):
        self.els = []

    def circ(self, x, y, d, fill, stroke="#111", sw=0.25):
        self.els.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{d/2:.3f}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')

    def rect(self, x, y, w, h, fill, r=0.7):
        self.els.append(f'<rect x="{x:.3f}" y="{y:.3f}" width="{w:.3f}" height="{h:.3f}" rx="{r}" fill="{fill}"/>')

    def jack(self, x, y):
        self.circ(x, y, 8.0, "#c9c9c9")
        self.circ(x, y, 3.6, "#1a1a1a")

    def btn(self, x, y):
        self.circ(x, y, 4.9, "#b8b8b8")

    def trim(self, x, y):
        self.circ(x, y, 6.2, "#3a3a3e")

    def knob(self, x, y, d=9.6):
        self.circ(x, y, d, "#232326")

    def light(self, x, y, color="#3c9a3c"):
        self.circ(x, y, 2.0, color, sw=0.15)

    def screws(self, width, d=4.6):
        """Befestigungsschrauben an der Rack-Standardposition."""
        for sx in (HP_MM, width - 2 * HP_MM):
            for sy in (0.0, PANEL_H - HP_MM):
                self.circ(sx + HP_MM / 2, sy + HP_MM / 2, d, "#bdbdbd")

    def layer(self):
        return '<g id="Vorschau-Bauteile">' + "\n".join(self.els) + '</g>'


# ---------------------------------------------------------------------------
# Gemeinsamer Ablauf der Modulskripte
# ---------------------------------------------------------------------------
def run(name, default_out, build, preview=None):
    """build(te) -> Panel, preview() -> SVG-Gruppe (optional)."""
    ap = argparse.ArgumentParser(description=f"Panel-SVG fuer {name} erzeugen")
    ap.add_argument("--font", default="res/fonts/Nunito-Bold.ttf",
                    help="TTF fuer die Beschriftung (Standard: res/fonts/Nunito-Bold.ttf)")
    ap.add_argument("--out", default=default_out)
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
    hp = round(panel.W / HP_MM)
    print(f"geschrieben: {a.out}  ({panel.W:.2f} x {panel.H} mm, {hp} HP)")

    if a.preview and preview:
        pv = os.path.splitext(a.out)[0] + "_preview.svg"
        with open(pv, "w", encoding="utf-8") as f:
            f.write(panel.svg(preview()))
        print(f"geschrieben: {pv}")
