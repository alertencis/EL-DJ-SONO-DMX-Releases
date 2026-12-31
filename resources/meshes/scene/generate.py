#!/usr/bin/env python3
"""Generates the objects of the scene library of the 3D view, with a .png preview of each one.

Usage: python generate.py [name...] (needs numpy and pillow, writes the files next to this script)
The sizes are in meters, Y is up, the floor is at 0 and the public is on the +Z side.
The names are repeated in the list of ui/src/monitor/monitor3dview.cpp.
"""
import math
import os
import sys
from multiprocessing import Pool

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
from generate import (ALU, BLACK, BODY, DETAIL, GLASS, GREEN, RED, SCREEN, SKIN, WHITE, WOOD,  # noqa: E402
                      box, centered, loft, move, node, preview, tube, turn, write)


def block(color, w, h, d, x=0, y=0, z=0, bevel=.006):
    """Box standing at the height y, centered on x and z"""
    return (color, box(x - w / 2, x + w / 2, y, y + h, z - d / 2, z + d / 2, min(bevel, w / 4, h / 4, d / 4)))


def disc(color, x, y, z, r, depth=.01, sides=24):
    """Round plate that looks at the public"""
    return (color, tube((x, y, z), (x, y, z + depth), r, sides))


def plate(color, x, y, z, r, height=.01, sides=24):
    """Round plate laid flat"""
    return (color, tube((x, y, z), (x, y + height, z), r, sides))


def around(count, r, start=0):
    return [(r * math.cos(start + 2 * math.pi * i / count), r * math.sin(start + 2 * math.pi * i / count))
            for i in range(count)]


# ---------------------------------------------------------------- stands

def tripod(height, spread=.55, r=.018, color=BLACK):
    parts = [(color, tube((0, .12, 0), (0, height * .55, 0), r * 1.35, 12)), (color, tube((0, height * .5, 0), (0, height, 0), r, 12)),
             (color, tube((0, height * .53, 0), (0, height * .57, 0), r * 2, 12)), (color, tube((0, .68, 0), (0, .74, 0), r * 2, 12)),
             (color, tube((0, .2, 0), (0, .25, 0), r * 1.9, 12)),
             (DETAIL, tube((0, height * .55, 0), (r * 3.5, height * .55, 0), r * .5))]
    for x, z in around(3, spread, math.pi / 2):
        parts += [(color, tube((0, .71, 0), (x, .02, z), r * .75)), (color, tube((0, .22, 0), (x * .55, .33, z * .55), r * .5)),
                  (BLACK, tube((x, 0, z), (x, .04, z), r * 1.3))]
    return parts


def hook(x, y):
    """Clamp under a bar, where a fixture hangs"""
    return [(DETAIL, tube((x - .02, y, 0), (x + .02, y, 0), .032, 12)), (DETAIL, tube((x, y - .06, 0), (x, y, 0), .007))]


