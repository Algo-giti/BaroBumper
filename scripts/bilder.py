#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 algo-giti
# SPDX-License-Identifier: GPL-3.0-or-later
"""Draws the wiki pictures: python3 scripts/bilder.py  ->  docs/bilder/*.svg

Each picture is drawn in German and, as *-en.svg, in English. The German texts
are here, the English ones in bilder_en.py.

Board and sensor follow the real parts (component side up). Pins of the code:
src/main.cpp, src/programmer.cpp, src/attiny/pins.h.
"""
import os

from bilder_en import EN

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "bilder")

# One fixed colour per signal, in every picture
ROT, SCHWARZ = "#d32f2f", "#212121"
SDA, SCL, AUS = "#1565c0", "#f9a825", "#2e7d32"
RESET, SCK, MISO, MOSI, TEST = "#7b1fa2", "#ef6c00", "#00838f", "#c2185b", "#795548"
# Only in the overall picture, where every wire has its own colour (otherwise pin 8 is red like 3.3V)
PIN8 = "#8bc34a"

FONT = "DejaVu Sans, Verdana, Arial, Helvetica, sans-serif"

englisch = False  # language of the picture being drawn


def tr(s):
    return EN.get(s, s) if englisch else s


class Bild:
    def __init__(self, name, w, h, titel, unter="", size=22):
        self.name, self.w, self.h, self.titel = name, w, h, titel
        self.t = []
        self.text(w / 2, 18 + size, titel, size, anchor="middle", bold=True)
        if unter:
            self.text(w / 2, 18 + round(size * 2.1), unter, round(size * .64), "#666", "middle")

    def add(self, s):
        self.t.append(s)

    def text(self, x, y, s, size=14, fill="#222", anchor="start", bold=False, extra=""):
        s = tr(s)
        b = ' font-weight="bold"' if bold else ""
        self.add(f'<text x="{x:g}" y="{y:g}" font-size="{size:g}"{b} text-anchor="{anchor}" fill="{fill}"{extra}>{s}</text>')

    def rect(self, x, y, w, h, fill, stroke="none", sw=1, rx=0, extra=""):
        self.add(f'<rect x="{x:g}" y="{y:g}" width="{w:g}" height="{h:g}" rx="{rx:g}" fill="{fill}" stroke="{stroke}" stroke-width="{sw:g}"{extra}/>')

    def kreis(self, x, y, r, fill, stroke="none", sw=1):
        self.add(f'<circle cx="{x:g}" cy="{y:g}" r="{r:g}" fill="{fill}" stroke="{stroke}" stroke-width="{sw:g}"/>')

    def pfad(self, d, stroke, sw=2, fill="none", extra=""):
        self.add(f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{sw:g}"{extra}/>')

    def leitung(self, punkte, farbe, gestrichelt=False, sw=4):
        """Wire with a thin white edge, so crossings stay readable."""
        d = "M" + " L".join(f"{x:g},{y:g}" for x, y in punkte)
        dash = ' stroke-dasharray="9 6"' if gestrichelt else ""
        rund = ' stroke-linejoin="round" stroke-linecap="round"'
        self.pfad(d, "#ffffff", 2 * sw, extra=rund)
        self.pfad(d, farbe, sw, extra=rund + dash)

    def knoten(self, x, y, farbe, r=6):
        self.kreis(x, y, r, farbe, "#fff", 1.2)

    def ende(self, x, y, farbe):
        """Marks a connected pin."""
        self.kreis(x, y, 10.5, farbe, "#fff", 1.6)
        self.kreis(x, y, 4, "#fff")

    def schild(self, x, y, s, farbe, anchor="start", size=12):
        """Coloured label, x = left or right edge, y = centre."""
        s = tr(s)
        w = len(s) * size * 0.72 + 12
        x0 = x if anchor == "start" else x - w if anchor == "end" else x - w / 2
        h = size + 8
        dunkel = farbe in (SCL, PIN8)
        self.rect(x0, y - h / 2, w, h, farbe, "#fff", 1, h / 2)
        self.text(x0 + w / 2, y + size * 0.36, s, size, "#222" if dunkel else "#fff", "middle", True)
        return w

    def legende(self, x, y, eintraege, spalte=0, zeilen=99, titel="Legende"):
        self.text(x, y, titel, 15, bold=True)
        for i, (farbe, s) in enumerate(eintraege):
            xx, yy = x + (i // zeilen) * spalte, y + 26 + (i % zeilen) * 25
            dash = ' stroke-dasharray="9 6"' if s.startswith("~") else ""
            self.pfad(f"M{xx:g},{yy - 5:g} H{xx + 34:g}", farbe, 5, extra=dash)
            self.text(xx + 44, yy, s.lstrip("~"), 14, "#333")

    def kasten(self, x, y, w, zeilen, titel, farbe="#e65100", fill="#fff3e0"):
        h = 34 + 20 * len(zeilen) + 6
        self.rect(x, y, w, h, fill, farbe, 2, 8)
        self.text(x + 14, y + 24, titel, 15, farbe, bold=True)
        for i, z in enumerate(zeilen):
            self.text(x + 14, y + 47 + 20 * i, z, 13.5, "#333")
        return h

    def speichern(self):
        kopf = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {self.w} {self.h}" width="{self.w}" '
                f'height="{self.h}" font-family="{FONT}">\n<title>{tr(self.titel)}</title>\n'
                f'<!-- scripts/bilder.py; heller Hintergrund für helles und dunkles Design -->\n'
                f'<rect x="0.5" y="0.5" width="{self.w - 1}" height="{self.h - 1}" rx="16" fill="#ffffff" stroke="#d0d0d0"/>\n')
        os.makedirs(OUT, exist_ok=True)
        with open(os.path.join(OUT, self.name + ("-en" if englisch else "") + ".svg"), "w", encoding="utf-8") as f:
            f.write(kopf + "\n".join(self.t) + "\n</svg>\n")


# ---------- D1 mini ESP32, component side, antenna up ----------
# Columns from left to right, printed on the back of the real board
LA = ["GND", "NC", "SVN", "IO35", "IO33", "IO34", "TMS", "NC", "SD2", "CMD"]
LI = ["RST", "SVP", "IO26", "IO18", "IO19", "IO23", "IO5", "3.3V", "TCK", "SD3"]
RI = ["TXD", "RXD", "IO22", "IO21", "IO17", "IO16", "GND", "VCC", "TDO", "SD0"]
RA = ["GND", "IO27", "IO25", "IO32", "TDI", "IO4", "IO0", "IO2", "SD1", "CLK"]
# Used pins whose print does not show the GPIO number
NUMMER = {"TCK": "IO13"}


class Esp32:
    """x, y = upper left corner of the board. Photo: 725 x 905 px, scale 0.6."""
    F = 0.6
    W, H = 725 * 0.6, 905 * 0.6

    def __init__(self, b, x, y, genutzt, size=14):
        """genutzt: {(column, name, n-th occurrence): colour}, size: labels of the used pins"""
        self.b, self.x, self.y = b, x, y
        f = self.F

        def X(v): return x + (v - 5) * f
        def Y(v): return y + (v - 5) * f
        self.spalten = {"LA": X(38), "LI": X(97), "RI": X(638), "RA": X(697)}
        self.reihen = [Y(187 + 59.2 * i) for i in range(10)]

        # board: chamfered at the top, notch for the button at the bottom left
        b.pfad(f"M{X(30)},{Y(5)} H{X(705)} L{X(730)},{Y(35)} V{Y(890)} Q{X(730)},{Y(910)} {X(710)},{Y(910)} "
               f"H{X(80)} Q{X(65)},{Y(910)} {X(65)},{Y(895)} V{Y(775)} L{X(45)},{Y(755)} H{X(5)} V{Y(35)} Z",
               "#123a57", 2, "#1f5a85")
        # white frames around the inner rows (rows 1-8)
        for sp in ("LI", "RI"):
            b.rect(self.spalten[sp] - 15, self.reihen[0] - 17, 30, self.reihen[7] - self.reihen[0] + 34, "none", "#e8eef3", 2.5, 15)
        # module
        b.rect(X(155), Y(8), 422 * f, 600 * f, "#23282d", "#111", 1, 3)
        b.pfad(f"M{X(185)},{Y(140)} V{Y(30)} H{X(235)} V{Y(110)} H{X(285)} V{Y(30)} H{X(335)} V{Y(110)} "
               f"H{X(385)} V{Y(30)} H{X(435)} V{Y(110)} H{X(485)} V{Y(30)} H{X(545)}", "#4a5057", 7)
        b.rect(X(178), Y(165), 374 * f, 416 * f, "#d3d8dd", "#8d959c", 1.4, 4)
        b.text(X(365), Y(330), "ESP32-", 19, "#39424b", "middle", True)
        b.text(X(365), Y(368), "WROOM-32", 19, "#39424b", "middle", True)
        for i in range(14):  # solder pads of the module
            yy = Y(180 + 29.8 * i)
            b.rect(X(156), yy, 11, 9, "#d9ae45")
            b.rect(X(577) - 11, yy, 11, 9, "#d9ae45")
        for i in range(10):
            b.rect(X(222 + 29.6 * i), Y(608) - 9, 9, 11, "#d9ae45")
        # USB chip, regulator, small parts
        b.rect(X(160), Y(660), 102 * f, 100 * f, "#2b2b2b", rx=3)
        b.text(X(211), Y(742), "CH9102F", 9.5, "#bfc6cc", "middle")
        b.rect(X(430), Y(665), 50 * f, 62 * f, "#2b2b2b", rx=2)
        b.rect(X(545), Y(815), 45 * f, 60 * f, "#2b2b2b", rx=2)
        b.rect(X(487), Y(755), 32 * f, 52 * f, "#2b2b2b", rx=2)
        # LEDs, button, USB-C
        for yy, s in ((800, "L"), (856, "ON")):
            b.rect(X(645), Y(yy - 14), 46 * f, 28 * f, "#f3efe4", "#fff", 1.2, 2)
            b.text(X(632), Y(yy + 7), s, 9.5, "#e6eff7", "end")
        b.rect(X(48), Y(822), 26 * f, 46 * f, "#4a4f54", rx=2)
        b.rect(X(74), Y(785), 56 * f, 115 * f, "#c9ced3", "#6f777e", 1, 3)
        b.text(X(102), Y(776), "RST", 9.5, "#e6eff7", "middle")
        b.rect(X(262), Y(768), 214 * f, 180 * f, "#c9ced3", "#6f777e", 1.2, 9)
        b.text(X(369), Y(866), "USB-C", 12, "#4a5258", "middle")

        # pins and labels
        zaehler = {}
        self.pin = {}
        for sp, namen in (("LA", LA), ("LI", LI), ("RI", RI), ("RA", RA)):
            for i, n in enumerate(namen):
                px, py = self.spalten[sp], self.reihen[i]
                self.pin[(sp, n)] = (px, py)
                farbe = genutzt.get((sp, n))
                if i == 9 and sp in ("LI", "RA"):
                    b.rect(px - 10, py - 10, 20, 20, "#d5d9dd", "#8d959c", 1)
                else:
                    b.kreis(px, py, 10, "#d5d9dd", "#8d959c", 1)
                b.kreis(px, py, 5.2, "#0e2433")
                if farbe:
                    b.kreis(px, py, 14, "none", farbe, 3.4)
                if sp in ("LI", "RI"):  # inside, on the module edge
                    rechts = sp == "RI"
                    lx = px - 18 if rechts else px + 18
                    if farbe:
                        b.schild(lx, py, f"{n} ({NUMMER[n]})" if n in NUMMER else n, farbe, "end" if rechts else "start", size)
                    elif n == "VCC":  # unused, but named for the 5 V warning
                        # small dark plate, readable on the silver lid
                        w = len(n) * 8 + 8
                        b.rect(lx - w if rechts else lx, py - 9, w, 18, "#1f5a85", rx=3)
                        b.text(lx - 4 if rechts else lx + 4, py + 4.5, n, 12, "#e6eff7", "end" if rechts else "start")

    def raus(self, sp, n, x):
        """Wire from a pin to x. From an inner pin it runs between two outer pins."""
        px, py = self.pin[(sp, n)]
        if sp in ("LA", "RA"):
            return [(px, py), (x, py)]
        d = -1 if sp == "LI" else 1
        return [(px, py), (px + d * 17.5, py + 17.7), (x, py + 17.7)]


# ---------- BMP280 module GY-BM E/P 280, component side ----------
class Bmp280:
    """pins='unten': pin row at the bottom, left to right VCC GND SCL SDA CSB SDO.
    pins='oben': pin row at the top, left to right SDO CSB SDA SCL GND VCC."""
    W, H = 264, 192

    def __init__(self, b, x, y, pins, farben, schilder=True, f=1, size=12):
        self.b = b
        W, H = self.W * f, self.H * f
        dreh = pins == "unten"

        def P(u, v):
            return (x + (1 - u) * W, y + (1 - v) * H) if dreh else (x + u * W, y + v * H)
        b.rect(x, y, W, H, "#6a1b6e", "#3c0f40", 2, 5)
        b.pfad("M" + " L".join("%g,%g" % P(*p) for p in [(.25, .42), (.25, .55), (.42, .62)]), "#8d2f63", 4)
        b.pfad("M" + " L".join("%g,%g" % P(*p) for p in [(.735, .45), (.72, .6), (.58, .7)]), "#8d2f63", 4)
        for u in (.155, .84):
            cx, cy = P(u, .79)
            b.kreis(cx, cy, 25, "#e5cf96", "#a88a3c", 1)
            b.kreis(cx, cy, 18, "#ffffff", "#a88a3c", 1)
        for u in (.25, .365, .489, .604):  # four resistors "103" = 10 kOhm
            cx, cy = P(u, .355)
            b.rect(cx - 7.5, cy - 15, 15, 30, "#d5d9dd", rx=1)
            b.rect(cx - 7.5, cy - 9, 15, 18, "#2b2b2b")
            b.text(cx, cy + 2.8, "103", 7, "#fff", "middle")
        for u, v, q in ((.735, .35, 0), (.489, .915, 1)):
            cx, cy = P(u, v)
            w, h = (30, 15) if q else (15, 30)
            b.rect(cx - w / 2, cy - h / 2, w, h, "#d5d9dd", rx=1)
            w, h = (w * .6, h) if q else (w, h * .6)
            b.rect(cx - w / 2, cy - h / 2, w, h, "#a1887f")
        cx, cy = P(.494, .68)  # sensor with its pressure hole
        b.rect(cx - 21, cy - 19, 42, 38, "#e5cf96", "#8a6a14", 1, 2)
        b.rect(cx - 18, cy - 16, 36, 32, "#cfd4d8", "#8d959c", 1, 2)
        s = -1 if dreh else 1
        b.kreis(cx + 9 * s, cy - 7 * s, 2.6, "#222")
        self.sensor = (cx, cy)
        self.pin = {}
        for n, u in zip(["SDO", "CSB", "SDA", "SCL", "GND", "VCC"], [.075, .243, .411, .579, .747, .915]):
            px, py = P(u, .1)
            self.pin[n] = (px, py)
            b.kreis(px, py, 12, "#e5cf96", "#a88a3c", 1)
            b.kreis(px, py, 5.5, "#fff")
            if schilder:
                f = farben.get(n)
                yy = py + (-1 if dreh else 1) * (15 + size / 2)
                if f:  # unused pins stay without a name
                    b.schild(px, yy, n, f, "middle", size)


# ---------- ATtiny in DIP-8, seen from above ----------
class Dip8:
    """x, y = upper left corner of the black body, pin 1 at the upper left."""
    W, H, R = 150, 236, 56

    def __init__(self, b, x, y, sockel=False):
        W, H, R = self.W, self.H, self.R
        if sockel:
            b.rect(x - 34, y - 22, W + 68, H + 44, "#3b4754", "#1d252d", 2, 6)
            b.pfad(f"M{x + W / 2 - 16},{y - 22} a16,13 0 0 0 32,0", "#1d252d", 2, "#ffffff")
        self.pin, self.y = {}, [y + 34 + R * i for i in range(4)]
        for i in range(4):
            for n, px in ((i + 1, x - 24), (8 - i, x + W + 24)):
                yy = self.y[i]
                b.rect(min(px, x) if px < x else x + W, yy - 8, 24, 16, "#c9ced3", "#7b848c", 1)
                if sockel:
                    b.rect(px - 7 if px < x else px - 7, yy - 11, 14, 22, "#d9ae45", "#8a6a14", 1, 2)
                self.pin[n] = (px, yy)
        b.rect(x, y, W, H, "#262a2e", "#0c0e10", 2, 5)
        b.pfad(f"M{x + W / 2 - 13},{y} a13,11 0 0 0 26,0", "#0c0e10", 1.5, "#4b5157")
        b.kreis(x + 24, y + 15, 6.5, "#ffd54f")
        b.text(x + W / 2, y + H / 2 - 2, "ATtiny", 16, "#e8eaec", "middle", True)
        b.text(x + W / 2, y + H / 2 + 19, "85 / 45", 16, "#e8eaec", "middle", True)
        for i in range(4):
            b.text(x + 9, self.y[i] + 6, str(i + 1), 15, "#ffd54f" if i == 0 else "#fff", bold=True)
            b.text(x + W - 9, self.y[i] + 6, str(8 - i), 15, "#fff", "end", True)


def kondensator(b, x, y, links, rechts, ort, f=1):
    """Ceramic disc capacitor hanging from its two wires. y = height of the wires,
    links/rechts = (x, colour, name) of the two connection points."""
    R, a = 33 * f, 15 * f
    cy = y + 14 * f + R
    for (px, _, _), v in ((links, -1), (rechts, 1)):
        d = f"M{px:g},{y:g} H{x + v * (a + 8 * f):g} Q{x + v * a:g},{y:g} {x + v * a:g},{y + 8 * f:g} V{cy - R * .6:g}"
        b.pfad(d, "#ffffff", 9 * f)
        b.pfad(d, "#5f676e", 5 * f)
        b.pfad(d, "#cdd3d8", 2.6 * f)
    for v in (-1, 1):  # coating runs up the wires a little
        b.pfad(f"M{x + v * a:g},{y + 15 * f:g} V{cy - R * .6:g}", "#9a6414", 11 * f, extra=' stroke-linecap="round"')
        b.pfad(f"M{x + v * a:g},{y + 15 * f:g} V{cy - R * .6:g}", "#e6a23c", 8 * f, extra=' stroke-linecap="round"')
    b.kreis(x, cy, R, "#e6a23c", "#9a6414", 2)
    b.pfad(f"M{x - R * .64:g},{cy - R * .48:g} A{R * .8:g},{R * .8:g} 0 0 1 {x - R * .2:g},{cy - R * .77:g}", "#f6cf8b", 3 * f,
           extra=' stroke-linecap="round"')
    b.text(x, cy + 8 * f, "104", 22 * f, "#3a2404", "middle", True)
    for (px, farbe, name), v in ((links, 1), (rechts, -1)):
        b.knoten(px, y, farbe, 10 * f)
        b.text(px + v * 15 * f, y - 8 * f, name, 15 * f, "#333", "start" if v > 0 else "end", True)
    b.text(x, cy + R + 24 * f, "Kondensator 100 nF (Aufdruck 104)", 17.5 * f, "#222", "middle", True)
    b.text(x, cy + R + 45 * f, f"Polung egal, dicht am {ort}", 15 * f, "#555", "middle")


def widerstand(b, x, y, senkrecht=True):
    """10 kOhm: brown, black, orange, gold."""
    L, D = 46, 16
    w, h = (D, L) if senkrecht else (L, D)
    b.rect(x - w / 2, y - h / 2, w, h, "#e3c99a", "#8a6d3b", 1.2, 6)
    for t, f in ((-13, "#6d4c2f"), (-4, "#1a1a1a"), (5, "#ef6c00"), (15, "#c9a227")):
        if senkrecht:
            b.rect(x - D / 2 + .6, y + t - 2, D - 1.2, 4.5, f)
        else:
            b.rect(x + t - 2, y - D / 2 + .6, 4.5, D - 1.2, f)


# ---------- robot controller with its bumper input ----------
class Eingang:
    """x, y = upper left corner of the board section. Pins: 1 = GND, 4 = signal.
    p11: connector P11 of the Ardumower PCB 1.4, pin 1 at the top (as in the circuit diagram)."""
    R = 46

    def __init__(self, b, x, y, w, h, p11=False):
        b.pfad(f"M{x},{y} H{x + w} V{y + h} H{x} L{x + 9},{y + h * .8:g} L{x - 7},{y + h * .6:g} L{x + 9},{y + h * .4:g} L{x - 7},{y + h * .2:g} Z",
               "#1c4b2a", 2, "#2e6b3e")
        b.text(x + w - 14, y + 26, "Ardumower PCB 1.4" if p11 else "Robotersteuerung", 14, "#e6f2e9", "end", True)
        # connector housing (P11: JST XH, 4 pins)
        if p11:
            pins = [(1, "GND", "eckiges Lötauge = Pin 1"), (2, "GND", None), (3, "Bumper rechts", "→ D38"), (4, "Bumper links", "→ D39")]
        else:
            pins = [(1, "GND", "Masse"), (4, "Bumper-Eingang", "für einen Schalter nach Masse")]
        n = len(pins) - 1
        sx, sy = x + 34, y + 62
        b.rect(sx, sy - 26, 50, n * self.R + 52, "#f3efe4", "#8d8774", 2, 4)
        b.rect(sx + 7, sy - 19, 36, n * self.R + 38, "#dcd6c4", "#a59f8b", 1, 2)
        if p11:
            b.text(sx - 4, sy + n * self.R + 48, "P11 „Bumper“", 14, "#fff", bold=True)
        self.pin = {}
        for i, (nr, s, zusatz) in enumerate(pins):
            px, py = sx + 25, sy + i * self.R
            self.pin[nr] = (px, py)
            b.rect(px - 8, py - 8, 16, 16, "#d9ae45", "#8a6a14", 1, 0 if p11 and i == 0 else 8)
            tx = sx + (78 if p11 else 62)
            if p11:
                b.text(sx + 62, py - 3, str(nr), 16, "#ffd54f", bold=True)
            b.text(tx, py - 3, s, 14, "#fff", bold=True)
            if zusatz:
                b.text(tx, py + 14, zusatz, 12.5, "#cfe3d5")


def versorgung(b, x, y, w=250):
    """Supply on the robot."""
    b.rect(x, y, w, 84, "#fff3e0", "#e65100", 2.5, 8, ' stroke-dasharray="8 5"')
    b.text(x + w / 2, y + 27, "3,3-V-Versorgung", 16, "#e65100", "middle", True)
    b.text(x + w / 2, y + 49, "vom Roboter", 16, "#e65100", "middle", True)
    b.text(x + w / 2, y + 70, "zusammen etwa 5 mA", 12.5, "#555", "middle")


# ================= pictures =================

def esp32_pins():
    g = {("LI", "3.3V"): ROT, ("RI", "GND"): SCHWARZ,
         ("RI", "IO21"): SDA, ("RI", "IO22"): SCL, ("RI", "IO17"): AUS,
         ("LI", "IO26"): RESET, ("LI", "IO18"): SCK, ("LI", "IO19"): MISO, ("LI", "IO23"): MOSI,
         ("RI", "IO16"): TEST, ("LI", "TCK"): ROT}
    b = Bild("esp32-pins", 1200, 770, "D1 mini ESP32: diese Pins werden benutzt",
             "von oben: Bauteilseite, Antenne oben. Der Aufdruck steht auf der Rückseite, dort ist alles seitenverkehrt.")
    e = Esp32(b, 382, 130, g)
    # only inner pins are used: explained in a column of their own, pointer between the rows
    for sp, d, x, liste in (("LI", -1, 215, (("IO26", "Sockel Pin 1 (Reset)"), ("IO18", "Sockel Pin 7 (SCK)"),
                                             ("IO19", "Sockel Pin 6 (MISO)"), ("IO23", "Sockel Pin 5 (MOSI)"),
                                             ("3.3V", "BMP280 VCC"), ("TCK", "Sockel Pin 8 (Strom)"))),
                            ("RI", 1, 1040, (("IO22", "BMP280 SCL"), ("IO21", "BMP280 SDA"), ("IO17", "Ausgang zum Roboter"),
                                            ("IO16", "Sockel Pin 3 (Test)"), ("GND", "Masse für alles")))):
        for n, t in liste:
            f = g[(sp, n)]
            p = e.raus(sp, n, x)
            p[0] = (p[0][0] + d * 11, p[0][1] + 11)
            b.pfad("M" + " L".join(f"{u:g},{v:g}" for u, v in p), f, 2)
            b.text(x + d * 6, p[-1][1] + 5, t, 13, "#333", "end" if d < 0 else "start")
    b.text(600, 744, "VCC ist der 5-V-Pin (vom USB). Den BMP280 dort nie anschließen.", 14, ROT, "middle", True)
    b.speichern()


def esp32_bmp280():
    g = {("LI", "3.3V"): ROT, ("RI", "GND"): SCHWARZ, ("RI", "IO21"): SDA, ("RI", "IO22"): SCL}
    b = Bild("esp32-bmp280", 1100, 826, "ESP32 mit BMP280",
             "beide Teile von oben (Bauteilseite), Pins in echter Lage")
    e = Esp32(b, 110, 130, g)
    s = Bmp280(b, 780, 150, "unten", {"VCC": ROT, "GND": SCHWARZ, "SCL": SCL, "SDA": SDA})
    b.text(912, 118, "BMP280", 18, anchor="middle", bold=True)
    b.text(912, 138, "Modul GY-BM E/P 280", 13, "#555", "middle")
    b.text(110, 104, "ESP32", 18, bold=True)
    b.text(182, 104, "D1 mini ESP32", 13, "#555")
    P = s.pin
    u = P["VCC"][1]
    # 3,3 V: around the board at the bottom
    ys = 730
    b.leitung(e.raus("LI", "3.3V", 55) + [(55, ys), (P["VCC"][0], ys), P["VCC"]], ROT)
    b.leitung(e.raus("RI", "IO22", 640) + [(640, 390), (P["SCL"][0], 390), P["SCL"]], SCL)
    b.leitung(e.raus("RI", "IO21", 605) + [(605, 432), (P["SDA"][0], 432), P["SDA"]], SDA)
    b.leitung(e.raus("RI", "GND", P["GND"][0]) + [P["GND"]], SCHWARZ)
    for n, f in (("VCC", ROT), ("GND", SCHWARZ), ("SCL", SCL), ("SDA", SDA)):
        b.ende(*P[n], f)
    for k, f in g.items():
        b.ende(*e.pin[k], f)
    b.legende(612, 582, [(ROT, "3,3 V"), (SCHWARZ, "GND (Masse)"), (SCL, "SCL: IO22"), (SDA, "SDA: IO21")])
    b.text(110, 770, "Rot: nur an 3.3V, nie an VCC. VCC am ESP32 führt 5 V und kann den Sensor zerstören.", 14, ROT, bold=True)
    b.text(110, 796, "Der Aufdruck steht bei beiden Teilen auf der Rückseite, dort ist die Reihenfolge seitenverkehrt.", 14, "#333")
    b.speichern()


def esp32_sockel():
    g = {("RI", "GND"): SCHWARZ, ("LI", "IO26"): RESET, ("LI", "IO18"): SCK, ("LI", "IO19"): MISO,
         ("LI", "IO23"): MOSI, ("RI", "IO16"): TEST, ("LI", "TCK"): ROT}
    b = Bild("esp32-attiny-sockel", 1180, 880, "ESP32 mit Sockel zum Bespielen des ATtiny",
             "von oben gesehen. Am Sockel hängt kein BMP280 und keine andere Versorgung.")
    # board on the right, socket on the left: five of seven wires leave on the left
    e = Esp32(b, 640, 150, g)
    d = Dip8(b, 190, 260, sockel=True)
    b.text(640, 128, "ESP32", 18, bold=True)
    b.text(712, 128, "D1 mini ESP32", 13, "#555")
    b.text(265, 206, "IC-Sockel DIP-8", 18, anchor="middle", bold=True)
    b.text(265, 226, "gelber Punkt = Pin 1", 13, "#555", "middle")
    pin = d.pin
    # right side of the socket: 8 VCC, 7 SCK, 6 MISO, 5 MOSI
    y26, y18, y19, y23 = (e.raus("LI", n, 0)[-1][1] for n in ("IO26", "IO18", "IO19", "IO23"))
    b.leitung([pin[7], (470, pin[7][1]), (470, y18)] + e.raus("LI", "IO18", 470)[::-1][1:], SCK)
    b.leitung([pin[6], (505, pin[6][1]), (505, y19)] + e.raus("LI", "IO19", 505)[::-1][1:], MISO)
    b.leitung([pin[5], (540, pin[5][1]), (540, y23)] + e.raus("LI", "IO23", 540)[::-1][1:], MOSI)
    # left side: 1 reset over the top, 3 test and 4 GND below and around the board
    b.leitung([pin[1], (120, pin[1][1]), (120, 120), (572, 120), (572, y26)] + e.raus("LI", "IO26", 572)[::-1][1:], RESET)
    b.leitung([pin[3], (80, pin[3][1]), (80, 762), (1158, 762)] + e.raus("RI", "IO16", 1158)[::-1], TEST)
    b.leitung([pin[4], (110, pin[4][1]), (110, 738), (1136, 738)] + e.raus("RI", "GND", 1136)[::-1], SCHWARZ)
    # supply, 100 nF between the wires of pin 8 and pin 4
    yc = e.raus("LI", "TCK", 0)[-1][1]
    b.leitung([pin[8], (435, pin[8][1]), (435, yc)] + e.raus("LI", "TCK", 435)[::-1][1:], ROT)
    kondensator(b, 290, 540, (110, SCHWARZ, "GND"), (435, ROT, "VCC"), "Sockel", .9)
    for n, f in ((1, RESET), (3, TEST), (4, SCHWARZ), (5, MOSI), (6, MISO), (7, SCK), (8, ROT)):
        b.ende(*pin[n], f)
    for k, f in g.items():
        b.ende(*e.pin[k], f)
    b.legende(60, 802, [(ROT, "TCK (IO13) → Pin 8 (VCC)"), (SCHWARZ, "GND → Pin 4 (GND)"),
                        (RESET, "IO26 → Pin 1 (Reset)"), (TEST, "IO16 → Pin 3 (Funktionstest)"),
                        (SCK, "IO18 → Pin 7 (SCK)"), (MISO, "IO19 → Pin 6 (MISO)"), (MOSI, "IO23 → Pin 5 (MOSI)")], 285, 2)
    b.speichern()


def esp32_eingang(p11=False):
    g = {("RI", "GND"): SCHWARZ, ("RI", "IO17"): AUS}
    b = Bild("esp32-p11" if p11 else "esp32-eingang", 1160, 830,
             "ESP32 am Bumper-Stecker P11 (Ardumower PCB 1.4)" if p11 else "ESP32 am Bumper-Eingang des Roboters",
             "ESP32 von oben (Bauteilseite). Der BMP280 bleibt angeschlossen, hier ist er weggelassen.")
    e = Esp32(b, 90, 140, g)
    b.text(90, 116, "ESP32", 18, bold=True)
    b.text(162, 116, "D1 mini ESP32", 13, "#555")
    p = Eingang(b, 790, 150, 330, 280 if p11 else 160, p11)
    b.leitung(e.raus("RI", "GND", 588) + [(588, p.pin[1][1]), p.pin[1]], SCHWARZ)
    b.leitung(e.raus("RI", "IO17", 640) + [(640, p.pin[4][1]), p.pin[4]], AUS)
    b.ende(*e.pin[("RI", "GND")], SCHWARZ)
    b.ende(*e.pin[("RI", "IO17")], AUS)
    b.ende(*p.pin[1], SCHWARZ)
    b.ende(*p.pin[4], AUS)
    # USB cable
    ux = e.x + (369 - 5) * .6
    b.pfad(f"M{ux},{e.y + 566} V742", "#555", 9, extra=' stroke-linecap="round"')
    b.rect(ux - 72, 738, 144, 34, "#e8ebee", "#7b848c", 1.5, 6)
    b.text(ux, 760, "USB-Powerbank", 13, "#333", "middle", True)
    if p11:
        b.kasten(610, 470, 510, ["Strom bekommt der ESP32 beim Testen über USB.",
                                 "Von P11 geht das nicht: Dort liegen nur Masse und Signal."], "P11 liefert keinen Strom")
        b.legende(610, 616, [(AUS, "Ausgang: IO17 → P11 Pin 4 (links)"), (SCHWARZ, "Masse: GND → P11 Pin 1 oder 2")])
        b.text(610, 704, "Für rechts statt links: grün an Pin 3.", 14, "#333")
        b.text(610, 728, "Vorher messen: Pin 4 gegen Pin 1 ca. 3,3 V", 14, ROT, bold=True)
        b.text(610, 748, "(Mäher an, nichts eingesteckt).", 14, ROT, bold=True)
        b.text(610, 786, "Lage von Pin 1 auf der Platine am Aufdruck prüfen,", 13, "#555")
        b.text(610, 804, "gezeichnet ist die Reihenfolge aus dem Schaltplan.", 13, "#555")
    else:
        b.kasten(610, 470, 510, ["Strom bekommt der ESP32 beim Testen über USB.",
                                 "Zum Roboter gehen nur Masse und Signal."], "Nur zwei Leitungen")
        b.legende(610, 616, [(AUS, "Ausgang: IO17 → Bumper-Eingang"), (SCHWARZ, "Masse: GND → GND des Roboters")])
        b.text(610, 716, "Vorher messen: Bumper-Eingang gegen GND höchstens 3,3 V", 14, ROT, bold=True)
        b.text(610, 736, "(Roboter an, nichts eingesteckt).", 14, ROT, bold=True)
    b.speichern()


def gesamt():
    """Everything the ESP32 is connected to, on one page."""
    g = {("LI", "3.3V"): ROT, ("RI", "GND"): SCHWARZ, ("RI", "IO22"): SCL, ("RI", "IO21"): SDA,
         ("RI", "IO17"): AUS, ("RI", "IO16"): TEST, ("LI", "IO26"): RESET, ("LI", "IO18"): SCK,
         ("LI", "IO19"): MISO, ("LI", "IO23"): MOSI, ("LI", "TCK"): PIN8}
    b = Bild("gesamt", 1560, 1542, "Gesamtbild: alle Leitungen am ESP32",
             "Alles von oben gesehen (Bauteilseite). Gebraucht werden nur die beiden inneren Pinreihen.", 32)

    def L(punkte, farbe):
        b.leitung(punkte, farbe, sw=6)

    e = Esp32(b, 560, 280, g, 18)
    b.text(777, 240, "D1 mini ESP32", 24, anchor="middle", bold=True)
    b.text(777, 265, "Antenne oben, USB unten", 17, "#555", "middle")
    y = {n: e.raus(sp, n, 0)[-1][1] for sp, n in g}

    # socket: pin 5 at the height of IO23
    d = Dip8(b, 180, y["IO23"] - 34 - 3 * Dip8.R, sockel=True)
    P = d.pin
    b.text(255, 302, "ATtiny-Sockel DIP-8", 24, anchor="middle", bold=True)
    b.text(255, 329, "gelber Punkt = Pin 1", 17, "#555", "middle")
    # sensor: pin row just above the wires to IO22 and IO21
    s = Bmp280(b, 1150, 202, "unten", {"VCC": ROT, "GND": SCHWARZ, "SCL": SCL, "SDA": SDA}, f=1.15, size=16)
    S = s.pin
    b.text(1302, 168, "BMP280", 24, anchor="middle", bold=True)
    b.text(1302, 191, "Modul GY-BM E/P 280", 17, "#555", "middle")
    # bumper output, not connected yet
    bx, by = 1140, 690
    b.rect(bx, by, 330, 142, "#eef7ee", AUS, 2.5, 10, ' stroke-dasharray="9 6"')
    b.text(bx + 165, by + 31, "zum Bumper-Eingang am Roboter", 17, "#1b5e20", "middle", True)
    b.text(bx + 236, by + 90, "(erst später)", 20, "#1b5e20", "middle", True)
    aus, masse = (bx + 24, by + 65), (bx + 24, by + 111)
    b.text(bx + 44, by + 71, "Signal", 18, "#222", bold=True)
    b.text(bx + 44, by + 117, "GND", 18, "#222", bold=True)

    # 3.3 V pin header, not connected yet; source on the mower still open
    b.rect(104, 812, 392, 116, "#fff3e0", ROT, 2.5, 10, ' stroke-dasharray="9 6"')
    b.text(120, 843, "Stromversorgung 3,3 V", 19, ROT, bold=True)
    b.text(120, 870, "(später, statt USB)", 18, "#222", bold=True)
    b.text(120, 894, "2-polige Stiftleiste,", 16, "#555")
    b.text(120, 915, "vom Roboter bereitgestellt", 16, "#555")
    plus, minus = (466, 848), (466, 892)
    b.rect(446, 826, 40, 88, "#262a2e", "#0c0e10", 2, 4)
    b.text(438, 854, "3,3 V", 18, "#222", "end", True)
    b.text(438, 898, "GND", 18, "#222", "end", True)

    # socket, right side: 7, 6, 5 straight across, 8 down to TCK
    for p, n, x in ((7, "IO18", 480), (6, "IO19", 510), (5, "IO23", 540)):
        L([P[p], (x, P[p][1])] + e.raus("LI", n, x)[::-1], (SCK, MISO, MOSI)[7 - p])
    L([P[8], (450, P[8][1])] + e.raus("LI", "TCK", 450)[::-1], PIN8)
    # left side: 1 over the top, 3 and 4 below the board
    L([P[1], (80, P[1][1]), (80, 240), (530, 240)] + e.raus("LI", "IO26", 530)[::-1], RESET)
    L([P[3], (48, P[3][1]), (48, 974), (1056, 974)] + e.raus("RI", "IO16", 1056)[::-1], TEST)
    # sensor data and bumper signal
    L(e.raus("RI", "IO22", S["SCL"][0]) + [S["SCL"]], SCL)
    L(e.raus("RI", "IO21", S["SDA"][0]) + [S["SDA"]], SDA)
    L(e.raus("RI", "IO17", 1108) + [(1108, aus[1]), aus], AUS)
    # ground: everything meets at the inner right GND pin
    yg = y["GND"]
    L([P[4], (80, P[4][1]), (80, 946), (1028, 946), (1028, yg)], SCHWARZ)
    L(e.raus("RI", "GND", 1082) + [(1082, 946), (1518, 946), (1518, 110), (1084, 110), (1084, 457),
                                    (S["GND"][0], 457), S["GND"]], SCHWARZ)
    L([(1082, masse[1]), masse], SCHWARZ)
    b.knoten(1028, yg, SCHWARZ, 8)
    b.knoten(1082, masse[1], SCHWARZ, 8)
    # 100 nF between the wires of pin 8 and pin 4
    kondensator(b, 285, 662, (80, SCHWARZ, "GND"), (450, PIN8, "VCC"), "Sockel")
    # 3.3 V below everything, then around the sensor to its first pin
    L(e.raus("LI", "3.3V", 528) + [(528, 1004), (1492, 1004), (1492, 136), (1112, 136), (1112, 436),
                                      (S["VCC"][0], 436), S["VCC"]], ROT)
    # pin header: onto the 3.3 V wire and onto the common ground
    L([plus, (528, plus[1])], ROT)
    L([minus, (508, minus[1]), (508, 946)], SCHWARZ)
    b.knoten(528, plus[1], ROT, 8)
    b.knoten(508, 946, SCHWARZ, 8)

    for n, f in ((1, RESET), (3, TEST), (4, SCHWARZ), (5, MOSI), (6, MISO), (7, SCK), (8, PIN8)):
        b.ende(*P[n], f)
    for n, t in ((1, "Reset"), (3, "Test"), (4, "GND"), (5, "MOSI"), (6, "MISO"), (7, "SCK"), (8, "VCC")):
        b.text(P[n][0] + (-15 if n < 5 else 15), P[n][1] - 9, t, 17, "#333", "end" if n < 5 else "start", True)
    for n, f in (("VCC", ROT), ("GND", SCHWARZ), ("SCL", SCL), ("SDA", SDA)):
        b.ende(*S[n], f)
    b.ende(*aus, AUS)
    b.ende(*masse, SCHWARZ)
    b.ende(*plus, ROT)
    b.ende(*minus, SCHWARZ)
    for k, f in g.items():
        b.ende(*e.pin[k], f)
    # the 5 V pin
    vx, vy = e.pin[("RI", "VCC")]
    b.pfad(f"M{vx - 9:g},{vy - 9:g} l18,18 m0,-18 l-18,18", ROT, 5, extra=' stroke-linecap="round"')
    b.rect(vx - 134, vy - 14, 116, 28, "#ffeb3b", ROT, 2.5, 5)
    b.text(vx - 76, vy + 6.5, "VCC = 5 V!", 18, ROT, "middle", True)

    # legend, one column per part
    def spalte(x, titel, zeilen, y=1068):
        b.text(x, y, titel, 22, bold=True)
        for i, (f, t) in enumerate(zeilen):
            yy = y + 37 + 34 * i
            b.pfad(f"M{x},{yy - 7} h44", f, 8)
            b.text(x + 58, yy, t, 20, "#222")
    b.pfad("M40,1032 H1520", "#d0d0d0", 1.5)
    spalte(48, "ESP32 → BMP280", [(ROT, "3.3V → VCC"), (SCHWARZ, "GND → GND"), (SCL, "IO22 → SCL"), (SDA, "IO21 → SDA")])
    spalte(48, "Stiftleiste → ESP32 (später)", [(ROT, "3,3 V → 3.3V"), (SCHWARZ, "GND → GND")], 1258)
    spalte(480, "ESP32 → ATtiny-Sockel", [
        (RESET, "IO26 → Pin 1 (Reset)"), (TEST, "IO16 → Pin 3 (Test)"), (SCHWARZ, "GND → Pin 4 (GND)"),
        (MOSI, "IO23 → Pin 5 (MOSI)"), (MISO, "IO19 → Pin 6 (MISO)"), (SCK, "IO18 → Pin 7 (SCK)"),
        (PIN8, "IO13, Aufdruck TCK → Pin 8 (VCC)")])
    spalte(980, "ESP32 → Bumper-Eingang (später)", [(AUS, "IO17 → Signal"), (SCHWARZ, "GND → GND")])
    b.kreis(1002, 1248, 8, SCHWARZ)
    b.text(1038, 1255, "Punkt: Leitungen verbunden", 20, "#444")
    b.pfad("M991,1282 h7 M1006,1282 h7 M1002,1271 v22", SCHWARZ, 4)
    b.text(1038, 1289, "Lücke: nicht verbunden", 20, "#444")

    def achtung(x, titel, zeilen):
        b.rect(x, 1368, 722, 136, "#fff3e0", ROT, 3, 10)
        b.text(x + 20, 1405, titel, 22, ROT, bold=True)
        for i, z in enumerate(zeilen):
            b.text(x + 20, 1443 + 32 * i, z, 20, "#222")
    achtung(48, "USB und Stiftleiste nie gleichzeitig anschließen!",
            ["Vor dem Einstecken immer erst das andere abziehen.", "An die Stiftleiste nur 3,3 V anlegen, keine 5 V."])
    achtung(790, "„VCC“ am ESP32 führt 5 V!",
            ["Nicht für den BMP280 benutzen, er verträgt nur 3,3 V.", "Sein Pin VCC kommt an den Pin 3.3V des ESP32 (innen links)."])
    b.speichern()


def attiny_eingang():
    b = Bild("attiny-eingang", 1240, 890, "ATtiny mit BMP280 am Bumper-Eingang des Roboters",
             "alles von oben (Bauteilseite), so kommt es später in den Roboter")
    s = Bmp280(b, 70, 330, "oben", {"VCC": ROT, "GND": SCHWARZ, "SCL": SCL, "SDA": SDA})
    s_x = s.pin
    # The chip is drawn with pin 1 at the upper left as in reality; SDA/SCL leave to the right.
    d = Dip8(b, 510, 300)
    P = d.pin
    p = Eingang(b, 885, 440, 320, 160)
    yr, yg = 170, 700   # supply rails
    b.text(202, 552, "BMP280", 18, anchor="middle", bold=True)
    b.text(202, 572, "Modul GY-BM E/P 280", 13, "#555", "middle")
    b.text(585, 284, "gelber Punkt = Pin 1", 13, "#555", "middle")

    versorgung(b, 920, 96)
    b.leitung([(918, yr), (s_x["VCC"][0], yr), s_x["VCC"]], ROT)
    # ground rail: from the sensor around its left side
    b.leitung([s_x["GND"], (s_x["GND"][0], 290), (40, 290), (40, yg), (825, yg), (825, p.pin[1][1]), p.pin[1]], SCHWARZ)
    # VCC pin 8, 100 nF, GND pin 4
    b.leitung([P[8], (795, P[8][1]), (795, yr)], ROT)
    b.knoten(795, yr, ROT)
    b.leitung([P[4], (430, P[4][1]), (430, yg)], SCHWARZ)
    b.knoten(430, yg, SCHWARZ)
    # reset with 10 kOhm
    b.leitung([P[1], (430, P[1][1]), (430, yr)], RESET)
    b.knoten(430, yr, ROT)
    widerstand(b, 430, 282)
    b.text(446, 280, "10 kΩ", 13.5, "#333", bold=True)
    # SDA pin 5, SCL pin 7: over the top between chip and rail
    b.leitung([P[7], (770, P[7][1]), (770, 205), (s_x["SCL"][0], 205), s_x["SCL"]], SCL)
    b.leitung([P[5], (745, P[5][1]), (745, 235), (s_x["SDA"][0], 235), s_x["SDA"]], SDA)
    # capacitor between pin 8 and pin 4
    b.leitung([(795, P[8][1]), (795, 560)], ROT)
    b.knoten(795, P[8][1], ROT)
    kondensator(b, 612, 560, (430, SCHWARZ, "GND"), (795, ROT, "VCC"), "Chip", .88)
    # output pin 3
    b.leitung([P[3], (395, P[3][1]), (395, 740), (850, 740), (850, p.pin[4][1]), p.pin[4]], AUS)
    for n, f in ((1, RESET), (3, AUS), (4, SCHWARZ), (5, SDA), (7, SCL), (8, ROT)):
        b.ende(*P[n], f)
    for n, f in (("VCC", ROT), ("GND", SCHWARZ), ("SCL", SCL), ("SDA", SDA)):
        b.ende(*s_x[n], f)
    b.ende(*p.pin[1], SCHWARZ)
    b.ende(*p.pin[4], AUS)
    b.legende(70, 786, [(ROT, "3,3 V vom Roboter"), (SCHWARZ, "GND (Masse)"),
                        (SCL, "SCL: Pin 7"), (SDA, "SDA: Pin 5"),
                        (AUS, "Ausgang: Pin 3"), (RESET, "Reset: Pin 1 über 10 kΩ an 3,3 V")], 260, 2)
    b.text(70, 866, "Punkt = Leitungen verbunden. Vorher messen: Bumper-Eingang gegen GND höchstens 3,3 V.", 13.5, "#333")
    b.speichern()


def prinzip():
    b = Bild("prinzip", 1100, 640, "So funktioniert der Luftschlauch-Bumper")

    def reihe(y, gedrueckt):
        farbe = "#c62828" if gedrueckt else "#1a7f37"
        b.text(50, y - 62, "Stoß: Schlauch eingedrückt" if gedrueckt else "Frei: nichts berührt", 17, farbe, bold=True)
        # hose
        x0, x1, r = 90, 640, 26
        if gedrueckt:
            oben = f"M{x0},{y - r} H270 C310,{y - r} 320,{y + 8} 350,{y + 8} C380,{y + 8} 390,{y - r} 430,{y - r} H{x1}"
        else:
            oben = f"M{x0},{y - r} H{x1}"
        luft = "#ffcdd2" if gedrueckt else "#dbeafe"
        b.pfad(oben + f" V{y + r} H{x0} Z", "none", 0, luft)
        b.pfad(oben, "#37474f", 9)
        b.pfad(f"M{x0},{y + r} H{x1}", "#37474f", 9)
        # plug
        b.rect(62, y - r - 4, 46, 2 * r + 8, "#8d6e63", "#5d4037", 1.5, 4)
        # chamber with nipple
        b.rect(640, y - 13, 50, 26, luft)
        b.pfad(f"M610,{y - 17} H690 V{y - 60} H850 V{y + 60} H690 V{y + 17} H610", "#546e7a", 9, luft, ' stroke-linejoin="round"')
        b.rect(610, y - 12, 90, 24, luft)
        # sensor in the chamber
        b.rect(750, y + 34, 80, 12, "#6a1b6e", "#3c0f40", 1, 2)
        b.rect(776, y + 18, 28, 16, "#cfd4d8", "#7b848c", 1, 2)
        n = [(150, -8), (190, 9), (235, -5), (280, 10), (330, 17), (400, 12), (450, -7), (500, 8), (550, -9), (595, 5), (720, -28), (745, 5), (775, -35), (815, -12), (715, 30), (825, -42)]
        if gedrueckt:
            n = [q for q in n if q[0] not in (330,)] + [(170, 10), (215, -10), (258, 0), (420, 0), (475, 0), (525, -8), (575, 9), (735, -14), (760, -22), (795, -4), (722, 12), (830, 10), (470, 14), (130, 2), (790, -44)]
        for px, dy in n:
            b.kreis(px, y + dy, 3.4, "#e57373" if gedrueckt else "#64b5f6")
        if gedrueckt:
            b.pfad(f"M350,{y - 78} V{y - 20}", "#c62828", 7)
            b.add(f'<path d="M334,{y - 26} L350,{y - 4} L366,{y - 26} Z" fill="#c62828"/>')
            b.text(374, y - 58, "Hindernis", 14, "#c62828", bold=True)
        # signal
        b.pfad(f"M854,{y} H900", "#90a4ae", 3, extra=' stroke-dasharray="6 5"')
        b.rect(904, y - 42, 150, 84, "#fff", farbe, 2.5, 8)
        b.text(979, y - 14, "Druck steigt" if gedrueckt else "Druck ruhig", 15, "#333", "middle", True)
        b.text(979, y + 9, "ausgelöst" if gedrueckt else "frei", 17, farbe, "middle", True)
        b.text(979, y + 30, "Ausgang an Masse" if gedrueckt else "Ausgang offen", 12.5, "#555", "middle")

    reihe(180, False)
    for x, s, a in ((85, "geschlossen", "middle"), (365, "weicher Schlauch, luftdicht", "middle"), (770, "dichter Platz für den BMP280", "middle")):
        b.text(x, 266, s, 14, "#333", a, True)
    b.text(770, 285, "(Drucksensor)", 13, "#555", "middle")
    reihe(420, True)
    b.text(50, 536, "1.", 15, bold=True)
    b.text(74, 536, "Der Schlauch schließt eine feste Menge Luft ein.", 15, "#333")
    b.text(50, 562, "2.", 15, bold=True)
    b.text(74, 562, "Ein Stoß drückt den Schlauch zusammen, der Druck steigt überall im Schlauch – egal wo er getroffen wird.", 15, "#333")
    b.text(50, 588, "3.", 15, bold=True)
    b.text(74, 588, "Steigt der Druck schnell genug an, zieht der BaroBumper den Bumper-Eingang nach Masse, wie ein Schalter.", 15, "#333")
    b.text(550, 620, "Schema, nicht maßstäblich", 12, "#777", "middle")
    b.speichern()


def uebersicht():
    b = Bild("uebersicht", 1100, 440, "Vom Basteltisch in den Roboter")
    b.add('<defs><marker id="s" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="5" markerHeight="5" orient="auto">'
          '<path d="M0,0 L10,5 L0,10 Z" fill="#444"/></marker></defs>')
    b.rect(20, 66, 690, 250, "#edf4fc", "#bcd3ec", 1, 12)
    b.text(38, 92, "auf dem Tisch", 14, "#2b6a9e", bold=True)
    b.rect(730, 66, 350, 250, "#eef7ee", "#bfdcc2", 1, 12)
    b.text(748, 92, "am Roboter", 14, "#2e7d32", bold=True)

    def karte(x, w, farbe, t, z):
        b.rect(x, 108, w, 188, "#fff", farbe, 2.5, 10)
        b.text(x + w / 2, 218, t, 16, anchor="middle", bold=True)
        for i, s in enumerate(z):
            b.text(x + w / 2, 242 + 19 * i, s, 13.5, "#555", "middle")
    karte(40, 290, "#1f5a85", "1. Ausprobieren und lernen", ["ESP32 + BMP280 + Schlauch", "Handy zeigt den Druck,", "mehrmals drücken = Schwelle"])
    karte(400, 290, "#7b1fa2", "2. ATtiny bespielen", ["Chip in den Sockel am ESP32,", "ein Knopf schreibt Firmware", "und gelernte Werte"])
    karte(760, 290, "#2e7d32", "3. Einbauen", ["ATtiny + BMP280 im Roboter,", "Ausgang am Bumper-Eingang.", "Der ESP32 wird frei."])
    for x in (334, 694):
        b.pfad(f"M{x},202 H{x + 58}", "#444", 4, extra=' marker-end="url(#s)"')

    def chip(cx, cy, w, h, f, n):
        for i in range(n):
            xx = cx - w / 2 + w * (i + .5) / n
            b.pfad(f"M{xx:g},{cy - h / 2 - 7} V{cy + h / 2 + 7}", "#8d959c", 4)
        b.rect(cx - w / 2, cy - h / 2, w, h, f, rx=4)
    # 1: phone and ESP32
    chip(140, 156, 64, 44, "#1f5a85", 6)
    b.rect(122, 142, 36, 26, "#d3d8dd", rx=2)
    b.rect(215, 122, 40, 70, "#333", rx=6)
    b.rect(219, 129, 32, 54, "#fff", rx=2)
    b.pfad("M221,166 H229 L234,142 L239,166 H249", "#1f6feb", 2.4)
    b.pfad("M176,148 q10,8 0,18 M186,141 q17,15 0,32", "#1f6feb", 3)
    # 2: chip in socket
    b.rect(490, 128, 110, 60, "#3b4754", rx=4)
    chip(545, 158, 76, 34, "#262a2e", 4)
    b.kreis(516, 168, 4, "#ffd54f")
    # 3: robot with hose
    b.pfad("M840,186 V160 Q840,128 885,128 H930 Q968,128 968,186 Z", "#1c4b2a", 2, "#4caf50")
    b.kreis(866, 186, 13, "#333")
    b.kreis(944, 186, 9, "#333")
    b.pfad("M974,134 Q986,160 974,190", "#37474f", 9, extra=' stroke-linecap="round"')
    b.kasten(20, 334, 1060, ["Prototyp: Der Tischversuch mit ESP32 und BMP280 läuft.",
                                 "Noch nicht getestet: fertiger Schlauch, am Roboter, ATtiny ohne ESP32."], "Stand")
    b.speichern()


if __name__ == "__main__":
    for englisch in (False, True):
        for f in (gesamt, esp32_pins, esp32_bmp280, esp32_sockel, esp32_eingang, attiny_eingang, prinzip, uebersicht):
            f()
        esp32_eingang(p11=True)
