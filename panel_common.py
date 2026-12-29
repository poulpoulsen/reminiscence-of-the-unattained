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
import glob
import math
import os
import re
import sys
import xml.etree.ElementTree as ET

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
FS_TINY = 1.9     # kleine Beschriftung (Europa, rechter Streifen)
FS_CTRL = 2.0     # Bedienspalten Sofonisba, LINK
FS_BRAND = 2.1    # Pluginname/Untertitel (alle Module ausser den sehr breiten)
FS_BRAND_WIDE = 2.5  # Pluginname/Untertitel bei Sofonisba, Lucia, Scacchi (sehr breite Module)

PLUGIN_NAME = "reminiscence of the unattained"

HP_MM = 5.08
PX_MM = 25.4 / 75.0  # ein Rack-Pixel in mm (SVG_DPI = 75)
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

    def bbox(self, x, y, text, size, anchor="middle", valign="middle", rotate=0.0):
        """Umgebendes Rechteck (x0, y0, x1, y1) in mm, Hoehe = Versalhoehe."""
        w = self.width(text, size)
        h = (self.cap / self.upem * size) if not self.keep_text else size * 0.7
        x0 = x + {"start": 0.0, "middle": -w / 2.0, "end": -w}[anchor]
        y0 = y - h / 2.0 if valign == "middle" else y
        a = math.radians(rotate)
        pts = [(x + (px - x) * math.cos(a) - (py - y) * math.sin(a),
                y + (px - x) * math.sin(a) + (py - y) * math.cos(a))
               for px in (x0, x0 + w) for py in (y0, y0 + h)]
        return (min(q[0] for q in pts), min(q[1] for q in pts),
                max(q[0] for q in pts), max(q[1] for q in pts))

    def render_nvg(self, x, y, text, px, color):
        """Text wie nvgText() mit ALIGN_CENTER|ALIGN_MIDDLE, Groesse in Rack-Pixeln.
        NanoVG skaliert auf Ober- plus Unterlaenge, nicht auf die Em-Hoehe."""
        if self.keep_text:
            return self.render(x, y, text, px * PX_MM * 0.73, color)
        asc, desc = self.font["hhea"].ascent, self.font["hhea"].descent
        size = px * PX_MM * self.upem / (asc - desc)
        baseline = y + px * PX_MM * (asc + desc) / (asc - desc) / 2.0
        return self.render(x, baseline - self.cap / self.upem * size, text, size, color, valign="top")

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
        self.text_boxes = []    # (Name, x0, y0, x1, y1), fuer die Pruefung
        self.frame_boxes = []   # (x0, y0, x1, y1), fuer die Pruefung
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
        if s.strip():
            self.text_boxes.append((s,) + self.te.bbox(x, y, s, size, **kw))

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
        self.frame_boxes.append((x0, y0, x1, y1))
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
# Original-Bauteile aus der Rack-Installation (res/ComponentLibrary)
# ---------------------------------------------------------------------------
SVG_NS = "http://www.w3.org/2000/svg"
XLINK_NS = "http://www.w3.org/1999/xlink"
ET.register_namespace("", SVG_NS)
ET.register_namespace("xlink", XLINK_NS)


def find_component_dir(rack=None):
    """Ordner res/ComponentLibrary suchen. rack = Rack-Programmordner (--rack),
    sonst die Umgebungsvariable RACK_APP_DIR, sonst uebliche Orte."""
    rack = rack or os.environ.get("RACK_APP_DIR")
    if rack:
        rack = os.path.expanduser(rack)
        for d in (rack, os.path.join(rack, "res", "ComponentLibrary")):
            if os.path.exists(os.path.join(d, "PJ301M.svg")):
                return d
        sys.exit(f"Keine Rack-Bauteile gefunden unter: {rack}\n"
                 "(erwartet wird der Rack-Programmordner mit res/ComponentLibrary)")
    home = os.path.expanduser("~")
    for base in (home, home + "/*", home + "/*/*", "/opt", "/opt/*", "/usr/share", "/usr/local/share"):
        hits = sorted(glob.glob(os.path.join(base, "[Rr]ack*", "res", "ComponentLibrary", "PJ301M.svg")))
        if hits:
            return os.path.dirname(hits[-1])
    return None


