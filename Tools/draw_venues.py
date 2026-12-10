"""Original stylised venue backgrounds for the Venue Simulator plugin.

These are the 'house lights down' scenes: architecture only. The plugin draws
the crowd, stage lights, screens and beams on top, animated to the tempo.
Coordinates of stages/screens here must match Source/VenueScene.cpp.
"""
import math, random, sys
import cairocffi as cairo

W, H = 1040, 420
VX = W / 2
OUT = sys.argv[1]


def surface():
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    return s, cairo.Context(s)


def vgrad(c, stops, y0=0, y1=H):
    g = cairo.LinearGradient(0, y0, 0, y1)
    for o, col in stops:
        g.add_color_stop_rgba(o, *col)
    c.set_source(g)


def poly(c, pts):
    c.move_to(*pts[0])
    for p in pts[1:]:
        c.line_to(*p)
    c.close_path()


def glow(c, x, y, r, col, a):
    g = cairo.RadialGradient(x, y, 0, x, y, r)
    g.add_color_stop_rgba(0, *col, a)
    g.add_color_stop_rgba(1, *col, 0)
    c.set_source(g)
    c.arc(x, y, r, 0, 2 * math.pi)
    c.fill()


def panel(c, x, y, w, h):
    c.set_source_rgb(0.05, 0.05, 0.06)
    c.rectangle(x, y, w, h)
    c.fill()
    c.set_source_rgba(1, 1, 1, 0.05)
    for i in range(int(w // 14)):
        c.rectangle(x + i * 14, y, 1, h)
        c.fill()


def vignette(c, a=0.7):
    g = cairo.RadialGradient(VX, H * 0.45, H * 0.3, VX, H * 0.45, W * 0.75)
    g.add_color_stop_rgba(0, 0, 0, 0, 0)
    g.add_color_stop_rgba(1, 0, 0, 0, a)
    c.set_source(g)
    c.paint()


def warehouse():
    s, c = surface()
    vy = 168
    vgrad(c, [(0, (0.10, 0.10, 0.11, 1)), (1, (0.05, 0.05, 0.06, 1))])
    c.paint()
    vgrad(c, [(0, (0.08, 0.08, 0.09, 1)), (1, (0.15, 0.15, 0.16, 1))], vy, H)
    poly(c, [(VX - 170, vy + 44), (VX + 170, vy + 44), (W + 200, H), (-200, H)])
    c.fill()
    c.set_source_rgba(0.35, 0.35, 0.37, 0.5)
    for i in range(14):
        t = (i / 14) ** 1.7
        y = vy - 76 - (1 - t) * (vy - 86)
        half = 170 + (1 - t) * (W * 0.7)
        c.set_line_width(1 + (1 - t) * 5)
        c.move_to(VX - half, y)
        c.line_to(VX + half, y)
        c.stroke()
    c.set_line_width(2)
    for k in (-1, 1):
        for off in (0, 1):
            c.move_to(VX + k * (170 + off * 40), vy - 76)
            c.line_to(VX + k * (W * 0.9 + off * 300), -40)
            c.stroke()
    for i in range(7):
        t = (i / 7) ** 1.6
        for k in (-1, 1):
            x = VX + k * (190 + (1 - t) * W * 0.55)
            w = 6 + (1 - t) * 38
            top = vy - 76 - (1 - t) * vy
            bot = vy + 44 + (1 - t) * (H - vy)
            vgrad(c, [(0, (0.20, 0.20, 0.21, 1)), (1, (0.11, 0.11, 0.12, 1))], top, bot)
            c.rectangle(x - w / 2, top, w, bot - top)
            c.fill()
    glow(c, VX, vy, 300, (0.5, 0.5, 0.55), 0.10)
    panel(c, 400, 108, 240, 88)                       # LED wall
    c.set_source_rgb(0.03, 0.03, 0.035)
    c.rectangle(350, 196, 340, 18)                    # DJ deck
    c.fill()
    vignette(c)
    return s


def basement():
    s, c = surface()
    vy = 202
    vgrad(c, [(0, (0.07, 0.05, 0.05, 1)), (1, (0.03, 0.02, 0.02, 1))])
    c.paint()
    for i in range(6):
        t = (i / 6) ** 1.4
        half = 135 + (1 - t) * W * 0.62
        top = vy - 66 - (1 - t) * (vy + 30) * 0.55
        bot = vy + 66 + (1 - t) * (H - vy)
        c.set_source_rgba(0.30 - 0.2 * t, 0.17 - 0.11 * t, 0.13 - 0.08 * t, 1)
        c.set_line_width(8 + (1 - t) * 32)
        c.move_to(VX - half, bot)
        c.line_to(VX - half, top + half * 0.35)
        c.curve_to(VX - half, top - 10, VX + half, top - 10, VX + half, top + half * 0.35)
        c.line_to(VX + half, bot)
        c.stroke()
    c.set_source_rgba(0, 0, 0, 0.35)
    for y in range(0, H, 14):
        for k in (-1, 1):
            x0 = VX + k * (135 + W * 0.62) - 24
            c.rectangle(x0 + (y // 14 % 2) * 10, y, 48, 1.5)
            c.fill()
    glow(c, VX, vy + 10, 240, (0.6, 0.5, 0.45), 0.10)
    c.set_source_rgb(0.02, 0.015, 0.015)
    c.rectangle(440, 207, 160, 44)                    # DJ booth
    c.fill()
    c.set_source_rgb(0.25, 0.2, 0.18)
    c.rectangle(440, 207, 160, 2)
    c.fill()
    c.set_source_rgba(0.3, 0.3, 0.3, 1)
    c.move_to(VX, 0)
    c.line_to(VX, 122)
    c.set_line_width(1)
    c.stroke()
    vignette(c, 0.8)
    return s


def hall():
    s, c = surface()
    vy = 218
    vgrad(c, [(0, (0.04, 0.05, 0.08, 1)), (1, (0.02, 0.02, 0.03, 1))])
    c.paint()
    for i in range(9):
        t = (i / 9) ** 1.5
        for k in (-1, 1):
            x = VX + k * (100 + (1 - t) * W * 0.5)
            w = 8 + (1 - t) * 44
            top = 22 + t * 66
            hgt = 55 + (1 - t) * 44
            vgrad(c, [(0, (0.30, 0.38, 0.6, 0.7)), (1, (0.08, 0.12, 0.25, 0.25))], top, top + hgt)
            c.rectangle(x - w / 2, top, w, hgt)
            c.fill()
            c.set_source_rgba(0, 0, 0, 0.6)
            c.rectangle(x - 1, top, 2, hgt)
            c.fill()
    for i in range(8):
        t = (i / 8) ** 1.5
        for k in (-1, 1):
            x = VX + k * (120 + (1 - t) * W * 0.55)
            w = 4 + (1 - t) * 20
            c.set_source_rgb(0.13, 0.14, 0.16)
            c.rectangle(x - w / 2, 0, w, vy + 66 + (1 - t) * (H - vy))
            c.fill()
    c.set_source_rgba(0.2, 0.22, 0.25, 0.8)
    for i in range(6):
        y = 12 + i * 24
        c.set_line_width(2 + (5 - i) * 0.6)
        c.move_to(0, y)
        c.line_to(W, y)
        c.stroke()
    for xx in (230, 430, 610, 810):                   # strobe fixtures on the gantry
        c.set_source_rgb(0.25, 0.25, 0.28)
        c.rectangle(xx - 10, 0, 20, 8)
        c.fill()
    glow(c, VX, vy, 240, (0.4, 0.45, 0.6), 0.10)
    c.set_source_rgb(0.02, 0.02, 0.03)
    c.rectangle(390, 228, 260, 30)                    # stage
    c.fill()
    vignette(c)
    return s


def festival():
    s, c = surface()
    vy = 210
    vgrad(c, [(0, (0.02, 0.02, 0.07, 1)), (0.7, (0.07, 0.04, 0.12, 1)), (1, (0.12, 0.06, 0.10, 1))], 0, vy + 44)
    c.paint()
    rnd = random.Random(8)
    for _ in range(170):
        c.set_source_rgba(1, 1, 1, rnd.uniform(0.2, 0.8))
        c.arc(rnd.uniform(0, W), rnd.uniform(0, vy - 50), rnd.uniform(0.4, 1.2), 0, 2 * math.pi)
        c.fill()
    c.set_source_rgb(0.04, 0.04, 0.06)
    poly(c, [(VX - 290, vy - 74), (VX + 290, vy - 74), (VX + 256, vy - 112), (VX - 256, vy - 112)])
    c.fill()
    c.set_source_rgb(0.06, 0.06, 0.08)
    for k in (-1, 1):
        c.rectangle(VX + k * 280 - 9, vy - 112, 18, 160)
        c.fill()
    panel(c, 300, 140, 440, 76)                       # main screen
    panel(c, 140, 134, 100, 60)                       # side screens
    panel(c, 800, 134, 100, 60)
    c.set_source_rgb(0.02, 0.02, 0.03)
    c.rectangle(VX - 290, vy + 6, 580, 40)
    c.fill()
    vgrad(c, [(0, (0.05, 0.04, 0.06, 1)), (1, (0.02, 0.02, 0.02, 1))], vy + 44, H)
    c.rectangle(0, vy + 44, W, H)
    c.fill()
    vignette(c, 0.55)
    return s


def phone():
    s, c = surface()
    vgrad(c, [(0, (0.09, 0.08, 0.10, 1)), (1, (0.04, 0.035, 0.04, 1))])
    c.paint()
    # table
    vgrad(c, [(0, (0.16, 0.11, 0.08, 1)), (1, (0.07, 0.05, 0.04, 1))], 250, H)
    poly(c, [(0, 250), (W, 250), (W, H), (0, H)])
    c.fill()
    # phone standing upright, screen at (448, 62, 144, 290) is lit by the plugin
    def rrect(x, y, w, h, r):
        c.new_sub_path()
        c.arc(x + w - r, y + r, r, -math.pi / 2, 0)
        c.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
        c.arc(x + r, y + h - r, r, math.pi / 2, math.pi)
        c.arc(x + r, y + r, r, math.pi, 1.5 * math.pi)
        c.close_path()
    c.set_source_rgba(0, 0, 0, 0.5)
    rrect(446, 54, 164, 330, 22)
    c.fill()
    c.set_source_rgb(0.10, 0.10, 0.11)
    rrect(436, 44, 168, 330, 22)
    c.fill()
    c.set_source_rgb(0.02, 0.02, 0.03)
    rrect(448, 62, 144, 290, 10)
    c.fill()
    c.set_source_rgb(0.01, 0.01, 0.01)
    for i in range(7):
        c.arc(490 + i * 10, 364, 2.0, 0, 2 * math.pi)
        c.fill()
    vignette(c, 0.6)
    return s


def car():
    s, c = surface()
    # night road through the windscreen
    vgrad(c, [(0, (0.02, 0.03, 0.07, 1)), (1, (0.06, 0.06, 0.1, 1))], 0, 200)
    c.paint()
    c.set_source_rgb(0.05, 0.05, 0.06)
    poly(c, [(VX - 18, 170), (VX + 18, 170), (W * 0.85, 300), (W * 0.15, 300)])
    c.fill()
    c.set_source_rgba(1, 0.95, 0.7, 0.6)
    for i in range(6):
        t = i / 6
        y = 175 + t * t * 120
        c.rectangle(VX - 1 - t * 3, y, 2 + t * 6, 4 + t * 10)
        c.fill()
    glow(c, VX - 60, 168, 18, (1, 0.2, 0.2), 0.6)
    glow(c, VX - 40, 168, 18, (1, 0.2, 0.2), 0.6)
    # windscreen frame + dashboard
    c.set_source_rgb(0.03, 0.03, 0.035)
    poly(c, [(0, 0), (W, 0), (W, 40), (0, 40)])
    c.fill()
    poly(c, [(0, 0), (90, 0), (220, 300), (0, 300)])
    c.fill()
    poly(c, [(W, 0), (W - 90, 0), (W - 220, 300), (W, 300)])
    c.fill()
    vgrad(c, [(0, (0.08, 0.08, 0.09, 1)), (1, (0.02, 0.02, 0.025, 1))], 270, H)
    c.move_to(0, 300)
    c.curve_to(W * 0.3, 255, W * 0.7, 255, W, 300)
    c.line_to(W, H)
    c.line_to(0, H)
    c.close_path()
    c.fill()
    # steering wheel
    c.set_source_rgb(0.015, 0.015, 0.02)
    c.set_line_width(26)
    c.arc(330, 450, 150, math.pi * 1.05, math.pi * 1.95)
    c.stroke()
    # head unit
    c.set_source_rgb(0.03, 0.03, 0.04)
    c.rectangle(VX + 60, 300, 170, 60)
    c.fill()
    vignette(c, 0.5)
    return s


def laptop():
    s, c = surface()
    vgrad(c, [(0, (0.07, 0.07, 0.09, 1)), (1, (0.03, 0.03, 0.04, 1))])
    c.paint()
    vgrad(c, [(0, (0.12, 0.10, 0.09, 1)), (1, (0.05, 0.045, 0.04, 1))], 300, H)
    c.rectangle(0, 300, W, H)
    c.fill()
    # screen
    c.set_source_rgb(0.12, 0.12, 0.13)
    c.rectangle(VX - 230, 60, 460, 250)
    c.fill()
    c.set_source_rgb(0.02, 0.02, 0.03)
    c.rectangle(VX - 215, 72, 430, 226)
    c.fill()
    # fake DAW clips on screen
    rnd = random.Random(4)
    for row in range(6):
        x = VX - 205
        while x < VX + 200:
            w = rnd.uniform(30, 90)
            c.set_source_rgba(0.3, 0.3, 0.35, 0.5)
            c.rectangle(x, 92 + row * 32, min(w, VX + 205 - x), 24)
            c.fill()
            x += w + rnd.uniform(4, 30)
    # base / keyboard
    c.set_source_rgb(0.15, 0.15, 0.16)
    poly(c, [(VX - 230, 310), (VX + 230, 310), (VX + 300, 370), (VX - 300, 370)])
    c.fill()
    c.set_source_rgba(0, 0, 0, 0.35)
    for r in range(4):
        y = 318 + r * 11
        c.rectangle(VX - 200 - r * 12, y, 400 + r * 24, 6)
        c.fill()
    vignette(c, 0.6)
    return s


def bunker():
    """Derelict bunker: low raw concrete, pipes, stains, scrawls. Booth at (450,206,140,30)."""
    s, c = surface()
    vy = 200
    rnd = random.Random(13)
    vgrad(c, [(0, (0.07, 0.075, 0.07, 1)), (1, (0.03, 0.03, 0.03, 1))])
    c.paint()
    # receding wall and ceiling panels
    for i in range(10):
        t = (i / 10) ** 1.5
        half_w = 110 + (1 - t) * W * 0.6
        top = vy - 50 - (1 - t) * (vy + 20) * 0.5
        bot = vy + 50 + (1 - t) * (H - vy)
        shade = 0.05 + 0.08 * (1 - t)
        c.set_source_rgba(shade, shade * 1.05, shade, 1)
        c.set_line_width(3 + (1 - t) * 12)
        c.rectangle(VX - half_w, top, half_w * 2, bot - top)
        c.stroke()
    # stains and damp patches
    for _ in range(70):
        x, y = rnd.uniform(0, W), rnd.uniform(0, H * 0.75)
        r = rnd.uniform(10, 70)
        glow(c, x, y, r, (0.0, 0.02, 0.0), rnd.uniform(0.15, 0.4))
    # pipes along the ceiling, converging
    for k, (off, thick) in enumerate(((-160, 22), (-60, 14), (90, 18), (200, 26))):
        c.set_line_width(thick)
        c.set_source_rgba(0.13, 0.12, 0.11, 1)
        c.move_to(VX + off * 4.5, -20)
        c.line_to(VX + off * 0.6, vy - 52)
        c.stroke()
        c.set_line_width(thick * 0.25)
        c.set_source_rgba(0.25, 0.22, 0.18, 0.6)
        c.move_to(VX + off * 4.5 - thick * 0.2, -20)
        c.line_to(VX + off * 0.6 - thick * 0.05, vy - 52)
        c.stroke()
    # scrawls on the walls
    c.set_line_width(2.2)
    for _ in range(9):
        side = rnd.choice([-1, 1])
        x = VX + side * rnd.uniform(260, 470)
        y = rnd.uniform(140, 300)
        c.set_source_rgba(0.6, 0.6, 0.55, 0.10)
        c.move_to(x, y)
        for _ in range(6):
            c.rel_curve_to(rnd.uniform(-20, 20), rnd.uniform(-20, 20), rnd.uniform(-20, 30),
                           rnd.uniform(-15, 15), rnd.uniform(10, 40), rnd.uniform(-10, 10))
        c.stroke()
    # caged bulbs (off)
    for x in (300, 740):
        c.set_source_rgb(0.15, 0.14, 0.12)
        c.arc(x, 70, 7, 0, 2 * math.pi)
        c.fill()
    # floor
    vgrad(c, [(0, (0.05, 0.05, 0.05, 1)), (1, (0.09, 0.09, 0.085, 1))], vy + 40, H)
    poly(c, [(VX - 130, vy + 42), (VX + 130, vy + 42), (W + 100, H), (-100, H)])
    c.fill()
    # booth: trestle table
    c.set_source_rgb(0.02, 0.02, 0.02)
    c.rectangle(450, 206, 140, 30)
    c.fill()
    # grain over everything
    for _ in range(9000):
        a = rnd.uniform(0.02, 0.09)
        c.set_source_rgba(1, 1, 1, a) if rnd.random() < 0.5 else c.set_source_rgba(0, 0, 0, a * 2)
        c.rectangle(rnd.uniform(0, W), rnd.uniform(0, H), 1.2, 1.2)
        c.fill()
    vignette(c, 0.85)
    return s


# Pillars for the Depot (WHP-style) scene. Same formula in Source/VenueScene.cpp.
def depot_pillars():
    out = []
    for k in range(5):
        u = (1 - k / 5) ** 1.6                 # 1 = nearest, ~0 = by the stage
        off = 95 + u * 390
        w = 10 + u * 46
        top = 172 - u * 150
        bottom = 245 + u * 190
        out.append((off, w, top, bottom, u))
    return out


def depot():
    """Inspired by a huge railway-depot rave: concrete pillars marching to a bright stage."""
    s, c = surface()
    vy = 205
    rnd = random.Random(21)
    vgrad(c, [(0, (0.05, 0.05, 0.05, 1)), (0.45, (0.08, 0.09, 0.09, 1)), (1, (0.04, 0.045, 0.045, 1))])
    c.paint()
    # bright stage end and haze
    glow(c, VX, vy, 420, (0.55, 0.68, 0.64), 0.35)
    vgrad(c, [(0, (0.75, 0.85, 0.82, 0.9)), (1, (0.45, 0.55, 0.52, 0.9))], 150, 245)
    c.rectangle(395, 150, 250, 95)
    c.fill()
    glow(c, VX, 200, 160, (0.95, 1.0, 0.98), 0.55)
    # stage lamp rows
    for row, y in enumerate((156, 170)):
        for i in range(14):
            x = 405 + i * 17.5 + (row * 8)
            glow(c, x, y, 7, (1, 1, 1), 0.7)
    # roof: dark slab with longitudinal beams to the stage
    vgrad(c, [(0, (0.03, 0.03, 0.03, 1)), (1, (0.09, 0.09, 0.09, 1))], 0, 150)
    poly(c, [(0, 0), (W, 0), (VX + 125, 150), (VX - 125, 150)])
    c.fill()
    c.set_source_rgba(0.16, 0.14, 0.12, 1)
    for k in (-1, 1):
        for off in (40, 140, 260):
            c.set_line_width(5)
            c.move_to(VX + k * off * 3.2, -10)
            c.line_to(VX + k * off * 0.35, 150)
            c.stroke()
    pillars = depot_pillars()
    # cross girders between each pillar pair + lamp rows hanging from them
    for off, w, top, bottom, u in pillars:
        c.set_source_rgba(0.12, 0.11, 0.10, 1)
        c.rectangle(VX - off - w / 2, top - 8 - u * 10, 2 * off + w, 10 + u * 14)
        c.fill()
        c.set_source_rgba(0.25, 0.22, 0.18, 0.6)
        c.rectangle(VX - off - w / 2, top - 8 - u * 10, 2 * off + w, 2)
        c.fill()
        n = int(6 + u * 6)
        for i in range(n):
            x = VX - off * 0.8 + (2 * off * 0.8) * i / max(n - 1, 1)
            y = top + 8 + u * 8
            c.set_source_rgb(0.05, 0.05, 0.05)
            c.rectangle(x - 3 - u * 6, y - 4 - u * 5, 6 + u * 12, 8 + u * 10)
            c.fill()
            c.set_source_rgba(0.6, 0.65, 0.65, 0.5)
            c.rectangle(x - 2 - u * 4, y + 2 + u * 3, 4 + u * 8, 2)
            c.fill()
    # haze band
    vgrad(c, [(0, (0.6, 0.72, 0.68, 0)), (0.5, (0.6, 0.72, 0.68, 0.18)), (1, (0.6, 0.72, 0.68, 0))], 120, 330)
    c.rectangle(0, 120, W, 210)
    c.fill()
    # pillars (draw far to near)
    for off, w, top, bottom, u in reversed(pillars):
        for k in (-1, 1):
            x = VX + k * off
            vgrad(c, [(0, (0.32, 0.31, 0.29, 1)), (0.5, (0.42, 0.42, 0.40, 1)), (1, (0.18, 0.18, 0.17, 1))], top, bottom)
            c.rectangle(x - w / 2, top, w, bottom - top)
            c.fill()
            # shade on the outer face, lit inner face
            c.set_source_rgba(0, 0, 0, 0.35)
            c.rectangle(x - w / 2 if k < 0 else x, top, w / 2, bottom - top)
            c.fill()
            c.set_source_rgba(0.8, 0.9, 0.88, 0.10 + 0.15 * (1 - u))
            inner = x + w / 2 - 2 if k < 0 else x - w / 2
            c.rectangle(inner, top, 2, bottom - top)
            c.fill()
            # fixture bracket where pillar meets roof
            c.set_source_rgb(0.06, 0.06, 0.06)
            fx = x + k * -1 * (w / 2 + 4 + u * 6)
            c.rectangle(fx - 5 - u * 7, top + 2, 10 + u * 14, 8 + u * 10)
            c.fill()
    # hanging line-array speakers
    for x, y, w, h in ((118, 92, 72, 84), (850, 92, 72, 84), (300, 186, 28, 40), (712, 186, 28, 40)):
        c.set_source_rgb(0.03, 0.03, 0.035)
        c.rectangle(x, y, w, h)
        c.fill()
        c.set_source_rgba(0.2, 0.2, 0.22, 0.6)
        for i in range(1, 6):
            c.rectangle(x, y + h * i / 6, w, 1)
            c.fill()
        c.set_source_rgb(0.04, 0.04, 0.04)
        c.rectangle(x + w / 2 - 1, 0 if y < 120 else y - 40, 2, y - (0 if y < 120 else y - 40))
        c.fill()
    # DJ deck
    c.set_source_rgb(0.02, 0.02, 0.02)
    c.rectangle(450, 236, 140, 12)
    c.fill()
    # floor
    vgrad(c, [(0, (0.10, 0.11, 0.11, 1)), (1, (0.03, 0.03, 0.03, 1))], 245, H)
    poly(c, [(VX - 130, 245), (VX + 130, 245), (W + 200, H), (-200, H)])
    c.fill()
    vignette(c, 0.7)
    return s


for name, fn in (("warehouse", warehouse), ("hall", hall), ("basement", basement), ("festival", festival), ("bunker", bunker), ("depot", depot),
                 ("phone", phone), ("car", car), ("laptop", laptop)):
    fn().write_to_png(f"{OUT}/{name}.png")
    print(name)
