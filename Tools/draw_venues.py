"""Original stylised venue illustrations for the Venue Simulator plugin."""
import math, random, sys
import cairocffi as cairo

W, H = 900, 380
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


def glow(c, x, y, r, col, a=0.6):
    g = cairo.RadialGradient(x, y, 0, x, y, r)
    g.add_color_stop_rgba(0, *col, a)
    g.add_color_stop_rgba(1, *col, 0)
    c.set_source(g)
    c.arc(x, y, r, 0, 2 * math.pi)
    c.fill()


def beams(c, ox, oy, n, spread, length, col, a=0.18, width=2.5, seed=1):
    rnd = random.Random(seed)
    c.save()
    c.set_operator(cairo.OPERATOR_ADD)
    for i in range(n):
        ang = -math.pi / 2 + (i / max(n - 1, 1) - 0.5) * spread + rnd.uniform(-0.05, 0.05)
        x2, y2 = ox + math.cos(ang) * length, oy + math.sin(ang) * length
        g = cairo.LinearGradient(ox, oy, x2, y2)
        g.add_color_stop_rgba(0, *col, a)
        g.add_color_stop_rgba(1, *col, 0)
        c.set_source(g)
        c.set_line_width(width)
        c.move_to(ox, oy)
        c.line_to(x2, y2)
        c.stroke()
    c.restore()


def haze(c, y, h, col, a):
    vgrad(c, [(0, (*col, 0)), (0.5, (*col, a)), (1, (*col, 0))], y, y + h)
    c.rectangle(0, y, W, h)
    c.fill()


def crowd(c, y_top, rows, col_back, col_front, seed=3, arms=0.25, scale=1.0):
    rnd = random.Random(seed)
    for r in range(rows):
        t = r / max(rows - 1, 1)
        y = y_top + t * (H - y_top) * 1.05
        size = (6 + t * 26) * scale
        col = tuple(col_back[i] + (col_front[i] - col_back[i]) * t for i in range(3))
        c.set_source_rgb(*col)
        x = rnd.uniform(-size, size)
        while x < W + size:
            head_r = size * rnd.uniform(0.42, 0.55)
            hy = y + rnd.uniform(-size * 0.3, size * 0.3)
            c.arc(x, hy, head_r, 0, 2 * math.pi)
            c.fill()
            # shoulders
            c.save()
            c.translate(x, hy + head_r * 2.4)
            c.scale(size * 1.0, size * 0.9)
            c.arc(0, 0, 1, math.pi, 2 * math.pi)
            c.restore()
            c.rectangle(x - size, hy + head_r * 2.4, size * 2, H)
            c.fill()
            if rnd.random() < arms:
                side = rnd.choice([-1, 1])
                c.set_line_width(size * 0.28)
                c.set_line_cap(cairo.LINE_CAP_ROUND)
                c.move_to(x + side * size * 0.6, hy + head_r * 2.2)
                c.line_to(x + side * size * rnd.uniform(0.5, 1.1), hy - size * rnd.uniform(1.0, 1.8))
                c.stroke()
            x += size * rnd.uniform(1.3, 2.0)


def vignette(c, a=0.75):
    g = cairo.RadialGradient(W / 2, H * 0.45, H * 0.3, W / 2, H * 0.45, W * 0.75)
    g.add_color_stop_rgba(0, 0, 0, 0, 0)
    g.add_color_stop_rgba(1, 0, 0, 0, a)
    c.set_source(g)
    c.paint()