class ComponentLib:
    """Laedt Bauteil-SVGs; Groesse wie in Rack (75 dpi)."""
    UNIT_MM = {"": PX_MM, "px": PX_MM, "mm": 1.0, "cm": 10.0, "in": 25.4, "pt": 25.4 / 72.0}

    def __init__(self, path):
        self.path = path
        self.cache = {}   # Name -> (Breite mm, Hoehe mm, Definition) oder None

    def _length(self, s):
        m = re.match(r"^\s*([0-9.]+)\s*([a-z]*)\s*$", s or "")
        return float(m.group(1)) * self.UNIT_MM[m.group(2)] if m and m.group(2) in self.UNIT_MM else None

    def get(self, name):
        if name not in self.cache:
            self.cache[name] = self._load(name)
        return self.cache[name]

    def _load(self, name):
        fn = os.path.join(self.path or "", name + ".svg")
        if not self.path or not os.path.exists(fn):
            return None
        root = ET.parse(fn).getroot()
        vb = [float(v) for v in re.split(r"[\s,]+", root.get("viewBox", "").strip()) if v]
        w, h = self._length(root.get("width")), self._length(root.get("height"))
        if len(vb) != 4:
            if not w or not h:
                return None
            vb = [0.0, 0.0, w / PX_MM, h / PX_MM]
        w, h = w or vb[2] * PX_MM, h or vb[3] * PX_MM

        # Kennungen je Bauteil eindeutig machen, sonst vermischen sich Verlaeufe
        pre = "cl_" + name + "_"
        for el in root.iter():
            for k, v in list(el.attrib.items()):
                if k == "id":
                    el.set(k, pre + v)
                elif k == "class":
                    el.set(k, " ".join(pre + c for c in v.split()))
                elif k in ("href", "{%s}href" % XLINK_NS) and v.startswith("#"):
                    el.set(k, "#" + pre + v[1:])
                elif "url(" in v:
                    el.set(k, re.sub(r"url\(\s*['\"]?#([^)'\"]+)['\"]?\s*\)", r"url(#" + pre + r"\1)", v))
            if el.tag == "{%s}style" % SVG_NS and el.text:
                el.text = re.sub(r"\.([A-Za-z_][\w-]*)(?=[^{}]*\{)", r"." + pre + r"\1", el.text)
                el.text = re.sub(r"url\(\s*#", "url(#" + pre, el.text)
        inner = "".join(ET.tostring(c, encoding="unicode") for c in root
                        if isinstance(c.tag, str) and c.tag.startswith("{%s}" % SVG_NS)
                        and not c.tag.endswith("}metadata"))
        d = (f'<g id="cl_{name}" transform="scale({w / vb[2]:.6f} {h / vb[3]:.6f}) '
             f'translate({-vb[0]:.4f} {-vb[1]:.4f})">{inner}</g>')
        return w, h, d

    def defs(self):
        return "<defs>" + "".join(c[2] for c in self.cache.values() if c) + "</defs>"