def bar_on_stand(height, width, hooks):
    parts = tripod(height) + [(BLACK, tube((-width / 2, height, 0), (width / 2, height, 0), .018, 12)),
                              block(BLACK, .08, .08, .06, 0, height - .04)]
    for i in range(hooks // 2):
        x = width / 2 - .06 - i * (width / 2 - .16) / max(1, hooks // 2 - 1)
        parts += hook(x, height) + hook(-x, height)
    return parts


def stand_bar_6():
    return bar_on_stand(2.4, 1.6, 6)


def stand_bar_4():
    return bar_on_stand(2.2, 1.1, 4)


def stand_bar_2():
    return bar_on_stand(2, .6, 2)


def stand_double_bar():
    return bar_on_stand(2.6, 1.4, 4) + [p for x in (-.6, -.25, .25, .6) for p in hook(x, 2)] + [
        (BLACK, tube((-.7, 2, 0), (.7, 2, 0), .018, 12)), block(BLACK, .08, .08, .06, 0, 1.96)]


def stand_single():
    return tripod(1.8)


def stand_winch():
    parts = [(ALU, box(-.04, .04, .1, 1.7, -.04, .04, .004)), (ALU, box(-.03, .03, 1.6, 3.2, -.03, .03, .004)),
             (ALU, tube((-.75, 3.2, 0), (.75, 3.2, 0), .025, 12)), block(RED, .12, .16, .1, 0, 1, .09),
             (BLACK, tube((.06, 1.08, .09), (.16, 1.08, .09), .008)), (BLACK, tube((.16, 1.08, .09), (.16, .95, .09), .01))]
    for x, z in around(4, .75, math.pi / 4):
        parts += [(ALU, tube((0, .14, 0), (x, .06, z), .022)), (ALU, tube((0, .9, 0), (x * .7, .09, z * .7), .012)),
                  plate(BLACK, x, 0, z, .06, .02, 14), (DETAIL, tube((x, .01, z), (x, .16, z), .012))]
    return parts


def truss(length, size=.29, chords=4, r=.025, color=ALU):
    """Along X, centered. 4 chords: square, 3: triangle, 2: ladder"""
    h = size / 2 - r
    corners = {4: [(-h, -h), (-h, h), (h, h), (h, -h)], 3: [(-h, -h), (-h, h), (h, 0)], 2: [(-h, 0), (h, 0)]}[chords]
    half = length / 2
    parts = [(color, tube((-half, y, z), (half, y, z), r, 10)) for y, z in corners]
    count = max(2, round(length / size))
    sides = [(corners[i], corners[(i + 1) % chords]) for i in range(chords if chords > 2 else 1)]
    for a, b in sides:
        for i in range(count):
            x0, x1 = -half + .02 + (length - .04) * i / count, -half + .02 + (length - .04) * (i + 1) / count
            p, q = (a, b) if i % 2 else (b, a)
            parts.append((color, tube((x0, *p), (x1, *q), r * .4, 6)))
        for x in (-half + .015, half - .015):
            parts.append((color, tube((x, *a), (x, *b), r * .55, 6)))
    return parts


def tower(height, x=0, z=0, size=.29):
    """Vertical truss on its base plate"""
    return ([block(BLACK, size * 2.2, .012, size * 2.2, x, 0, z)] +
            move(turn(truss(height, size), 2, 90), x, height / 2 + .012, z))


def truss_square_1():
    return truss(1)


def truss_square_2():
    return truss(2)


def truss_square_3():
    return truss(3)


def truss_triangle():
    return truss(2, .25, 3, .02)


def truss_ladder():
    return truss(2, .25, 2, .02)


def tube_bar():
    return [(ALU, tube((-1.5, 0, 0), (1.5, 0, 0), .025, 16))]


def totem_1():
    return tower(1) + [block(BLACK, .4, .012, .4, 0, 1.012)]


def totem_2():
    return tower(2) + [block(BLACK, .4, .012, .4, 0, 2.012)]


def totem_cover():
    return [block(BLACK, .64, .012, .64), block(WHITE, .32, 2, .32, 0, .012, bevel=.02), block(BLACK, .4, .012, .4, 0, 2.012)]


def gantry_stands():
    parts = move(tripod(2.6, .6, .02), -1.5) + move(tripod(2.6, .6, .02), 1.5)
    return parts + move(truss(3.3, .22, 3, .017, BLACK), 0, 2.7)


def gantry_tube():
    return (move(tripod(2.4), -1.4) + move(tripod(2.4), 1.4) + [(BLACK, tube((-1.6, 2.4, 0), (1.6, 2.4, 0), .02, 12))] +
            [p for i in range(6) for p in hook(-1.05 + i * .42, 2.4)])


def truss_gate():
    corner = [block(ALU, .3, .3, .3, x, 3) for x in (-2, 2)]
    return tower(3, -2) + tower(3, 2) + corner + move(truss(3.7), 0, 3.15)


def ground_support(roof=False, w=6, d=4, h=3.8):
    parts = []
    for x in (-w / 2, w / 2):
        for z in (-d / 2, d / 2):
            parts += tower(h, x, z) + [block(ALU, .32, .32, .32, x, h, z)]
        parts += move(turn(truss(d - .3), 1, 90), x, h + .16)
    for z in (-d / 2, d / 2):
        parts += move(truss(w - .3), 0, h + .16, z)
    if roof:
        half, low, top = w / 2 + .35, h + .34, h + 1.3
        for side in (-1, 1):
            z = side * (d / 2 + .35)
            parts.append((BLACK, slab((-half, low, z), (half, low, z), (half, top, 0), (-half, top, 0))))
    return parts


def slab(a, b, c, d, thick=.03):
    """Flat panel between four points"""
    from generate import solid
    return solid([[a, b, c, d], [(p[0], p[1] + thick, p[2]) for p in (a, b, c, d)]])


def stage_roof():
    return ground_support(True)


# ---------------------------------------------------------------- sound

def speaker(w=.38, h=.66, d=.36, y=0):
    return [block(BLACK, w, h, d, 0, y, bevel=.02), block(BODY, w * .9, h * .92, .012, 0, y + h * .04, d / 2),
            disc(BLACK, 0, y + h * .33, d / 2 + .004, w * .39, .006), disc(DETAIL, 0, y + h * .33, d / 2 + .008, w * .13, .008),
            block(BLACK, w * .62, h * .2, .008, 0, y + h * .69, d / 2 + .004), block(DETAIL, w * .22, h * .08, .008, 0, y + h * .75, d / 2 + .008),
            block(ALU, w * .2, .012, .004, 0, y + h * .07, d / 2 + .008, .001)]


def subwoofer(y=0):
    return [block(BLACK, .52, .58, .6, 0, y, bevel=.02), block(BODY, .48, .54, .012, 0, y + .02, .3),
            disc(BLACK, 0, y + .29, .304, .22, .006), disc(DETAIL, 0, y + .29, .308, .08, .01),
            block(ALU, .08, .012, .004, 0, y + .04, .308, .001)]


def speaker_stand():
    return tripod(1.5) + speaker(y=1.45)


def speaker_sub():
    return subwoofer() + [(BLACK, tube((0, .58, 0), (0, 1.5, 0), .018, 12))] + speaker(y=1.45)


def column_speaker():
    return [block(BLACK, .4, .45, .48, bevel=.02), disc(DETAIL, 0, .23, .24, .15, .006), block(BLACK, .1, 1.5, .1, 0, .45, bevel=.015),
            block(BODY, .08, .75, .008, 0, 1.17, .05)] + [disc(DETAIL, 0, 1.24 + i * .09, .054, .03, .004, 14) for i in range(8)]


def wedge():
    """Stage monitor: it looks at the artist, so at the back"""
    from generate import solid
    side = [(0, -.2), (0, .2), (.12, .2), (.38, -.05), (.38, -.2)]
    front = (BODY, solid([[(x, y + dy, z + dz) for y, z in ((.13, .195), (.37, -.045)) for dy, dz in ((0, 0),)] +
                          [(x, .37 + .008, -.045 + .008), (x, .13 + .008, .195 + .008)] for x in (-.26, .26)]))
    return turn([(BLACK, solid([[(x, y, z) for y, z in side] for x in (-.29, .29)])), front], 1, 180)


def line_array():
    parts = [block(DETAIL, .7, .05, .5, 0, 2.1)]
    y, z, angle = 2.08, 0, 0
    for i in range(8):
        cabinet = [block(BLACK, .72, .24, .4, 0, -.25, bevel=.012), block(BODY, .68, .21, .01, 0, -.235, .2),
                   block(DETAIL, .1, .19, .006, 0, -.225, .206)]
        parts += move(turn(cabinet, 0, angle), 0, y, z)
        a = math.radians(angle)
        y, z, angle = y - .255 * math.cos(a), z - .255 * math.sin(a), angle + 3
    return parts


# ---------------------------------------------------------------- dj

def table(w=1.8, d=.75, h=.74, color=WHITE):
    parts = [block(color, w, .04, d, 0, h - .04, bevel=.01)]
    for x in (-w / 2 + .15, w / 2 - .15):
        parts += [(DETAIL, tube((x, 0, z), (x, h - .04, z), .013)) for z in (-d / 2 + .08, d / 2 - .08)]
        parts += [(DETAIL, tube((x, .12, -d / 2 + .08), (x, .12, d / 2 - .08), .01)),
                  (DETAIL, tube((x, .35, 0), (x * .4, h - .04, 0), .009))]
    return parts


def table_cloth():
    w, d, h, folds = 1.8, .75, .75, []
    parts = [block(BLACK, w, .02, d, 0, h - .02, bevel=.008), block(BLACK, w - .03, h - .02, d - .03, bevel=.005)]
    folds += [(BLACK, tube((-w / 2 + .03 + i * .09, 0, d / 2 - .015), (-w / 2 + .03 + i * .09, h - .02, d / 2 - .015), .02, 8)) for i in range(20)]
    folds += [(BLACK, tube((x, 0, -d / 2 + .03 + i * .099), (x, h - .02, -d / 2 + .03 + i * .099), .02, 8))
              for x in (-w / 2 + .015, w / 2 - .015) for i in range(8)]
    return parts + folds


def booth(front, side):
    parts = [block(BLACK, 1.5, .03, .6, 0, .92, -.1)]
    for x in (-.8, .8):
        parts += [(BLACK, tube((x, 0, .25), (x, 1.15, .25), .018)), (BLACK, tube((x, 0, -.4), (x, 1.15, -.4), .018)),
                  block(side, .012, 1.05, .6, x, .06, -.075)]
    for i in range(3):
        parts += [block(front, .52, 1.05, .012, -.535 + i * .535, .06, .26), (BLACK, tube((-.27 + (i - .5) * .53, 0, .25), (-.27 + (i - .5) * .53, 1.15, .25), .014))]
    return parts + [(BLACK, tube((-.8, y, .25), (.8, y, .25), .014)) for y in (.05, 1.15)]


def booth_white():
    return booth(WHITE, WHITE)


def booth_led():
    """Front made of LED panels"""
    parts = [block(BLACK, 1.8, 1.05, .1, 0, 0, .3), block(BLACK, .1, 1.05, .6, -.85, 0, 0), block(BLACK, .1, 1.05, .6, .85, 0, 0),
             block(BLACK, 1.7, .03, .6, 0, .9, 0)]
    return parts + [block(SCREEN if (i * 3 + j * 5) % 4 else GLASS, .165, .165, .01, -.79 + i * .175, .07 + j * .175, .35, .002)
                    for i in range(10) for j in range(5)]


def jog(x, z, r, y):
    return [plate(DETAIL, x, y, z, r, .018, 28), plate(BLACK, x, y + .018, z, r * .92, .004, 28), plate(SCREEN, x, y + .022, z, r * .28, .002, 16)]


def knobs(columns, rows, x0, z0, dx, dz, y, r=.008):
    return [plate(DETAIL, x0 + i * dx, y, z0 + j * dz, r, .016, 8) for i in range(columns) for j in range(rows)]


def pads(x0, z0, y, size=.022, step=.028, colors=(GREEN, SCREEN, RED, WHITE)):
    return [block(colors[i], size, .005, size, x0 + (i - 1.5) * step, y, z0 + j * step, .001) for i in range(4) for j in range(2)]


def controller_4():
    """Large 4 channel controller, the size of a DDJ-FLX10"""
    y = .073
    parts = [block(BLACK, .716, y, .4, bevel=.012), block(BODY, .7, .003, .385, 0, y - .001, bevel=.001)]
    for side in (-1, 1):
        parts += jog(side * .235, -.02, .103, y) + pads(side * .235, .125, y)
        parts += [block(WHITE, .012, .016, .024, side * .34, y, .08, .002), block(DETAIL, .004, .002, .1, side * .34, y, .08, .0005),
                  block(BLACK, .12, .004, .05, side * .235, y, -.16, .001), block(SCREEN, .1, .003, .035, side * .235, y + .002, -.16, .0008)]
        parts += [plate(WHITE, side * .335, y, z, .012, .008, 12) for z in (.135, .165)]
    parts += knobs(4, 5, -.075, -.165, .05, .035, y)
    for i in range(4):
        x = -.075 + i * .05
        parts += [block(DETAIL, .004, .002, .08, x, y, .06, .0005), block(WHITE, .014, .014, .022, x, y, .05 + .012 * (i % 3), .002)]
    return parts + [block(DETAIL, .07, .002, .004, 0, y, .15, .0005), block(WHITE, .02, .014, .014, .01, y, .15, .002)]


def controller_2():
    y = .055
    parts = [block(BLACK, .48, y, .27, bevel=.01), block(BODY, .465, .003, .255, 0, y - .001, bevel=.001)]
    for side in (-1, 1):
        parts += jog(side * .155, -.03, .07, y) + pads(side * .155, .075, y, .018, .024)
        parts += [block(WHITE, .01, .013, .018, side * .025, y, .05, .002), block(WHITE, .01, .013, .018, side * .226, y, .03, .002)]
    return parts + knobs(2, 4, -.022, -.1, .044, .03, y, .007) + [block(WHITE, .016, .012, .012, 0, y, .1, .002)]


def player():
    """Media player like a CDJ"""
    y = .11
    return ([block(BLACK, .33, y, .41, bevel=.012)] + jog(-.005, .06, .103, y) +
            turn_about([block(BLACK, .23, .012, .125, 0, 0, 0, .004), block(SCREEN, .205, .003, .105, 0, .012, 0, .001)], y + .01, -.13) +
            [plate(GREEN, -.14, y, .175, .016, .006, 14), plate(WHITE, -.14, y, .13, .016, .006, 14),
             block(WHITE, .012, .014, .024, .14, y, .08, .002), block(DETAIL, .004, .002, .12, .14, y, .08, .0005)])


def turn_about(parts, y, z, degrees=18):
    return move(turn(parts, 0, degrees), 0, y, z)


def mixer():
    y = .1
    parts = [block(BLACK, .33, y, .41, bevel=.012), block(BODY, .315, .003, .395, 0, y - .001, bevel=.001)]
    parts += knobs(4, 6, -.09, -.16, .05, .036, y) + knobs(1, 7, .14, -.15, .05, .04, y, .009)
    for i in range(4):
        parts += [block(DETAIL, .004, .002, .08, -.09 + i * .05, y, .1, .0005), block(WHITE, .016, .014, .022, -.09 + i * .05, y, .08 + .01 * i, .002)]
    return parts + [block(WHITE, .02, .014, .014, -.01, y, .175, .002)]


def turntable():
    y = .11
    return [block(BLACK, .45, y, .35, bevel=.012), plate(ALU, -.05, y, 0, .165, .02, 36), plate(BLACK, -.05, y + .02, 0, .15, .003, 36),
            plate(RED, -.05, y + .023, 0, .05, .001, 20), plate(ALU, -.05, y + .024, 0, .004, .01, 8), plate(DETAIL, .16, y, -.1, .04, .02, 20),
            (ALU, tube((.16, y + .045, -.12), (.15, y + .04, .08), .005)), (ALU, tube((.15, y + .04, .08), (.09, y + .034, .12), .005)),
            block(BLACK, .02, .01, .035, .085, y + .026, .125), block(WHITE, .012, .012, .02, .19, y, .1, .002)]


def laptop(y=0):
    screen = turn([block(DETAIL, .35, .23, .008, 0, 0, 0, .003), block(SCREEN, .33, .205, .002, 0, .013, -.005, .0005)], 0, 15)
    return [block(DETAIL, .35, .016, .24, 0, y, 0, .004), block(BLACK, .3, .002, .11, 0, y + .016, .02, .0005),
            block(BODY, .1, .002, .06, 0, y + .016, -.08, .0005)] + move(screen, 0, y + .014, .12)


def laptop_stand():
    parts = [(BLACK, tube((x, .008, z), (x, .3, .1), .008)) for x in (-.14, .14) for z in (-.1, .12)]
    parts += [(BLACK, tube((x, .3, -.13), (x, .3, .13), .008)) for x in (-.14, .14)]
    return parts + [(BLACK, tube((-.14, .3, .1), (.14, .3, .1), .008))] + laptop(.31)


def mic_stand():
    return [plate(BLACK, 0, 0, 0, .13, .02, 24), (BLACK, tube((0, .02, 0), (0, 1.45, 0), .011, 10)), (DETAIL, tube((0, .85, 0), (0, .92, 0), .018, 10)),
            (BLACK, tube((0, 1.45, 0), (0, 1.6, -.05), .015, 10)), (DETAIL, tube((0, 1.6, -.05), (0, 1.65, -.067), .026, 12))]


# ---------------------------------------------------------------- control

def lighting_console():
    parts = [block(BLACK, .75, .09, .42, bevel=.012)]
    y = .09
    for i in range(12):
        x = -.33 + i * .035
        parts += [block(DETAIL, .004, .002, .09, x, y, -.11, .0005), block(WHITE, .014, .014, .022, x, y, -.13 + .012 * (i % 4), .002),
                  block((GREEN, RED, SCREEN)[i % 3], .02, .006, .02, x, y, -.03, .001), block(DETAIL, .02, .006, .02, x, y, .005, .001)]
    parts += knobs(4, 3, .14, -.14, .055, .05, y, .012)
    return parts + move(turn([block(BLACK, .5, .3, .02, 0, 0, 0, .005), block(SCREEN, .47, .27, .003, 0, .015, -.011, .001)], 0, 12), 0, .09, .16)


def rack(units=16):
    h = units * .0445 + .16
    parts = [block(BLACK, .56, h, .55, 0, .08, bevel=.01)] + [(BLACK, tube((x - .015, .04, z), (x + .015, .04, z), .04, 14)) for x in (-.22, .22) for z in (-.2, .2)]
    for i in range(units // 2):
        y = .17 + i * .089
        parts += [block(DETAIL if i % 3 else BODY, .48, .083, .01, 0, y, .276, .002), block(GREEN if i % 2 else SCREEN, .05, .02, .004, -.16, y + .03, .283, .001)]
        parts += [disc(ALU, .06 + k * .045, y + .04, .281, .012, .012, 10) for k in range(4)]
    return parts


def flight_case(w=1.2, h=.6, d=.6, y=.14):
    parts = [block(BLACK, w, h, d, 0, y, bevel=.004)]
    for x in (-w / 2, w / 2):
        parts += [block(ALU, .03, h, .03, x * .985, y, z * .985, .004) for z in (-d / 2, d / 2)]
        parts += [block(ALU, .03, .03, d, x * .985, yy, 0, .004) for yy in (y, y + h - .03)]
    for z in (-d / 2, d / 2):
        parts += [block(ALU, w, .03, .03, 0, yy, z * .985, .004) for yy in (y, y + h * .68, y + h - .03)]
    parts += [block(DETAIL, .1, .1, .012, x, y + h * .6, d / 2 + .004, .002) for x in (-w / 4, w / 4)]
    return parts + [(BLACK, tube((x - .02, .07, z), (x + .02, .07, z), .07, 16)) for x in (-w / 2 + .12, w / 2 - .12) for z in (-d / 2 + .1, d / 2 - .1)]


def computer():
    """The operator is at the back, like for the other desks"""
    screen = turn([block(BLACK, .54, .32, .025, 0, .12, 0, .005), block(SCREEN, .52, .295, .003, 0, .133, -.013, .001),
                   block(BLACK, .06, .16, .03, 0, 0, .02), block(BLACK, .24, .012, .18, 0, 0, .02)], 1, 0)
    return (move(screen, 0, 0, .1) + [block(BLACK, .2, .44, .42, .45, 0, .05, .01), block(BODY, .42, .018, .13, 0, 0, -.12, .004),
                                      block(BODY, .06, .025, .1, .28, 0, -.12, .008), block(SCREEN, .01, .15, .003, .45, .2, -.161, .001)])


def control_desk():
    return table(1.8, .75, .74, BODY) + move(lighting_console(), -.4, .74, .05) + move(computer(), .4, .74, .05)


# ---------------------------------------------------------------- stage

def riser(h):
    parts = [block(BLACK, 2, .04, 1, 0, h - .04, bevel=.004), block(ALU, 2.01, .06, 1.01, 0, h - .1, bevel=.004)]
    if h > .15:
        parts += [(ALU, tube((x, 0, z), (x, h - .08, z), .024, 10)) for x in (-.94, .94) for z in (-.44, .44)]
    if h > .7:
        parts += [(ALU, tube((-.94, .2, z), (.94, h - .2, z), .014)) for z in (-.44, .44)]
    return parts


def riser_20():
    return riser(.2)


def riser_40():
    return riser(.4)


def riser_60():
    return riser(.6)


def riser_100():
    return riser(1)


def stairs():
    parts = []
    for i in range(3):
        parts += [block(BLACK, .9, .03, .28, 0, .2 * (i + 1) - .03, .28 - i * .28), block(ALU, .9, .015, .28, 0, .2 * (i + 1) - .045, .28 - i * .28)]
    for x in (-.43, .43):
        parts += [(ALU, tube((x, 0, .4), (x, .57, -.38), .018)), (ALU, tube((x, 0, -.38), (x, .57, -.38), .018)),
                  (ALU, tube((x, .1, .38), (x, 1, .38), .016)), (ALU, tube((x, .57, -.38), (x, 1.5, -.38), .016)), (ALU, tube((x, 1, .38), (x, 1.5, -.38), .016))]
    return parts


def crowd_barrier():
    parts = [(ALU, tube((-1.05, y, 0), (1.05, y, 0), .019, 10)) for y in (.25, 1.08)] + [(ALU, tube((x, .1, 0), (x, 1.08, 0), .019, 10)) for x in (-1.05, 1.05)]
    parts += [(ALU, tube((-1 + i * .105, .25, 0), (-1 + i * .105, 1.08, 0), .007, 6)) for i in range(20)]
    return parts + [(ALU, tube((x, .1, 0), (x, 0, z), .015)) for x in (-.8, .8) for z in (-.28, .28)] + [(ALU, tube((-.8, .1, 0), (-.8, .25, 0), .015)), (ALU, tube((.8, .1, 0), (.8, .25, 0), .015))]


def stage_barrier():
    parts = [block(ALU, 1, .01, .95, 0, 0, .3, .002), block(ALU, 1, 1.05, .012, 0, .05, -.1, .002)]
    parts += [(ALU, tube((-.5, 1.12, -.1), (.5, 1.12, -.1), .025, 12))]
    for x in (-.47, .47):
        parts += [(ALU, tube((x, 0, -.1), (x, 1.12, -.1), .024)), (ALU, tube((x, .9, -.1), (x, .02, -.75), .02)), (ALU, tube((x, .01, -.1), (x, .01, -.75), .016))]
    return parts


def drape(color):
    parts = [(ALU, tube((-1.5, 3, 0), (1.5, 3, 0), .02, 10))] + [(ALU, tube((x, 0, -.05), (x, 3, -.05), .02, 10)) for x in (-1.5, 1.5)]
    parts += [block(BLACK, .45, .01, .45, x, 0, -.05) for x in (-1.5, 1.5)]
    return parts + [(color, tube((-1.44 + i * .096, .02, .03 * (i % 2)), (-1.44 + i * .096, 2.98, .03 * (i % 2)), .056, 10)) for i in range(31)]


def curtain_black():
    return drape(BLACK)


def curtain_red():
    return drape(RED)


def curtain_white():
    return drape(WHITE)


def led_wall():
    parts = []
    for i in range(6):
        for j in range(4):
            parts += [block(BLACK, .498, .498, .08, -1.25 + i * .5, .1 + j * .5, 0, .003),
                      block(SCREEN if (i + j) % 2 else GLASS, .48, .48, .004, -1.25 + i * .5, .109 + j * .5, .041, .001)]
    parts += [block(BLACK, 3, .1, .3)] + [(BLACK, tube((x, .05, -.6), (x, 1.9, -.05), .02)) for x in (-1.25, 0, 1.25)]
    return parts + [(BLACK, tube((x, .03, -.6), (x, .03, 0), .02)) for x in (-1.25, 0, 1.25)]


def projection_screen():
    parts = [block(BLACK, 2.5, 1.45, .03, 0, .9, bevel=.006), block(WHITE, 2.38, 1.33, .006, 0, .96, .017, .002)]
    for x in (-1.15, 1.15):
        parts += [(BLACK, tube((x, 0, 0), (x, .95, 0), .02)), (BLACK, tube((x, .02, -.4), (x, .02, .4), .02))]
    return parts


def tv_stand():
    return [block(BLACK, 1.25, .72, .05, 0, 1.15, bevel=.01), block(SCREEN, 1.21, .68, .004, 0, 1.17, .026, .001), block(BLACK, .09, 1.4, .05, 0, .06, -.05),
            block(BLACK, .8, .04, .6, 0, .03, -.03), block(BLACK, .5, .02, .3, 0, .85, .02)] + [plate(DETAIL, x, 0, z, .025, .03, 10) for x in (-.36, .36) for z in (-.3, .24)]


def cable_ramp():
    from generate import solid
    side = [(0, -.25), (0, .25), (.06, .13), (.06, -.13)]
    return [(BLACK, solid([[(x, y, z) for y, z in side] for x in (-.45, .45)])), block((WOOD), .9, .006, .24, 0, .06, 0, .002)]


def tent(w, d, h, top):
    parts = [(ALU, box(x - .025, x + .025, 0, h, z - .025, z + .025, .003)) for x in (-w / 2, w / 2) for z in (-d / 2, d / 2)]
    corners = [(-w / 2 - .05, -d / 2 - .05), (w / 2 + .05, -d / 2 - .05), (w / 2 + .05, d / 2 + .05), (-w / 2 - .05, d / 2 + .05)]
    for a, b in zip(corners, corners[1:] + corners[:1]):
        parts += [(WHITE, slab((a[0], h, a[1]), (b[0], h, b[1]), (.01, top, .01), (-.01, top, -.01), .015)),
                  (WHITE, tuple_box(a, b, h - .25, h))]
    return parts


def tuple_box(a, b, y0, y1):
    x0, x1 = sorted((a[0], b[0]))
    z0, z1 = sorted((a[1], b[1]))
    return box(x0 - .01, x1 + .01, y0, y1, z0 - .01, z1 + .01, .003)


def tent_3x3():
    return tent(3, 3, 2.2, 3.2)


def tent_5x5():
    return tent(5, 5, 2.5, 4.2)


# ---------------------------------------------------------------- party

def dance_floor():
    return [block(WHITE if (i + j) % 2 else BLACK, .498, .04, .498, -1.25 + i * .5, 0, -1.25 + j * .5, .002) for i in range(6) for j in range(6)]


def chair():
    parts = [block(WHITE, .42, .04, .42, 0, .43, bevel=.012), block(WHITE, .4, .38, .03, 0, .52, -.2, .012)]
    return parts + [(DETAIL, tube((x, 0, z * 1.15), (x, .44, z), .012)) for x in (-.18, .18) for z in (-.18, .18)] + [
        (DETAIL, tube((x, .44, -.2), (x, .88, -.21), .012)) for x in (-.18, .18)]


def round_table():
    parts = [(WHITE, loft([(0, .84, 2), (.4, .8, 2), (.72, .78, 2), (.75, .77, 2)], sides=40)), plate(GLASS, 0, .75, 0, .09, .12, 14), plate(GREEN, 0, .87, 0, .13, .1, 10)]
    for i in range(8):
        parts += turn(move(chair(), 0, 0, -1.05), 1, 45 * i)
    return parts


def high_table():
    return [plate(BLACK, 0, 0, 0, .25, .02, 28), (DETAIL, tube((0, .02, 0), (0, 1.07, 0), .03, 14)), plate(WHITE, 0, 1.07, 0, .35, .03, 32)]


def sofa():
    return [block(WHITE, 1.7, .25, .8, 0, .12, bevel=.05), block(WHITE, .72, .15, .62, -.38, .34, .06, .05), block(WHITE, .72, .15, .62, .38, .34, .06, .05),
            block(WHITE, 1.7, .5, .2, 0, .3, -.32, .06)] + [block(WHITE, .18, .45, .8, x, .14, 0, .05) for x in (-.8, .8)] + [
                plate(BLACK, x, 0, z, .025, .13, 10) for x in (-.75, .75) for z in (-.32, .32)]


def bar_counter():
    return [block(WOOD, 2, 1.05, .5, bevel=.01), block(BLACK, 2.1, .05, .62, 0, 1.05, .02, .01), block(BLACK, 2, .1, .5, 0, 0, -.01)] + [
        block(BODY, .6, .75, .012, -.65 + i * .65, .2, .25, .004) for i in range(3)] + [(ALU, tube((-1, .2, .34), (1, .2, .34), .015))]


def bar_stool():
    return [plate(DETAIL, 0, 0, 0, .2, .015, 24), (DETAIL, tube((0, .01, 0), (0, .72, 0), .025, 12)), plate(BLACK, 0, .72, 0, .18, .07, 24), plate(DETAIL, 0, .28, 0, .13, .015, 20)]


def plant():
    parts = [(WHITE, loft([(0, .13, 2), (.35, .19, 2), (.35, .17, 2), (.31, .165, 2)], sides=24)), plate(WOOD, 0, .3, 0, .165, .01, 20)]
    for i in range(14):
        a, lean, h = i * 2.4, .12 + .3 * (i % 5) / 5, 1.5 - .5 * (i % 4) / 4
        x, z = math.cos(a), math.sin(a)
        parts += [(GREEN, tube((x * .03, .3, z * .03), (x * lean, h * .75, z * lean), .009, 5)),
                  (GREEN, tube((x * lean, h * .75, z * lean), (x * lean * 2.1, h * .98, z * lean * 2.1), .032, 4))]
    return parts


def person(shirt=BODY, trousers=BLACK, raised=False):
    parts = [(SKIN, loft([(1.52, .03, 2), (1.55, .075, 2), (1.62, .095, 2), (1.7, .095, 2), (1.76, .06, 2), (1.775, .02, 2)], sides=16)),
             (BLACK, loft([(1.69, .101, 2), (1.75, .08, 2), (1.785, .03, 2)], 0, -.012, 16)), (SKIN, tube((0, 1.42, 0), (0, 1.55, 0), .05, 12))]
    body = [(shirt, loft([(.9, .15, 2.6), (1.1, .145, 2.6), (1.32, .19, 2.6), (1.42, .15, 2.4), (1.46, .06, 2)], sides=20))]
    parts += [(m, [tuple((p[0], p[1], p[2] * .62) for p in f) for f in part]) for m, part in body]
    for side in (-1, 1):
        parts += [(trousers, tube((side * .085, .06, 0), (side * .08, .95, 0), .072, 12)), block(BLACK, .09, .07, .25, side * .09, 0, .04, .02)]
        elbow = (side * .3, 1.5, .06) if raised else (side * .25, 1.13, .02)
        hand = (side * .24, 1.8, .1) if raised else (side * .22, .92, .16)
        parts += [(shirt, tube((side * .17, 1.38, 0), elbow, .042, 10)), (SKIN, tube(elbow, hand, .032, 10)),
                  (SKIN, loft([(hand[1] - .04, .02, 2), (hand[1], .04, 2), (hand[1] + .05, .02, 2)], hand[0], hand[2], 8))]
    return parts


def person_standing():
    return person()


def crowd():
    parts = []
    for i in range(12):
        x, z = -1.35 + (i % 4) * .9 + .3 * (i // 4 % 2), -.8 + (i // 4) * .8 + .15 * (i % 2)
        parts += move(turn(person((BODY, WHITE, RED, SCREEN, GREEN)[i * 7 % 5], (BLACK, BODY)[i % 2], i % 3 == 0), 1, 180 + 25 * (i % 3 - 1)),
                      x, 0, z, .94 + .03 * (i % 4))
    return parts


OBJECTS = (stand_bar_6, stand_bar_4, stand_bar_2, stand_double_bar, stand_single, stand_winch, gantry_tube, gantry_stands,
           tube_bar, truss_square_1, truss_square_2, truss_square_3, truss_triangle, truss_ladder, totem_1, totem_2,
           totem_cover, truss_gate, ground_support, stage_roof,
           speaker, speaker_stand, speaker_sub, subwoofer, column_speaker, wedge, line_array,
           table, table_cloth, booth_white, booth_led, controller_4, controller_2, player, mixer, turntable, laptop,
           laptop_stand, mic_stand,
           control_desk, lighting_console, computer, rack, flight_case,
           riser_20, riser_40, riser_60, riser_100, stairs, crowd_barrier, stage_barrier, curtain_black, curtain_red,
           curtain_white, led_wall, projection_screen, tv_stand, cable_ramp, tent_3x3, tent_5x5,
           dance_floor, round_table, chair, high_table, bar_counter, bar_stool, sofa, plant, person_standing, crowd)
# used from the back: their picture shows this side
DESKS = ("controller_4", "controller_2", "laptop", "laptop_stand", "lighting_console", "computer", "control_desk")


def make(name):
    parts = centered(globals()[name]())
    write(name + ".dae", {"item": parts}, node("item", parts, 0), HERE)
    preview(os.path.join(HERE, name + ".png"), parts, turned=148 if name in DESKS else -32)


if __name__ == "__main__":
    with Pool(6) as pool:
        pool.map(make, sys.argv[1:] or [o.__name__ for o in OBJECTS], 1)