# ---------------------------------------------------------------- warehouse
def warehouse():
    s, c = surface()
    vx, vy = W / 2, H * 0.40
    vgrad(c, [(0, (0.10, 0.10, 0.11, 1)), (1, (0.05, 0.05, 0.06, 1))])
    c.paint()
    # floor
    vgrad(c, [(0, (0.09, 0.09, 0.10, 1)), (1, (0.16, 0.16, 0.17, 1))], vy, H)
    poly(c, [(vx - 150, vy + 40), (vx + 150, vy + 40), (W + 200, H), (-200, H)])
    c.fill()
    # roof trusses converging
    c.set_source_rgba(0.35, 0.35, 0.37, 0.55)
    for i in range(14):
        t = (i / 14) ** 1.7
        y = vy - 70 - (vy - 70 + 10) * (1 - t) * 0 - (1 - t) * (vy - 80)
        half = 150 + (1 - t) * (W * 0.7)
        c.set_line_width(1 + (1 - t) * 5)
        c.move_to(vx - half, y + (1 - t) * 0)
        c.line_to(vx + half, y)
        c.stroke()
    c.set_line_width(2)
    for k in (-1, 1):
        for off in (0, 1):
            c.move_to(vx + k * (150 + off * 40), vy - 70)
            c.line_to(vx + k * (W * 0.9 + off * 300), -40)
            c.stroke()
    # columns
    for i in range(7):
        t = (i / 7) ** 1.6
        for k in (-1, 1):
            x = vx + k * (170 + (1 - t) * W * 0.55)
            w = 6 + (1 - t) * 34
            top = vy - 70 - (1 - t) * vy
            bot = vy + 40 + (1 - t) * (H - vy)
            vgrad(c, [(0, (0.20, 0.20, 0.21, 1)), (1, (0.12, 0.12, 0.13, 1))], top, bot)
            c.rectangle(x - w / 2, top, w, bot - top)
            c.fill()
    # stage + LED wall
    glow(c, vx, vy, 260, (0.9, 0.1, 0.12), 0.45)
    c.set_source_rgb(0.95, 0.15, 0.18)
    c.rectangle(vx - 110, vy - 55, 220, 80)
    c.fill()
    c.set_source_rgba(1, 0.6, 0.6, 0.5)
    for i in range(12):
        c.rectangle(vx - 110 + i * 18.3, vy - 55, 1.5, 80)
        c.fill()
    c.set_source_rgb(0.04, 0.04, 0.05)
    c.rectangle(vx - 150, vy + 25, 300, 18)
    c.fill()
    beams(c, vx, vy - 15, 16, 2.6, 700, (1.0, 0.15, 0.2), 0.22, 2, seed=4)
    beams(c, vx, vy - 15, 9, 2.0, 650, (0.2, 1.0, 0.3), 0.12, 1.5, seed=9)
    haze(c, vy - 40, 160, (0.6, 0.2, 0.2), 0.18)
    crowd(c, vy + 45, 13, (0.09, 0.07, 0.08), (0.01, 0.01, 0.01), seed=11, arms=0.3)
    vignette(c)
    return s