# ---------------------------------------------------------------------------
# Vorschau: Bauteile ueber dem Panel (nur zum Pruefen, nie fuer Rack)
# ---------------------------------------------------------------------------
class Preview:
    """Mit Rack-Bauteilen (siehe find_component_dir) in Originalgrafik und
    -groesse, ohne sie als Platzhalter. Selbst gezeichnete Widgets werden
    mit select/activate/toggle nachgebildet."""

    te = None       # setzt run(): Schrift fuer nachgebildete Widgets
    lib = None      # setzt run(): ComponentLib
    last = None     # zuletzt erzeugte Vorschau, fuer die Pruefung

    KNOB_CLASS = {8.0: "RoundSmallBlackKnob", 10.0: "RoundBlackKnob"}

    def __init__(self):
        self.els = []
        self.parts = []   # (Art, Form, cx, cy, w, h), fuer die Pruefung
        Preview.last = self

    # --- Grundformen
    def _part(self, kind, shape, cx, cy, w, h):
        self.parts.append((kind, shape, cx, cy, w, h))

    def _circ(self, x, y, d, fill, stroke="#111", sw=0.25):
        self.els.append(f'<circle cx="{x:.3f}" cy="{y:.3f}" r="{d/2:.3f}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')

    def _box(self, x, y, w, h, fill, r=0.7, stroke=None):
        st = f' stroke="{stroke}" stroke-width="{PX_MM:.3f}"' if stroke else ""
        self.els.append(f'<rect x="{x:.3f}" y="{y:.3f}" width="{w:.3f}" height="{h:.3f}" rx="{r}" fill="{fill}"{st}/>')

    def circ(self, x, y, d, fill, stroke="#111", sw=0.25):
        self._circ(x, y, d, fill, stroke, sw)
        self._part("Kreis", "o", x, y, d, d)

    def rect(self, x, y, w, h, fill, r=0.7):
        self._box(x, y, w, h, fill, r)
        if re.match(r"^#[0-9a-fA-F]{8}$", fill):
            return   # halbtransparent = Markierung ueber dem Panel, kein Bauteil
        self._part("Feld", "r", x + w / 2, y + h / 2, w, h)

    # --- Rack-Bauteile
    def comp(self, kind, name, x, y, angle=None, bg=None, shadow=False, shape="o"):
        """Bauteil-SVG mittig auf (x, y). False, wenn die Datei fehlt.
        angle (Grad) dreht nur name, nicht bg - wie SvgKnob in Rack."""
        c = self.lib.get(name) if self.lib else None
        if not c:
            return False
        w, h, _ = c
        if shadow:   # CircularShadow: 15 % Schwarz, um 10 % nach unten versetzt
            self.els.append(f'<circle cx="{x:.3f}" cy="{y + h * 0.1:.3f}" r="{w/2:.3f}" fill="#000" fill-opacity="0.15"/>')
        for n in (bg, name):
            if n and self.lib.get(n):
                rot = f"rotate({angle:.2f} {x:.3f} {y:.3f}) " if angle and n == name else ""
                self.els.append(f'<use href="#cl_{n}" xlink:href="#cl_{n}" '
                                f'transform="{rot}translate({x - w/2:.4f} {y - h/2:.4f})"/>')
        self._part(kind, shape, x, y, w, h)
        return True

    def jack(self, x, y):
        if not self.comp("Buchse", "PJ301M", x, y, shadow=True):
            self._circ(x, y, 8.0, "#c9c9c9")
            self._circ(x, y, 3.6, "#1a1a1a")
            self._part("Buchse", "o", x, y, 8.0, 8.0)

    def btn(self, x, y):
        """LEDButton (in Rack 2 ein anderer Name fuer VCVButton)."""
        if not self.comp("Taster", "VCVButton_0", x, y):
            self._circ(x, y, 4.9, "#b8b8b8")
            self._part("Taster", "o", x, y, 4.9, 4.9)

    def trim(self, x, y, value=0.5):
        if not self.comp("Trimmer", "Trimpot", x, y, angle=(value - 0.5) * 270.0,
                         bg="Trimpot_bg", shadow=True):
            self._circ(x, y, 6.2, "#3a3a3e")
            self._part("Trimmer", "o", x, y, 6.2, 6.2)

    def knob(self, x, y, d=9.6, value=0.5, cls=None):
        """d = 8 -> RoundSmallBlackKnob, 10 -> RoundBlackKnob, 14 -> Kanalwahlknopf,
        sonst Platzhalter; cls erzwingt ein Bauteil. value: Stellung 0..1."""
        if d == 14.0 and not cls:
            self.select(x, y)
            return
        cls = cls or self.KNOB_CLASS.get(d)
        if not (cls and self.comp("Regler", cls, x, y, angle=(value - 0.5) * 298.8,
                                  bg=cls + "_bg", shadow=True)):
            self._circ(x, y, d, "#232326")
            self._part("Regler", "o", x, y, d, d)

    def light(self, x, y, color="#3c9a3c"):
        self._circ(x, y, 2.0, color, sw=0.15)
        self._part("LED", "o", x, y, 2.0, 2.0)

    def screws(self, width, d=4.6, xs=None, ys=(HP_MM / 2, 365.0 * PX_MM + HP_MM / 2)):
        """Befestigungsschrauben, ohne xs/ys an der Rack-Standardposition (365 px = 380 - 15).
        xs, ys: Mitten der Schrauben links/rechts und oben/unten."""
        for x in xs or (1.5 * HP_MM, width - 1.5 * HP_MM):
            for y in ys:
                if not self.comp("Schraube", "ScrewSilver", x, y):
                    self._circ(x, y, d, "#bdbdbd")
                    self._part("Schraube", "o", x, y, d, d)

    # --- selbst gezeichnete Widgets, nachgebildet nach ihrem draw()
    def nvg_text(self, x, y, text, px, color):
        if self.te:
            self.els.append(self.te.render_nvg(x, y, text, px, color))

    def select(self, x, y, text="1"):
        """Kanalwahlknopf 14 mm mit Ziffer (z. B. MinervaSelectKnob)."""
        self._circ(x, y, 14.0 - 2 * PX_MM, "#28282c", stroke="#5a5a64", sw=round(PX_MM, 3))
        self.nvg_text(x, y, text, 15.0, "#5adc6e")
        self._part("Kanalwahl", "o", x, y, 14.0, 14.0)

    def activate(self, x, y):
        """ACTIVATE-Taster 8 x 8 mm, uebernommener Zustand (gruen)."""
        self._box(x - 4, y - 4, 8, 8, "#5adc6e", r=0.5, stroke="#5a5a64")
        self._part("ACTIVATE", "r", x, y, 8.0, 8.0)

    def toggle(self, x, y, w, h, text, on=False, color_on="#dc9628"):
        """Textschalter wie MinervaToggle, (x, y) = Mitte."""
        self._box(x - w / 2, y - h / 2, w, h, color_on if on else "#cdcdc8", r=0.5, stroke="#5a5a64")
        self.nvg_text(x, y + 0.5 * PX_MM, text, 8.0, "#ffffff" if on else "#3c3c3c")
        self._part("Schalter " + text, "r", x, y, w, h)

    def layer(self):
        defs = self.lib.defs() if self.lib and self.lib.path else ""
        return defs + '<g id="Vorschau-Bauteile">' + "\n".join(self.els) + '</g>'


