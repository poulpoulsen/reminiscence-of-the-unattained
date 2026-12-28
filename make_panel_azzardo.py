#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Panel-Generator fuer Azzardo (Zufallsgenerator, 24 HP).

Erzeugt res/Azzardo.svg als Hintergrund-Panel fuer VCV Rack: Grundflaeche,
Sektionsrahmen, Ausgangsplatten und alle Beschriftungen. Regler, Buchsen und
LEDs zeichnet der C++-Code darueber.

Dieses Skript ist die einzige Quelle der Positionen: es schreibt sie auch nach
src/AzzardoLayout.hpp, und AzzardoWidget (Azzardo.cpp) liest sie von dort.
Position aendern: hier, Skript ausfuehren, neu kompilieren.
Gemeinsamer Teil (Farben, Schrift, TextEngine, Panel, Ablauf): panel_common.py.

Aufruf:
    python3 make_panel_azzardo.py
    python3 make_panel_azzardo.py --preview   # zusaetzlich Vorschau mit Bauteilen
"""

from panel_common import (COL, FS_TITLE, FS_HEAD, FS_LABEL, FS_BRAND, PLUGIN_NAME,
                          Layout, Panel, Preview, run, panel_width)

# ---------------------------------------------------------------------------
# Geometrie (Bauteilpositionen gehen ueber LAYOUT an AzzardoWidget)
# ---------------------------------------------------------------------------
HP = 24                    # bis 2.5.1: 20, verbreitert fuer die STEP-Buchsen
W = panel_width(HP)        # 121,92 mm
CX = W / 2.0

Y_TITLE = 3.5
Y_PLUGIN = 6.9
Y_SUBTITLE = 9.3

# Zwei Spalten, drei Reihen. Reihe 1 und 2 gleich hoch, Reihe 3 hoeher
# und dreigeteilt (Sample & Hold, Integrator, Noise).
COL_X = (3.0, 62.0)        # linke Rahmenkante
COL_W = 56.9
ROW_Y = (12.0, 47.4, 82.8)
ROW_H = (34.6, 34.6, 39.2)

HEAD_DX, HEAD_DY = 3.0, 2.5

# Raster in Reihe 1 und 2, relativ zur Rahmenecke
KNOB_DY = 11.6
JACK_DY = 26.4
LBL_BIG = 7.2              # Reglerbeschriftung unter der Reglermitte
LBL_TRIM = 4.9
JACK_LBL = 5.6             # Rack-Test 2026-12-23: 5,0 mm lag zu eng an der Buchse
IN1, IN2 = 8.3, 21.3       # zwei Eingaenge
OUT1, OUT2 = 36.0, 48.0    # zwei Ausgaenge auf der dunklen Platte
MID = 0.5 * (OUT1 + OUT2)
PLATE_X = (29.8, COL_W - 1.4)
FL_PLATE_X0 = 19.2         # Fluctuating: Platte breiter, vier Ausgaenge
PLATE_UP, PLATE_DOWN = 5.6, 7.6
LED_DX, LED_DY = 4.5, -4.3  # LED rechts oben neben der Ausgangsbuchse


def xs(col, *dx):
    return tuple(COL_X[col] + d for d in dx)


# Quantized (links) und Stored (rechts)
TOP_KNOB_Y = ROW_Y[0] + KNOB_DY
TOP_JACK_Y = ROW_Y[0] + JACK_DY
TOP_KNOB_X = xs(0, MID) + xs(1, MID)
TOP_ATT_X = xs(0, IN2) + xs(1, IN2)
TOP_PULSE_X = xs(0, IN1) + xs(1, IN1)
TOP_CV_X = xs(0, IN2) + xs(1, IN2)
Q_OUT_X = xs(0, OUT1, OUT2)
S_OUT_X = xs(1, OUT1, OUT2)

# Fluctuating 1 und 2: fuenf Regler genau ueber ihren Buchsen
# ATT/CV, RATE/CLOCK, GATE/GATE, PROB/PULSE, -/STEP, SHAPE/OUT
# (STEP haengt von keinem Regler ausser RATE ab, darum bleibt der Platz darueber frei)
FL_KNOB_Y = ROW_Y[1] + KNOB_DY
FL_JACK_Y = ROW_Y[1] + JACK_DY
ATT_DX, RATE_DX, GLEN_DX, PROB_DX, STEP_DX, SHAPE_DX = 5.4, 14.6, 23.8, 33.0, 42.2, 51.2
FL_LED_DX = 3.1            # enger als LED_DX, OUT sitzt nah am Rahmen
FL_ATT_X = xs(0, ATT_DX) + xs(1, ATT_DX)
FL_RATE_X = xs(0, RATE_DX) + xs(1, RATE_DX)
FL_GLEN_X = xs(0, GLEN_DX) + xs(1, GLEN_DX)
FL_PROB_X = xs(0, PROB_DX) + xs(1, PROB_DX)
FL_SHAPE_X = xs(0, SHAPE_DX) + xs(1, SHAPE_DX)
FL_CV_X = xs(0, ATT_DX) + xs(1, ATT_DX)
FL_CLOCK_X = xs(0, RATE_DX) + xs(1, RATE_DX)
FL_GATE_X = xs(0, GLEN_DX) + xs(1, GLEN_DX)
FL_PULSE_X = xs(0, PROB_DX) + xs(1, PROB_DX)
FL_STEP_X = xs(0, STEP_DX) + xs(1, STEP_DX)
FL_OUT_X = xs(0, SHAPE_DX) + xs(1, SHAPE_DX)

# Reihe 3: Sample & Hold, Integrator, Noise nebeneinander
R3_GAP = 1.1
SH_X0, SH_W = COL_X[0], 42.5
INT_X0, INT_W = SH_X0 + SH_W + R3_GAP, 30.6
NOISE_X0 = INT_X0 + INT_W + R3_GAP
NOISE_X1 = COL_X[1] + COL_W

# Sample & Hold: oben Eingaenge und ALL, unten vier Ausgaenge
SH_Y1 = ROW_Y[2] + 11.8
SH_Y2 = ROW_Y[2] + 29.8
SH_OUT_X = tuple(SH_X0 + d for d in (6.0, 15.4, 25.2, 35.8))   # A, B, PULSE A, PULSE B
SH_IN_X = SH_OUT_X[:2]
SH_ALL_X = SH_OUT_X[3]

INT_KNOB_Y = ROW_Y[2] + 12.4
INT_JACK_Y = ROW_Y[2] + 29.8
INT_IN_X, INT_CV_X, INT_OUT_X = (INT_X0 + d for d in (5.8, 15.0, 24.6))
INT_ATT_X = INT_CV_X
INT_TIME_X = INT_OUT_X

# Noise: links ATT und CV fuer MIX, rechts von oben nach unten die drei
# Einzelausgaenge, der Schieber und MIX. Der Griff steht in den Stellungen
# links/Mitte/rechts genau unter WHITE/PINK/DARK.
NOISE_ATT_X = NOISE_CV_X = NOISE_X0 + 5.6
NOISE_X = tuple(NOISE_X0 + d for d in (16.3, 25.6, 34.9))
NOISE_Y = ROW_Y[2] + 11.8
NOISE_ATT_Y = INT_KNOB_Y
NOISE_CV_Y = INT_JACK_Y
MIX_SLIDER_X, MIX_SLIDER_Y = NOISE_X[1], ROW_Y[2] + 21.4
MIX_TRAVEL = NOISE_X[2] - NOISE_X[0]
MIX_HANDLE_W, MIX_HANDLE_H = 3.2, 5.0
MIX_X, MIX_Y = NOISE_X[1], INT_JACK_Y

# Werte, die der C++-Code braucht -> src/AzzardoLayout.hpp
LAYOUT = Layout("src/AzzardoLayout.hpp", "AzzardoLayout",
                "TOP_KNOB_Y TOP_JACK_Y TOP_KNOB_X TOP_ATT_X TOP_PULSE_X TOP_CV_X "
                "Q_OUT_X S_OUT_X FL_KNOB_Y FL_JACK_Y FL_ATT_X FL_RATE_X FL_GLEN_X FL_PROB_X FL_SHAPE_X "
                "FL_CV_X FL_CLOCK_X FL_GATE_X FL_PULSE_X FL_STEP_X FL_OUT_X SH_Y1 SH_Y2 SH_IN_X SH_ALL_X SH_OUT_X "
                "INT_KNOB_Y INT_JACK_Y INT_IN_X INT_CV_X INT_OUT_X INT_ATT_X INT_TIME_X "
                "NOISE_X NOISE_Y NOISE_ATT_X NOISE_ATT_Y NOISE_CV_X NOISE_CV_Y "
                "MIX_SLIDER_X MIX_SLIDER_Y MIX_TRAVEL MIX_HANDLE_W MIX_HANDLE_H MIX_X MIX_Y LED_DX LED_DY FL_LED_DX",
                globals())


def build(te):
    p = Panel(te, W)
    pl = COL["plate_ink"]

    def lab(x, y, s, color, size=FS_LABEL):
        p.text(x, y, s, size, color)

    def section(x0, x1, row, title, color):
        y = ROW_Y[row]
        p.frame_box(x0, x1, y, y + ROW_H[row], band=color)
        p.text(x0 + HEAD_DX, y + HEAD_DY, title, FS_HEAD, color, anchor="start", valign="top")

    def plate(x0, x1, y):
        p.plate_box(x0, x1, y - PLATE_UP, y + PLATE_DOWN)

    # --- Kopfzeile
    p.text(CX, Y_TITLE, "AZZARDO", FS_TITLE, COL["ink"])
    p.text(CX, Y_PLUGIN, PLUGIN_NAME, FS_BRAND, COL["ink_soft"])
    p.text(CX, Y_SUBTITLE, "random voltage source", FS_BRAND, COL["ink_soft"])

    # --- Quantized / Stored
    for c, (title, color, knob) in enumerate((("QUANTIZED", COL["sec_a"], "N"),
                                              ("STORED", COL["sec_b"], "DISTRIBUTION"))):
        x0 = COL_X[c]
        section(x0, x0 + COL_W, 0, title, color)
        lab(TOP_KNOB_X[c], TOP_KNOB_Y + LBL_BIG, knob, color)
        lab(TOP_ATT_X[c], TOP_KNOB_Y + LBL_TRIM, "ATT", color)
        lab(TOP_PULSE_X[c], TOP_JACK_Y + JACK_LBL, "PULSE", color)
        lab(TOP_CV_X[c], TOP_JACK_Y + JACK_LBL, "CV", color)
        plate(x0 + PLATE_X[0], x0 + PLATE_X[1], TOP_JACK_Y)
    # "2 hoch n" aus zwei Teilen, die Schrift hat kein hochgestelltes n
    lab(Q_OUT_X[0] - 0.7, TOP_JACK_Y + JACK_LBL + 0.2, "2", pl)
    lab(Q_OUT_X[0] + 0.8, TOP_JACK_Y + JACK_LBL - 0.2, "N", pl, 1.4)
    lab(Q_OUT_X[1], TOP_JACK_Y + JACK_LBL, "N+1", pl)
    lab(S_OUT_X[0], TOP_JACK_Y + JACK_LBL, "EVEN", pl)
    lab(S_OUT_X[1], TOP_JACK_Y + JACK_LBL, "BELL", pl)

    # --- Fluctuating 1 / 2
    sc = COL["stage"]
    for c in range(2):
        x0 = COL_X[c]
        section(x0, x0 + COL_W, 1, f"FLUCTUATING {c + 1}", sc)
        lab(FL_ATT_X[c], FL_KNOB_Y + LBL_TRIM, "ATT", sc)
        lab(FL_RATE_X[c], FL_KNOB_Y + LBL_BIG, "RATE", sc)
        lab(FL_GLEN_X[c], FL_KNOB_Y + LBL_TRIM, "GATE", sc)
        lab(FL_PROB_X[c], FL_KNOB_Y + LBL_TRIM, "PROB", sc)
        lab(FL_SHAPE_X[c], FL_KNOB_Y + LBL_TRIM, "SHAPE", sc)
        lab(FL_CV_X[c], FL_JACK_Y + JACK_LBL, "CV", sc)
        lab(FL_CLOCK_X[c], FL_JACK_Y + JACK_LBL, "CLOCK", sc)
        plate(x0 + FL_PLATE_X0, x0 + PLATE_X[1], FL_JACK_Y)
        lab(FL_GATE_X[c], FL_JACK_Y + JACK_LBL, "GATE", pl)
        lab(FL_PULSE_X[c], FL_JACK_Y + JACK_LBL, "PULSE", pl)
        lab(FL_STEP_X[c], FL_JACK_Y + JACK_LBL, "STEP", pl)
        lab(FL_OUT_X[c], FL_JACK_Y + JACK_LBL, "OUT", pl)

    # --- Sample & Hold
    sc = COL["sec_a"]
    x0 = SH_X0
    section(x0, x0 + SH_W, 2, "SAMPLE & HOLD", sc)
    lab(SH_IN_X[0], SH_Y1 + JACK_LBL, "IN", sc)
    lab(SH_IN_X[1], SH_Y1 + JACK_LBL, "PULSE", sc)
    plate(SH_ALL_X - 5.3, SH_ALL_X + 5.3, SH_Y1)
    lab(SH_ALL_X, SH_Y1 + JACK_LBL, "ALL", pl)
    plate(x0 + 1.4, x0 + SH_W - 1.4, SH_Y2)
    for x, s in zip(SH_OUT_X, ("A", "B", "PULSE A", "PULSE B")):
        lab(x, SH_Y2 + JACK_LBL, s, pl)

    # --- Integrator
    sc = COL["sec_b"]
    x0 = INT_X0
    section(x0, x0 + INT_W, 2, "INTEGRATOR", sc)
    lab(INT_ATT_X, INT_KNOB_Y + LBL_TRIM, "ATT", sc)
    lab(INT_TIME_X, INT_KNOB_Y + LBL_BIG, "TIME", sc)
    lab(INT_IN_X, INT_JACK_Y + JACK_LBL, "IN", sc)
    lab(INT_CV_X, INT_JACK_Y + JACK_LBL, "CV", sc)
    plate(INT_OUT_X - 4.9, INT_OUT_X + 4.9, INT_JACK_Y)
    lab(INT_OUT_X, INT_JACK_Y + JACK_LBL, "OUT", pl)

    # --- Noise
    sc = COL["ink"]
    y = ROW_Y[2]
    section(NOISE_X0, NOISE_X1, 2, "NOISE", sc)
    lab(NOISE_ATT_X, NOISE_ATT_Y + LBL_TRIM, "ATT", sc)
    lab(NOISE_CV_X, NOISE_CV_Y + JACK_LBL, "CV", sc)
    p.plate_box(NOISE_X[0] - 5.0, NOISE_X1 - 1.4, NOISE_Y - PLATE_UP, MIX_Y + PLATE_DOWN)
    for nx, s in zip(NOISE_X, ("WHITE", "PINK", "DARK")):
        lab(nx, NOISE_Y + JACK_LBL, s, pl)
    lab(MIX_X, MIX_Y + JACK_LBL, "MIX", pl)
    return p


def preview_layer():
    v = Preview()
    v.screws(W)

    def out_led(x, y, dx=LED_DX):
        v.light(x + dx, y + LED_DY, "#e02020")

    for c in range(2):
        v.knob(TOP_KNOB_X[c], TOP_KNOB_Y, d=10.0)
        v.trim(TOP_ATT_X[c], TOP_KNOB_Y)
        v.jack(TOP_PULSE_X[c], TOP_JACK_Y)
        v.jack(TOP_CV_X[c], TOP_JACK_Y)
        for x in (Q_OUT_X, S_OUT_X)[c]:
            v.jack(x, TOP_JACK_Y)
            out_led(x, TOP_JACK_Y)
        v.trim(FL_ATT_X[c], FL_KNOB_Y)
        v.knob(FL_RATE_X[c], FL_KNOB_Y, d=10.0)
        v.trim(FL_GLEN_X[c], FL_KNOB_Y, value=0.707)
        v.trim(FL_PROB_X[c], FL_KNOB_Y, value=1.0)
        v.trim(FL_SHAPE_X[c], FL_KNOB_Y, value=0.0)
        for x in (FL_CV_X[c], FL_CLOCK_X[c], FL_GATE_X[c], FL_PULSE_X[c], FL_STEP_X[c], FL_OUT_X[c]):
            v.jack(x, FL_JACK_Y)
        out_led(FL_OUT_X[c], FL_JACK_Y, FL_LED_DX)
    for x in SH_IN_X + (SH_ALL_X,):
        v.jack(x, SH_Y1)
    for x in SH_OUT_X:
        v.jack(x, SH_Y2)
    v.trim(INT_ATT_X, INT_KNOB_Y)
    v.knob(INT_TIME_X, INT_KNOB_Y, d=10.0)
    for x in (INT_IN_X, INT_CV_X, INT_OUT_X):
        v.jack(x, INT_JACK_Y)
    for x in NOISE_X:
        v.jack(x, NOISE_Y)
    v.trim(NOISE_ATT_X, NOISE_ATT_Y)
    v.jack(NOISE_CV_X, NOISE_CV_Y)
    v.jack(MIX_X, MIX_Y)
    # Schieber: Nut und Griff (Mittelstellung), Pruefung ueber die ganze Flaeche
    w = MIX_TRAVEL + MIX_HANDLE_W
    v.rect(MIX_SLIDER_X - w / 2, MIX_SLIDER_Y - MIX_HANDLE_H / 2, w, MIX_HANDLE_H, "none")
    v._box(MIX_SLIDER_X - w / 2, MIX_SLIDER_Y - 0.7, w, 1.4, "#0c0c0e", r=0.7, stroke="#77777f")
    v._box(MIX_SLIDER_X - MIX_HANDLE_W / 2, MIX_SLIDER_Y - MIX_HANDLE_H / 2,
           MIX_HANDLE_W, MIX_HANDLE_H, "#e4e4e0", r=0.5, stroke="#111111")
    v._box(MIX_SLIDER_X - 0.2, MIX_SLIDER_Y - 2.0, 0.4, 4.0, "#222222", r=0)
    return v.layer()


if __name__ == "__main__":
    run("Azzardo", "res/Azzardo.svg", build, preview_layer, LAYOUT)