# ---------------------------------------------------------------- basement
def basement():
    s, c = surface()
    vx, vy = W / 2, H * 0.48
    vgrad(c, [(0, (0.08, 0.03, 0.03, 1)), (1, (0.03, 0.01, 0.01, 1))])
    c.paint()
    # brick arches receding
    for i in range(6):
        t = (i / 6) ** 1.4
        half = 120 + (1 - t) * W * 0.62
        top = vy - 60 - (1 - t) * (vy + 30) * 0.55
        bot = vy + 60 + (1 - t) * (H - vy)
        c.set_source_rgba(0.35 - 0.25 * t, 0.12 - 0.08 * t, 0.08 - 0.05 * t, 1)
        c.set_line_width(8 + (1 - t) * 30)
        c.move_to(vx - half, bot)
        c.line_to(vx - half, top + half * 0.35)
        c.curve_to(vx - half, top - 10, vx + half, top - 10, vx + half, top + half * 0.35)
        c.line_to(vx + half, bot)
        c.stroke()
    # brick texture on nearest arch
    rnd = random.Random(2)
    c.set_source_rgba(0, 0, 0, 0.35)
    for y in range(0, H, 14):
        for k in (-1, 1):
            x0 = vx + k * (120 + W * 0.62) - 22
            c.rectangle(x0 + (y // 14 % 2) * 10, y, 44, 1.5)
            c.fill()
    # DJ booth glow
    glow(c, vx, vy + 10, 230, (1.0, 0.12, 0.05), 0.55)
    c.set_source_rgb(0.02, 0.01, 0.01)
    c.rectangle(vx - 70, vy + 5, 140, 40)
    c.fill()
    c.set_source_rgb(1, 0.25, 0.1)
    c.rectangle(vx - 70, vy + 5, 140, 3)
    c.fill()
    # bare bulb
    glow(c, vx, vy - 70, 50, (1, 0.6, 0.3), 0.7)
    c.set_source_rgb(1, 0.85, 0.6)
    c.arc(vx, vy - 70, 4, 0, 2 * math.pi)
    c.fill()
    haze(c, vy - 60, 150, (0.7, 0.1, 0.05), 0.22)
    crowd(c, vy + 30, 10, (0.12, 0.03, 0.02), (0.01, 0.0, 0.0), seed=5, arms=0.35, scale=1.15)
    vignette(c, 0.85)
    return s


# ---------------------------------------------------------------- industrial hall
def hall():
    s, c = surface()
    vx, vy = W / 2, H * 0.52
    vgrad(c, [(0, (0.04, 0.05, 0.08, 1)), (1, (0.02, 0.02, 0.03, 1))])
    c.paint()
    # tall windows at top
    for i in range(9):
        t = (i / 9) ** 1.5
        for k in (-1, 1):
            x = vx + k * (90 + (1 - t) * W * 0.5)
            w = 8 + (1 - t) * 40
            top = 20 + t * 60
            hgt = 50 + (1 - t) * 40
            vgrad(c, [(0, (0.35, 0.45, 0.7, 0.8)), (1, (0.1, 0.15, 0.3, 0.3))], top, top + hgt)
            c.rectangle(x - w / 2, top, w, hgt)
            c.fill()
            c.set_source_rgba(0, 0, 0, 0.6)
            c.rectangle(x - 1, top, 2, hgt)
            c.fill()
    # steel girders: tall vertical I-beams + cross braces
    for i in range(8):
        t = (i / 8) ** 1.5
        for k in (-1, 1):
            x = vx + k * (110 + (1 - t) * W * 0.55)
            w = 4 + (1 - t) * 18
            c.set_source_rgb(0.13, 0.14, 0.16)
            c.rectangle(x - w / 2, 0, w, vy + 60 + (1 - t) * (H - vy))
            c.fill()
    c.set_source_rgba(0.2, 0.22, 0.25, 0.8)
    for i in range(6):
        y = 10 + i * 22
        c.set_line_width(2 + (5 - i) * 0.6)
        c.move_to(0, y)
        c.line_to(W, y)
        c.stroke()
    # white strobes from the gantry
    for xx in (vx - 260, vx - 90, vx + 90, vx + 260):
        c.save()
        c.set_operator(cairo.OPERATOR_ADD)
        g = cairo.LinearGradient(xx, 0, xx, H)
        g.add_color_stop_rgba(0, 0.9, 0.95, 1, 0.35)
        g.add_color_stop_rgba(1, 0.9, 0.95, 1, 0)
        c.set_source(g)
        poly(c, [(xx - 6, 0), (xx + 6, 0), (xx + 120, H), (xx - 120, H)])
        c.fill()
        c.restore()
        glow(c, xx, 4, 30, (1, 1, 1), 0.9)
    # stage
    glow(c, vx, vy, 200, (0.3, 0.5, 1.0), 0.35)
    c.set_source_rgb(0.02, 0.02, 0.03)
    c.rectangle(vx - 120, vy + 10, 240, 28)
    c.fill()
    haze(c, vy - 120, 260, (0.4, 0.5, 0.8), 0.15)
    crowd(c, vy + 35, 11, (0.07, 0.08, 0.11), (0.0, 0.0, 0.01), seed=21, arms=0.28)
    vignette(c)
    return s


# ---------------------------------------------------------------- festival
def festival():
    s, c = surface()
    vx, vy = W / 2, H * 0.50
    vgrad(c, [(0, (0.02, 0.02, 0.08, 1)), (0.7, (0.10, 0.04, 0.16, 1)), (1, (0.2, 0.06, 0.12, 1))], 0, vy + 40)
    c.paint()
    rnd = random.Random(8)
    for _ in range(140):
        c.set_source_rgba(1, 1, 1, rnd.uniform(0.2, 0.8))
        c.arc(rnd.uniform(0, W), rnd.uniform(0, vy - 40), rnd.uniform(0.4, 1.2), 0, 2 * math.pi)
        c.fill()
    # sky beams
    for ox, sd in ((vx - 180, 1), (vx + 180, 2), (vx, 3)):
        beams(c, ox, vy - 60, 5, 1.0, 600, (0.7, 0.6, 1.0), 0.25, 5, seed=sd)
    # stage roof + truss
    c.set_source_rgb(0.03, 0.03, 0.05)
    poly(c, [(vx - 260, vy - 70), (vx + 260, vy - 70), (vx + 230, vy - 105), (vx - 230, vy - 105)])
    c.fill()
    c.set_source_rgb(0.05, 0.05, 0.07)
    for k in (-1, 1):
        c.rectangle(vx + k * 250 - 8, vy - 105, 16, 150)
        c.fill()
    glow(c, vx, vy - 20, 300, (1.0, 0.3, 0.6), 0.4)
    c.set_source_rgb(0.9, 0.25, 0.55)
    c.rectangle(vx - 200, vy - 65, 400, 70)
    c.fill()
    for k in (-1, 1):  # side screens
        c.set_source_rgb(0.5, 0.3, 0.9)
        c.rectangle(vx + k * 300 - 45, vy - 70, 90, 55)
        c.fill()
    c.set_source_rgb(0.02, 0.02, 0.03)
    c.rectangle(vx - 260, vy + 5, 520, 40)
    c.fill()
    # field
    vgrad(c, [(0, (0.05, 0.04, 0.06, 1)), (1, (0.02, 0.02, 0.02, 1))], vy + 40, H)
    c.rectangle(0, vy + 40, W, H)
    c.fill()
    crowd(c, vy + 40, 12, (0.1, 0.05, 0.1), (0.0, 0.0, 0.0), seed=31, arms=0.32, scale=0.9)
    vignette(c, 0.6)
    return s


for name, fn in (("warehouse", warehouse), ("basement", basement), ("hall", hall), ("festival", festival)):
    fn().write_to_png(f"{OUT}/{name}.png")
    print(name)