# ---------------------------------------------------------------------------
# Pruefung: Ueberlappungen, Abstaende, von Rack nicht darstellbare Elemente
# ---------------------------------------------------------------------------
def _gap(a, b):
    """Abstand zweier Formen (Form, cx, cy, w, h) in mm, negativ = Ueberlappung."""
    (sa, ax, ay, aw, ah), (sb, bx, by, bw, bh) = a, b
    if sa == "o" and sb == "o":
        return math.hypot(ax - bx, ay - by) - (aw + bw) / 2.0
    if sa == "o":
        return _gap(b, a)
    if sb == "o":   # Rechteck gegen Kreis
        dx, dy = abs(ax - bx) - aw / 2.0, abs(ay - by) - ah / 2.0
        return math.hypot(max(dx, 0), max(dy, 0)) + min(max(dx, dy), 0) - bw / 2.0
    dx, dy = abs(ax - bx) - (aw + bw) / 2.0, abs(ay - by) - (ah + bh) / 2.0
    return math.hypot(max(dx, 0), max(dy, 0)) + min(max(dx, dy), 0)


def _inside(a, b):
    """Mitte von a liegt in b und a ragt nirgends heraus (gewollte Auflage)."""
    return (abs(a[1] - b[1]) + a[3] / 2 <= b[3] / 2 + 0.01 and
            abs(a[2] - b[2]) + a[4] / 2 <= b[4] / 2 + 0.01)


def check_layout(panel, pv, min_gap):
    """Liste (Meldung, cx, cy, w, h). LEDs duerfen auf Bauteilen sitzen."""
    parts = [(p[0], p[1:]) for p in pv.parts]
    texts = [(f'"{t}"', ("r", (x0 + x1) / 2, (y0 + y1) / 2, x1 - x0, y1 - y0))
             for t, x0, y0, x1, y1 in panel.text_boxes]
    out = []

    def report(what, s, other=None):
        if other:
            x0, x1 = min(s[1] - s[3] / 2, other[1] - other[3] / 2), max(s[1] + s[3] / 2, other[1] + other[3] / 2)
            y0, y1 = min(s[2] - s[4] / 2, other[2] - other[4] / 2), max(s[2] + s[4] / 2, other[2] + other[4] / 2)
            s = ("r", (x0 + x1) / 2, (y0 + y1) / 2, x1 - x0, y1 - y0)
        out.append((what,) + tuple(s[1:]))

    def pair(na, a, nb, b, limit):
        g = _gap(a, b)
        if g < limit - 1e-6:
            what = f"ueberlappen um {-g:.2f} mm" if g < 0 else f"nur {g:.2f} mm Abstand"
            report(f"{na} ({a[1]:.1f}, {a[2]:.1f}) / {nb} ({b[1]:.1f}, {b[2]:.1f}): {what}", a, b)

    for i, (na, a) in enumerate(parts):
        for nb, b in parts[i + 1:]:
            if "LED" in (na, nb) or _inside(a, b) or _inside(b, a):
                continue
            pair(na, a, nb, b, min_gap)
        for nt, t in texts:
            pair(na, a, nt, t, min_gap)
    for i, (na, a) in enumerate(texts):
        for nb, b in texts[i + 1:]:
            pair(na, a, nb, b, min_gap)

    for name, s in parts + texts:
        x0, x1, y0, y1 = s[1] - s[3] / 2, s[1] + s[3] / 2, s[2] - s[4] / 2, s[2] + s[4] / 2
        if x0 < -0.01 or x1 > panel.W + 0.01 or y0 < -0.01 or y1 > 380 * PX_MM + 0.01:
            report(f"{name} ({s[1]:.1f}, {s[2]:.1f}): ragt ueber den Panelrand", s)
        for fx0, fy0, fx1, fy1 in panel.frame_boxes:
            meets = x0 < fx1 and x1 > fx0 and y0 < fy1 and y1 > fy0
            within = x0 >= fx0 and x1 <= fx1 and y0 >= fy0 and y1 <= fy1
            around = x0 <= fx0 and x1 >= fx1 and y0 <= fy0 and y1 >= fy1
            if meets and not within and not around:
                report(f"{name} ({s[1]:.1f}, {s[2]:.1f}): schneidet eine Rahmenlinie", s)
                break
    return out


def check_svg(path):
    """Elemente melden, die Racks SVG-Zeichner (NanoSVG) nicht darstellt."""
    bad = {"text": "Text (in Pfade umwandeln)", "image": "eingebettetes Bild", "style": "CSS-Block",
           "filter": "Filter", "mask": "Maske", "clipPath": "Beschneidungspfad",
           "pattern": "Muster", "use": "Klon (use)", "symbol": "Symbol"}
    count = {}
    for el in ET.parse(path).getroot().iter():
        tag = el.tag.split("}")[-1] if isinstance(el.tag, str) else ""
        if tag in bad:
            count[bad[tag]] = count.get(bad[tag], 0) + 1
    return [f"{n}x {what}: wird in Rack nicht gezeichnet" for what, n in count.items()]


# ---------------------------------------------------------------------------
# Positionen als C++-Header (eine Quelle fuer Panel, Vorschau und Widget)
# ---------------------------------------------------------------------------
class Layout:
    """Beschreibt den Header, den run() neben dem Panel schreibt.
    names: Namen der Konstanten im Modulskript, values: globals().
    Zahl -> float, Tupel/Liste -> float[], dict {1: .., 2: ..} -> float[] mit
    denselben Indizes wie im Skript (Luecken und Index 0 sind 0)."""

    def __init__(self, path, namespace, names, values):
        self.path = path
        self.namespace = namespace
        self.items = [(n, values[n]) for n in names.split()]

    @staticmethod
    def _num(v):
        s = f"{float(v):.4f}".rstrip("0")
        return s + ("0f" if s.endswith(".") else "f")

    def text(self):
        out = ["// Automatisch erzeugt von " + os.path.basename(sys.argv[0]) + " - nicht von Hand aendern.",
               "// Position aendern: im Python-Skript, dann Skript ausfuehren und neu kompilieren.",
               "// Alle Werte in mm.",
               "#pragma once", "", f"namespace {self.namespace} {{", ""]
        for name, v in self.items:
            if isinstance(v, dict):
                v = [v.get(i, 0.0) for i in range(max(v) + 1)]
            if isinstance(v, (tuple, list)):
                out.append(f"static constexpr float {name}[{len(v)}] = {{{', '.join(self._num(x) for x in v)}}};")
            else:
                out.append(f"static constexpr float {name} = {self._num(v)};")
        return "\n".join(out + ["", f"}} // namespace {self.namespace}", ""])

    def write(self):
        """Nur bei Aenderung schreiben, damit make nicht unnoetig neu baut."""
        if not os.path.isdir(os.path.dirname(self.path) or "."):
            print(f"WARNUNG: {self.path} nicht geschrieben (Skript im Repo-Ordner starten)")
            return
        new = self.text()
        if os.path.exists(self.path):
            with open(self.path, encoding="utf-8") as f:
                if f.read() == new:
                    print(f"unveraendert: {self.path}")
                    return
        with open(self.path, "w", encoding="utf-8") as f:
            f.write(new)
        print(f"geschrieben: {self.path}  (Plugin neu kompilieren)")


# ---------------------------------------------------------------------------
# Gemeinsamer Ablauf der Modulskripte
# ---------------------------------------------------------------------------
def run(name, default_out, build, preview=None, layout=None):
    """build(te) -> Panel, preview() -> SVG-Gruppe, layout: Layout (beide optional)."""
    ap = argparse.ArgumentParser(description=f"Panel-SVG fuer {name} erzeugen")
    ap.add_argument("--font", default="res/fonts/Nunito-Bold.ttf",
                    help="TTF fuer die Beschriftung (Standard: res/fonts/Nunito-Bold.ttf)")
    ap.add_argument("--out", default=default_out)
    ap.add_argument("--keep-text", action="store_true",
                    help="Text nicht in Pfade umwandeln (zum Nacharbeiten in Inkscape)")
    ap.add_argument("--preview", action="store_true",
                    help="zusaetzlich <out>_preview.svg mit Bauteilen, dazu Abstandspruefung")
    ap.add_argument("--rack", metavar="ORDNER",
                    help="Rack-Programmordner mit res/ComponentLibrary (sonst RACK_APP_DIR oder Suche)")
    ap.add_argument("--min-gap", type=float, default=0.2, metavar="MM",
                    help="kleinster erlaubter Abstand in der Pruefung (Standard: 0.2)")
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
    for msg in check_svg(a.out):
        print(f"WARNUNG: {msg}")
    if layout:
        layout.write()

    if a.preview and preview:
        lib = ComponentLib(find_component_dir(a.rack))
        print(f"Bauteile: {lib.path}" if lib.path else
              "Bauteile: Rack nicht gefunden, nur Platzhalter (Ordner mit --rack angeben)")
        Preview.te, Preview.lib, Preview.last = te, lib, None
        layer = preview()
        found = check_layout(panel, Preview.last, a.min_gap) if Preview.last else []
        marks = "".join(f'<rect x="{x - w/2 - 0.4:.3f}" y="{y - h/2 - 0.4:.3f}" width="{w + 0.8:.3f}" '
                        f'height="{h + 0.8:.3f}" fill="none" stroke="#ff0000" stroke-width="0.4"/>'
                        for _, x, y, w, h in found)
        pv = os.path.splitext(a.out)[0] + "_preview.svg"
        svg = panel.svg(layer + f'\n<g id="Pruefung">{marks}</g>')
        with open(pv, "w", encoding="utf-8") as f:
            f.write(svg.replace("<svg ", f'<svg xmlns:xlink="{XLINK_NS}" ', 1))
        print(f"geschrieben: {pv}")
        for m in found:
            print(f"PRUEFEN: {m[0]}")
        print(f"Pruefung: {len(found)} Stelle(n) markiert" if found else "Pruefung: keine Auffaelligkeiten")
