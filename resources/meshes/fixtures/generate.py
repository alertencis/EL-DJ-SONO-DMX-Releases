#!/usr/bin/env python3
"""Generates the meshes of the fixtures for the 3D view, with a .png preview of each one.

Usage: python generate.py (needs numpy and pillow, writes the files next to this script)
Y is up and the light goes down. The nodes must be named base, arm and head:
the 3D view turns "arm" around Y for the pan, and "head" around X for the tilt.
The light leaves the lens, straight under the origin of the head: its size and
position are repeated in engine/src/fixtureshape.h. "glass" takes its color.
With several beams, "bar0", "bar1"... turn around X, and "lens0", "lens1"... are
where the lights leave, straight under the axis of their bar.
"""
import math
import os

BODY, DETAIL, GLASS, SCREEN = "body", "detail", "glass", "screen"
BLACK, ALU, WHITE, WOOD, RED, SKIN, GREEN = "black", "alu", "white", "wood", "red", "skin", "green"
COLORS = {BODY: (.2, .2, .22), DETAIL: (.42, .42, .45), GLASS: (.5, .56, .66), SCREEN: (.1, .45, .75),
          BLACK: (.09, .09, .1), ALU: (.66, .67, .7), WHITE: (.88, .88, .86), WOOD: (.45, .3, .18),
          RED: (.6, .06, .08), SKIN: (.72, .52, .42), GREEN: (.14, .4, .16)}
SIDES = 32


def solid(rings):
    """Closed solid from rings of points that have the same size"""
    n = len(rings[0])
    faces = []
    for a, b in zip(rings, rings[1:]):
        for i in range(n):
            j = (i + 1) % n
            faces += [(a[i], a[j], b[j]), (a[i], b[j], b[i])]
    for ring, first in ((rings[0], True), (rings[-1], False)):
        c = tuple(sum(p[k] for p in ring) / n for k in range(3))
        for i in range(n):
            j = (i + 1) % n
            faces.append((c, ring[j], ring[i]) if first else (c, ring[i], ring[j]))
    volume = sum(dot(a, cross(b, c)) for a, b, c in faces)
    return faces if volume > 0 else [(a, c, b) for a, b, c in faces]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def unit(v):
    size = math.sqrt(dot(v, v))
    return tuple(x / size for x in v) if size > 1e-12 else None


def loft(profile, x=0, z=0, sides=SIDES):
    """profile: (y, radius, squareness), squareness 2 is a circle and 6 is almost a square"""
    rings = []
    for y, r, n in profile:
        ring = []
        for i in range(sides):
            a = 2 * math.pi * (i + .5) / sides
            c, s = math.cos(a), math.sin(a)
            k = r / (abs(c) ** n + abs(s) ** n) ** (1 / n)
            ring.append((x + k * c, y, z + k * s))
        rings.append(ring)
    return solid(rings)


def box(x0, x1, y0, y1, z0, z1, bevel=.012):
    def ring(y, d):
        a, b, c, e = x0 + d, x1 - d, z0 + d, z1 - d
        k = bevel
        return [(a + k, y, c), (b - k, y, c), (b, y, c + k), (b, y, e - k),
                (b - k, y, e), (a + k, y, e), (a, y, e - k), (a, y, c + k)]
    return solid([ring(y0, bevel), ring(y0 + bevel, 0), ring(y1 - bevel, 0), ring(y1, bevel)])


def tube(p, q, r, sides=8):
    """Round bar between two points"""
    axis = unit(tuple(b - a for a, b in zip(p, q)))
    u = unit(cross(axis, (0, 1, 0) if abs(axis[1]) < .9 else (1, 0, 0)))
    v = cross(axis, u)
    angles = [2 * math.pi * i / sides for i in range(sides)]
    return solid([[tuple(c[k] + r * (math.cos(a) * u[k] + math.sin(a) * v[k]) for k in range(3)) for a in angles]
                  for c in (p, q)])


def move(parts, x=0, y=0, z=0, scale=1):
    return [(m, [tuple((p[0] * scale + x, p[1] * scale + y, p[2] * scale + z) for p in f) for f in part])
            for m, part in parts]


def turn(parts, axis, degrees):
    """Rotation around the X, Y or Z axis (0, 1 or 2)"""
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    i, j = (axis + 1) % 3, (axis + 2) % 3

    def point(p):
        out = list(p)
        out[i], out[j] = p[i] * c - p[j] * s, p[i] * s + p[j] * c
        return tuple(out)
    return [(m, [tuple(map(point, f)) for f in part]) for m, part in parts]


def centered(parts):
    """The 3D view expects the origin in the middle of the object"""
    points = [p for _, part in parts for f in part for p in f]
    return move(parts, *(-(min(p[k] for p in points) + max(p[k] for p in points)) / 2 for k in range(3)))


def side_arm(x0, x1, top, pivot, half, radius):
    """One side of the yoke: wide near the base, round around the axis of the head"""
    outline = [(top, -half), (top, half)]
    outline += [(pivot + radius * math.sin(a), radius * math.cos(a))
                for a in (math.pi * -i / 12 for i in range(13))]

    def ring(x, k):
        cy, cz = (top + pivot) / 2, 0
        return [(x, cy + (y - cy) * k, cz + (z - cz) * k) for y, z in outline]
    d = .01
    return solid([ring(x0, .93), ring(x0 + d, 1), ring(x1 - d, 1), ring(x1, .93)])


def leds(y, radius, rings):
    """Small lenses around the center"""
    size = radius / (2 * rings + 1)
    parts = [(0, 0)]
    for k in range(1, rings + 1):
        parts += [(2 * size * k * math.cos(2 * math.pi * i / (6 * k)),
                   2 * size * k * math.sin(2 * math.pi * i / (6 * k))) for i in range(6 * k)]
    r = size * .86
    return [(GLASS, loft([(y + .01, r, 2), (y, r, 2), (y - .008, r * .8, 2), (y - .012, r * .4, 2)], x, z, 10))
            for x, z in parts]


def fins(y0, y1, count, radius, squareness):
    profile = []
    step = (y1 - y0) / count
    for i in range(count):
        y = y0 + i * step
        profile += [(y, radius, squareness), (y + step * .55, radius, squareness),
                    (y + step * .6, radius * .9, squareness), (y + step * .95, radius * .9, squareness)]
    return profile


def rbox(x0, x1, y0, y1, z0, z1, r=.02, steps=4):
    """Box with round edges"""
    def ring(y, d):
        a, b, c, e = x0 + d, x1 - d, z0 + d, z1 - d
        k, points = max(r - d, .0005), []
        for cx, cz, start in ((b - k, e - k, 0), (a + k, e - k, 90), (a + k, c + k, 180), (b - k, c + k, 270)):
            for i in range(steps + 1):
                t = math.radians(start + 90 * i / steps)
                points.append((cx + k * math.cos(t), y, cz + k * math.sin(t)))
        return points
    curve = [(r * (1 - math.sin(t)), r * (1 - math.cos(t))) for t in (math.pi / 2 * i / steps for i in range(steps + 1))]
    curve = [(up, inside) for inside, up in curve]
    return solid([ring(y0 + up, inside) for up, inside in curve] + [ring(y1 - up, inside) for up, inside in reversed(curve)])


def knob(x, y, z, r, length, axis, material=DETAIL, sides=14):
    """Short cylinder along an axis: button, screw, connector..."""
    end = [x, y, z]
    end[axis] += length
    return material, tube((x, y, z), tuple(end), r, sides)


def panel(w, h, y, z, k=1):
    """Front of a base: screen, buttons, label and air vents"""
    parts = [(BLACK, rbox(-w, w, y - h, y + h, z - .01 * k, z + .008 * k, .004 * k, 2)),
             (SCREEN, box(-w * .5, -w * .02, y - h * .25, y + h * .6, z + .004 * k, z + .011 * k, .002 * k))]
    parts += [knob(-w * .43 + i * w * .13, y - h * .6, z + .006 * k, h * .15, .01 * k, 2, ALU, 12) for i in range(4)]
    parts += [(WHITE, box(w * .12, w * a, b, b + h * .1, z + .006 * k, z + .0095 * k, .001 * k))
              for a, b in ((.5, y + h * .4), (.42, y + h * .12), (.46, y - h * .16))]
    parts += [(DETAIL, box(w * .6, w * .92, y + h * i * .28 - h * .06, y + h * i * .28 + h * .06, z + .006 * k, z + .013 * k, .002 * k))
              for i in range(-2, 3)]
    return parts + [knob(-w * .8, y + h * a, z + .005 * k, h * .13, .008 * k, 2, ALU, 10) for a in (-.5, .5)]


def base():
    parts = [(BODY, rbox(-.36, .36, .272, .462, -.28, .28, .045)), (DETAIL, loft([(.235, .19, 2), (.275, .19, 2)]))]
    # handles on the sides
    for s in (-1, 1):
        parts += [(BODY, rbox(*sorted((s * .34, s * .41)), .31, .43, -.2, -.14, .02)),
                  (BODY, rbox(*sorted((s * .34, s * .41)), .31, .43, .14, .2, .02)),
                  (BODY, rbox(*sorted((s * .385, s * .425)), .32, .42, -.2, .2, .018)),
                  (BLACK, box(*sorted((s * .355, s * .364)), .33, .41, -.13, .13))]
    parts += panel(.31, .072, .365, .282)
    # connectors behind
    parts += [knob(x, .365, -.275, .04, -.02, 2, BLACK, 18) for x in (-.2, -.08)]
    parts += [knob(x, .365, -.275, .028, -.024, 2, ALU, 18) for x in (-.2, -.08)]
    parts += [(BLACK, box(.05, .15, .32, .41, -.295, -.27, .005)), (RED, box(.19, .23, .34, .39, -.293, -.27, .004))]
    return parts + [(BLACK, loft([(.455, .036, 2), (.492, .03, 2)], x, z, 14)) for x in (-.27, .27) for z in (-.2, .2)]


def arm():
    pivot = -.1893958
    parts = [(BODY, rbox(-.33, .33, .175, .245, -.155, .155, .03)), (DETAIL, box(-.18, .18, .19, .23, .15, .16, .003))]
    for side in (-1, 1):
        a, b = sorted((side * .262, side * .335))
        parts.append((BODY, side_arm(a, b, .235, pivot, .155, .115)))
        parts.append((DETAIL, side_arm(*sorted((side * .33, side * .347)), .13, pivot, .1, .075)))
        parts.append((BLACK, side_arm(*sorted((side * .343, side * .351)), .1, pivot, .075, .052)))
        # fillet between the two parts of the yoke
        corner = [(side * .27, .19), (side * .19, .185), (side * .235, .165), (side * .27, .1)]
        parts.append((BODY, solid([[(x, y, z) for x, y in corner] for z in (-.12, .12)])))
        parts.append(knob(side * .2, pivot, 0, .045, side * .07, 0, ALU, 20))
        parts += [knob(side * .333, y, z, .011, side * .006, 0, ALU, 10) for y in (.2, -.05) for z in (-.125, .125)]
        parts += [knob(side * .3, y, .153, .011, .006, 2, ALU, 10) for y in (.19, -.02)]
    return parts


def ribs(count, radius, y0, y1, width, depth, material=BLACK):
    """Grip around a ring"""
    return [p for i in range(count)
            for p in turn([(material, box(-width, width, y0, y1, radius - .004, radius + depth, .002))], 1, 360 * i / count)]


def spot_head():
    profile = [(.3, .09, 3), (.288, .15, 4)] + [(y, r, n) for y, r, n in reversed(fins(.08, .275, 7, .19, 4))]
    profile += [(.06, .2, 4), (-.06, .2, 3), (-.1, .197, 2.4), (-.17, .19, 2), (-.2, .185, 2), (-.215, .175, 2)]
    return ([(BODY, loft(profile)), (GLASS, loft([(-.2, .172, 2), (-.224, .172, 2), (-.23, .165, 2)])),
             (BLACK, loft([(-.22, .13, 2), (-.3, .13, 2), (-.318, .124, 2), (-.318, .108, 2), (-.296, .105, 2)])),
             (GLASS, loft([(-.29, .105, 2), (-.302, .085, 2), (-.309, .045, 2)]))] +
            ribs(28, .128, -.295, -.24, .006, .012) +
            [(BLACK, box(-.05, .05, -.03, .0, .194, .206, .003)), (WHITE, box(-.035, .035, -.02, -.01, .2, .208, .001))])


def beam_head():
    egg = [(.305, .06, 2), (.298, .1, 2), (.28, .135, 2), (.24, .165, 2.2), (.17, .195, 2.3), (.08, .218, 2.4), (-.03, .228, 2.4),
           (-.14, .224, 2.2), (-.23, .208, 2), (-.3, .19, 2), (-.33, .18, 2), (-.345, .168, 2), (-.345, .142, 2), (-.3, .133, 2)]
    parts = [(BODY, loft(egg)), (BLACK, loft([(-.255, .209, 2), (-.272, .206, 2)])), (BLACK, loft([(-.31, .19, 2), (-.322, .188, 2)])),
             (ALU, loft([(-.295, .133, 2), (-.3, .133, 2), (-.297, .09, 2)])),
             (GLASS, loft([(-.306, .132, 2), (-.322, .11, 2), (-.33, .065, 2), (-.333, .02, 2)]))]
    # air vents at the back
    for i in range(7):
        parts += turn([(BLACK, box(-.008, .008, .12, .235, .165, .192, .003))], 1, -36 + 12 * i)
        parts += turn([(BLACK, box(-.008, .008, .12, .235, .165, .192, .003))], 1, 144 + 12 * i)
    return parts + [(WHITE, box(-.045, .045, -.09, -.065, .222, .23, .001))]


def optic(x, z, y, r, sides=20):
    """Big lens in front of a bright reflector, facing down"""
    return [(BLACK, loft([(y + .3 * r, r * 1.14, 2), (y, r * 1.14, 2), (y - .06 * r, r * 1.08, 2), (y - .04 * r, r, 2), (y + .12 * r, r * .97, 2)], x, z, sides)),
            (ALU, loft([(y + .2 * r, r * .96, 2), (y + .14 * r, r * .96, 2), (y + .16 * r, r * .5, 2)], x, z, sides)),
            (GLASS, loft([(y + .1 * r, r * .9, 2), (y - .06 * r, r * .72, 2), (y - .12 * r, r * .4, 2), (y - .14 * r, r * .1, 2)], x, z, sides))]


def wash_head():
    profile = [(.17, .1, 2), (.16, .15, 2)] + [(y, r, n) for y, r, n in reversed(fins(.03, .15, 5, .2, 2))]
    profile += [(.02, .235, 2), (-.05, .252, 2), (-.115, .254, 2), (-.137, .245, 2), (-.137, .228, 2), (-.12, .224, 2)]
    parts = [(BODY, loft(profile)), (BLACK, loft([(-.112, .224, 2), (-.121, .222, 2)])), (DETAIL, loft([(-.03, .252, 2), (-.045, .256, 2)]))]
    parts += [knob(.235 * math.cos(a), -.13, .235 * math.sin(a), .007, -.01, 1, ALU, 8) for a in (math.pi * i / 4 for i in range(8))]
    for i in range(7):
        a = math.pi * i / 3
        parts += optic(*((0, 0) if i == 6 else (.15 * math.cos(a), .15 * math.sin(a))), -.126, .058)
    return parts


def par_head():
    profile = [(.206, .06, 2), (.2, .1, 2)] + [(y, r, n) for y, r, n in reversed(fins(.02, .19, 5, .125, 2))]
    profile += [(.01, .14, 2), (-.03, .15, 2), (-.175, .15, 2), (-.183, .146, 2), (-.183, .136, 2), (-.16, .132, 2)]
    return [(BODY, loft(profile))] + leds(-.162, .13, 3)


def par_handle():
    parts = [(DETAIL, box(-.162, .162, .306, .318, -.018, .018, .004))]
    for side in (-1, 1):
        parts.append((DETAIL, box(*sorted((side * .15, side * .162)), .042, .316, -.018, .018, .004)))
        parts.append((DETAIL, box(*sorted((side * .12, side * .162)), .05, .09, -.02, .02, .006)))
    return parts


def geometry(name, parts):
    """One list of triangles for each color, with smooth normals where the surface is almost flat"""
    out = ""
    for material in COLORS:
        faces = [f for m, part in parts if m == material for f in part]
        if not faces:
            continue
        normals, around = [], {}
        for index, (a, b, c) in enumerate(faces):
            n = cross(tuple(x - y for x, y in zip(b, a)), tuple(x - y for x, y in zip(c, a)))
            normals.append(n)
            for p in (a, b, c):
                around.setdefault(tuple(round(x, 5) for x in p), []).append(index)
        positions, vectors, indexes, known = [], [], [], {}
        for index, face in enumerate(faces):
            own = unit(normals[index])
            if own is None:
                continue
            for p in face:
                near = [normals[i] for i in around[tuple(round(x, 5) for x in p)]
                        if unit(normals[i]) and dot(own, unit(normals[i])) > .8]
                n = unit(tuple(map(sum, zip(*near))))
                key = tuple(round(x, 4) for x in p + n)
                if key not in known:
                    known[key] = len(known)
                    positions += p
                    vectors += n
                indexes.append(known[key])
        gid, count = f"{name}-{material}", len(positions) // 3

        def source(kind, values):
            text = " ".join(f"{v:.4f}".rstrip("0").rstrip(".") for v in values)
            return (f'<source id="{gid}-{kind}"><float_array id="{gid}-{kind}-array" count="{len(values)}">{text}'
                    f'</float_array><technique_common><accessor source="#{gid}-{kind}-array" count="{count}" stride="3">'
                    '<param name="X" type="float"/><param name="Y" type="float"/><param name="Z" type="float"/>'
                    '</accessor></technique_common></source>\n')
        out += (f'<geometry id="{gid}" name="{gid}"><mesh>\n' + source("positions", positions) +
                source("normals", vectors) +
                f'<vertices id="{gid}-vertices"><input semantic="POSITION" source="#{gid}-positions"/></vertices>\n'
                f'<triangles material="{material}" count="{len(indexes) // 3}">'
                f'<input semantic="VERTEX" source="#{gid}-vertices" offset="0"/>'
                f'<input semantic="NORMAL" source="#{gid}-normals" offset="0"/>'
                f'<p>{" ".join(map(str, indexes))}</p></triangles></mesh></geometry>\n')
    return out


def node(name, parts, place=(0, 0, 0), children=""):
    used = [m for m in COLORS if any(p[0] == m for p in parts)]
    instances = "".join(
        f'<instance_geometry url="#{name}-{m}"><bind_material><technique_common>'
        f'<instance_material symbol="{m}" target="#{m}"/></technique_common></bind_material></instance_geometry>\n'
        for m in used)
    x, y, z = place
    return (f'<node id="{name}" name="{name}" type="NODE"><matrix sid="transform">1 0 0 {x:.5g} 0 1 0 {y:.5g} 0 0 1 {z:.5g} 0 0 0 1'
            f'</matrix>\n{instances}{children}</node>\n')


def split(parts):
    """The glass lights up: it's apart from the rest"""
    return [p for p in parts if p[0] != GLASS], [p for p in parts if p[0] == GLASS]


def write_head(name, head, base=(), arm=(), place=(0, 0, 0), head_place=(0, 0, 0), handle=()):
    solid_parts, glass = split(head)
    groups = {"base": base, "arm": arm, "head": solid_parts, "glass": glass, "handle": handle}
    nodes = node("head", solid_parts, head_place, node("glass", glass))
    if base:
        nodes = node("base", base, (0, 0, 0), node("arm", arm, place, nodes))
    if handle:
        nodes += node("handle", handle, (0, -.06326137, 0))
    write(name + ".dae", {k: v for k, v in groups.items() if v}, nodes)


def write_bars(name, base, arm, bars):
    groups, nodes, count = {"base": base, "arm": arm}, "", 0
    for i, (pivot, parts, lenses) in enumerate(bars):
        inside = ""
        for place, glass in lenses:
            groups[f"lens{count}"] = glass
            inside += node(f"lens{count}", glass, place)
            count += 1
        groups[f"bar{i}"] = parts
        nodes += node(f"bar{i}", parts, pivot, inside)
    write(name + ".dae", {k: v for k, v in groups.items() if v}, node("base", base, (0, 0, 0), node("arm", arm, (0, 0, 0), nodes)))


def on_plate(picture):
    """Light background: the fixtures are black, and so is the dark theme"""
    from PIL import Image, ImageDraw
    size = picture.width
    plate = Image.new("RGBA", (size * 4, size * 4))
    ImageDraw.Draw(plate).rounded_rectangle((0, 0, size * 4 - 1, size * 4 - 1), size // 2, (205, 211, 219, 255))
    plate = plate.resize((size, size), Image.LANCZOS)
    plate.alpha_composite(picture.resize((size - 8, size - 8), Image.LANCZOS), (4, 4))
    return plate


def preview(path, parts, size=96, turned=-32, raised=22):
    """Small picture of the object, seen from the front, for the lists"""
    import numpy as np
    from PIL import Image
    big = size * 3
    parts = turn(turn(parts, 1, turned), 0, raised)
    points = np.array([p for _, part in parts for f in part for p in f])
    low, high = points.min(0), points.max(0)
    scale = big * .92 / max(high[0] - low[0], high[1] - low[1])
    middle = (low + high) / 2
    picture, depth = np.zeros((big, big, 4), np.uint8), np.full((big, big), -1e9)
    for material, part in parts:
        for face in part:
            normal = unit(cross(tuple(b - a for a, b in zip(face[0], face[1])),
                                tuple(b - a for a, b in zip(face[0], face[2]))))
            if normal is None or normal[2] <= 0:
                continue
            t = np.array(face) - middle
            x, y, z = big / 2 + t[:, 0] * scale, big / 2 - t[:, 1] * scale, t[:, 2]
            x0, x1 = max(int(x.min()), 0), min(int(x.max()) + 2, big)
            y0, y1 = max(int(y.min()), 0), min(int(y.max()) + 2, big)
            area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
            if abs(area) < 1e-9:
                continue
            gx, gy = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5)
            b = ((gx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (gy - y[0])) / area
            c = ((x[1] - x[0]) * (gy - y[0]) - (gx - x[0]) * (y[1] - y[0])) / area
            z = z[0] + b * (z[1] - z[0]) + c * (z[2] - z[0])
            seen = (b >= -1e-6) & (c >= -1e-6) & (b + c <= 1 + 1e-6) & (z > depth[y0:y1, x0:x1])
            light = .45 + .75 * max(0, dot(normal, (-.35, .62, .7)))
            color = [min(255, int(255 * (v * .8 + .12) * light)) for v in COLORS[material]] + [255]
            depth[y0:y1, x0:x1][seen] = z[seen]
            picture[y0:y1, x0:x1][seen] = color
    on_plate(Image.fromarray(picture).resize((size, size), Image.LANCZOS)).save(path, optimize=True)


def write(filename, groups, nodes, folder=os.path.dirname(os.path.abspath(__file__))):
    effects = "".join(
        f'<effect id="{m}-effect"><profile_COMMON><technique sid="common"><phong>'
        f'<diffuse><color>{c[0]} {c[1]} {c[2]} 1</color></diffuse><specular><color>.4 .4 .4 1</color></specular>'
        '<shininess><float>40</float></shininess></phong></technique></profile_COMMON></effect>\n'
        for m, c in COLORS.items())
    materials = "".join(f'<material id="{m}" name="{m}"><instance_effect url="#{m}-effect"/></material>\n' for m in COLORS)
    text = ('<?xml version="1.0" encoding="utf-8"?>\n'
            '<COLLADA xmlns="http://www.collada.org/2005/11/COLLADASchema" version="1.4.1">\n'
            '<asset><unit name="meter" meter="1"/><up_axis>Y_UP</up_axis></asset>\n'
            f'<library_effects>\n{effects}</library_effects>\n<library_materials>\n{materials}</library_materials>\n'
            f'<library_geometries>\n{"".join(geometry(n, p) for n, p in groups.items())}</library_geometries>\n'
            f'<library_visual_scenes><visual_scene id="Scene" name="Scene">\n{nodes}</visual_scene></library_visual_scenes>\n'
            '<scene><instance_visual_scene url="#Scene"/></scene>\n</COLLADA>\n')
    with open(os.path.join(folder, filename), "w", newline="\n") as f:
        f.write(text)


def hybrid_head():
    profile = [(.33, .12, 3), (.315, .17, 4)] + [(y, r, n) for y, r, n in reversed(fins(.08, .3, 7, .2, 6))]
    profile += [(.06, .215, 6), (-.12, .21, 6), (-.15, .19, 3), (-.17, .185, 2), (-.36, .185, 2),
                (-.375, .178, 2), (-.375, .155, 2), (-.345, .15, 2)]
    return [(BODY, loft(profile)), (GLASS, loft([(-.34, .15, 2), (-.352, .13, 2), (-.362, .07, 2)])),
            (DETAIL, loft([(-.2, .191, 2), (-.215, .191, 2)])), (DETAIL, loft([(-.3, .191, 2), (-.315, .191, 2)]))]


def eye_head():
    profile = [(.13, .12, 2), (.12, .18, 2)] + [(y, r, n) for y, r, n in reversed(fins(.02, .11, 4, .215, 2))]
    profile += [(0, .255, 2), (-.11, .258, 2), (-.13, .25, 2), (-.13, .24, 2), (-.1, .235, 2)]
    parts = [(BODY, loft(profile)), (BLACK, loft([(-.095, .236, 2), (-.104, .234, 2)]))]
    for ring, count in ((0, 1), (.098, 6), (.19, 12)):
        for i in range(count):
            a = 2 * math.pi * (i + .5 * (count == 12)) / count
            parts += optic(ring * math.cos(a), ring * math.sin(a), -.108, .04, 14)
    return parts


def panel_head():
    return ([(BODY, box(-.24, .24, -.1, .1, -.24, .24, .015))] +
            [p for i in range(5) for j in range(5) for p in lens(-.184 + i * .092, -.184 + j * .092, -.115, .037)])


def lens(x, z, y, r, sides=16):
    """Round lens with its rim, facing down"""
    return [(DETAIL, loft([(y + .02, r * 1.2, 2), (y, r * 1.2, 2), (y, r, 2), (y + .008, r, 2)], x, z, sides)),
            (GLASS, loft([(y + .01, r, 2), (y - .002, r * .7, 2), (y - .006, r * .3, 2)], x, z, sides))]


def row(count, step, y, r, z=0):
    return [p for i in range(count) for p in lens((i - (count - 1) / 2) * step, z, y, r)]


def yoke(half, top, pivot, depth=.02):
    """Bracket to hang a fixture"""
    parts = [(DETAIL, box(-half - .006, half + .006, top - .006, top, -depth, depth, .002))]
    for side in (-1, 1):
        parts.append((DETAIL, box(*sorted((side * half, side * (half + .006))), pivot - .03, top, -depth, depth, .002)))
        parts.append((BLACK, turn(move([(BLACK, loft([(0, .022, 2), (.02, .022, 2)], sides=10))]), 2,
                                  -90 * side)[0][1]))
        parts[-1] = move([parts[-1]], side * half, pivot)[0]
    return parts


def feet_base(half, y0, y1, depth):
    return [(BODY, box(-half, half, y0, y1, -depth, depth, .008)),
            (SCREEN, box(-.05, .05, y0 + .02, y1 - .015, depth - .002, depth + .002, .001))]


# Fixtures with a fixed size, in meters: (base, arm, head) for the ones that move, otherwise the head only
# Fixtures with several lenses: (base, arm, bars). "arm" turns with the pan, and each bar around its pivot with the tilt.
# A bar is (pivot, parts, lenses), and a lens (place where the light leaves, glass around this place).
def lens_bar(half, radius, count, step, r):
    """Bar with a row of lenses"""
    front = -radius - .004
    outline = [(radius * 1.02 * math.cos(math.radians(a)), radius * .98 * math.sin(math.radians(a))) for a in range(-20, 201, 20)]
    outline = [(z, y) for z, y in outline] + [(-radius * .98, front), (radius * .98, front)]
    parts = [(BODY, solid([[(x, y, z) for z, y in outline] for x in (-half, half)]))]
    parts += [knob(s * half, 0, 0, radius * .55, s * .02, 0, ALU, 18) for s in (-1, 1)]
    xs = [(i - (count - 1) / 2) * step for i in range(count)]
    lenses = []
    for x in xs:
        rim, glass = split(optic(0, 0, 0, r))
        parts += move(rim, x, front - .002)
        lenses.append(((x, front - .002, 0), glass))
    # screws between the lenses
    parts += [knob(x + step / 2, front + .001, z, r * .07, -.003, 1, ALU, 8) for x in xs[:-1] for z in (-radius * .8, radius * .8)]
    return parts, lenses


def moving_bar():
    foot = [(BODY, rbox(-.5, .5, .06, .13, -.065, .065, .012))] + panel(.13, .026, .095, .066, .5)
    foot += [(BODY, side_arm(*sorted((s * .47, s * .5)), .08, -.005, .055, .05)) for s in (-1, 1)]
    foot += [(BLACK, loft([(.128, .018, 2), (.14, .016, 2)], x, z, 12)) for x in (-.42, .42) for z in (-.04, .04)]
    return foot, [], [((0, -.005, 0), *lens_bar(.445, .05, 8, .11, .044))]


def twin_bars(w, h, r):
    """Two bars that tilt, each with four lenses, between two round cheeks"""
    d = r * 1.62                                  # distance between the middle and each bar
    pivot, radius = -h * .22, r * 1.2
    back, wide = d * .95, d + radius * .95
    body = [(back, h * .5), (wide, h * .06), (wide * .92, -h * .06), (-wide * .92, -h * .06), (-wide, h * .06), (-back, h * .5)]
    foot = [(BODY, solid([[(x, y, z) for z, y in body] for x in (-w * .47, w * .47)]))]

    # the cheeks: a round shape around the axis of each bar, and a hollow between them
    lobe = radius * 1.06
    outline = [(-back, h * .5), (back, h * .5)]
    outline += [(d + lobe * math.cos(math.radians(a)), pivot + lobe * math.sin(math.radians(a))) for a in range(30, -121, -15)]
    outline += [(0, pivot + lobe * .1)]
    outline += [(-d - lobe * math.cos(math.radians(a)), pivot + lobe * math.sin(math.radians(a))) for a in range(-120, 31, 15)]
    for s in (-1, 1):
        a, b = sorted((s * w * .425, s * w * .5))
        foot.append((BODY, solid([[(x, pivot + (y - pivot) * k, z * k) for z, y in outline]
                                  for x, k in ((a, .96), (a + .004, 1), (b - .004, 1), (b, .94))])))
        foot += [knob(s * w * .498, pivot, z, r * .3, s * .004, 0, DETAIL, 16) for z in (-d, d)]
        foot += [knob(s * w * .497, h * .38, z, r * .1, s * .004, 0, ALU, 8) for z in (-back * .7, back * .7)]
    # screen, buttons and connectors on the sloping sides
    slope = math.degrees(math.atan2(wide - back, h * .44))
    front = move(turn(panel(w * .19, h * .15, 0, 0, .5), 0, slope), w * .17, h * .27, (back + wide) / 2 + .002)
    behind = [knob(x, 0, 0, h * .1, .008, 2, BLACK, 16) for x in (-w * .3, -w * .2)]
    behind += [knob(x, 0, 0, h * .065, .01, 2, ALU, 14) for x in (-w * .3, -w * .2)]
    foot += front + move(turn(behind, 0, slope), 0, h * .27, (back + wide) / 2)
    foot += turn(move(turn(behind, 0, slope), 0, h * .27, (back + wide) / 2), 1, 180)
    parts, lenses = lens_bar(w * .4, r * 1.12, 4, w * .197, r)
    return foot, [], [((0, pivot, z), parts, lenses) for z in (d, -d)]


def twin_beam():
    return twin_bars(.47, .15, .041)


def beam_arm():
    # five heads that turn on themselves, on an arm that turns on its base
    foot = [(BODY, rbox(-.15, .15, .055, .125, -.085, .085, .012))] + panel(.135, .027, .09, .086, .5)
    foot += [(BLACK, loft([(.122, .016, 2), (.135, .014, 2)], x, z, 12)) for x in (-.12, .12) for z in (-.06, .06)]
    for s in (-1, 1):
        foot += [(BODY, rbox(*sorted((s * .145, s * .185)), .07, .11, z - .012, z + .012, .008)) for z in (-.06, .06)]
        foot.append((BODY, rbox(*sorted((s * .172, s * .192)), .072, .108, -.072, .072, .008)))
    turning = [(ALU, loft([(.034, .06, 2), (.057, .06, 2)]))] + ribs(40, .06, .036, .055, .0016, .004, ALU)
    turning += [(BODY, rbox(-.325, .325, -.005, .036, -.05, .05, .008)), (DETAIL, box(-.06, .06, .002, .026, .049, .052, .001)),
                (WHITE, box(-.05, .05, .009, .019, .0505, .0535, .0005))]
    for i in range(6):
        x = (i - 2.5) * .122
        turning.append((BODY, side_arm(x - .017, x + .017, .01, -.068, .052, .052)))
        turning += [knob(x, y, .05, .004, .004, 2, ALU, 8) for y in (-.01, -.045)]
        turning += [knob(x, y, -.05, .004, -.004, 2, ALU, 8) for y in (-.01, -.045)]
    bars = []
    for i in range(5):
        head = [(BODY, turn([(BODY, loft([(-.041, .046, 5), (-.036, .05, 5), (.036, .05, 5), (.041, .046, 5)]))], 2, 90)[0][1])]
        head += [(BLACK, box(-.038, .038, .02, .054, -.044 + k * .011, -.04 + k * .011, .001)) for k in range(8)]
        rim, glass = split(optic(0, 0, 0, .036))
        bars.append((((i - 2) * .122, -.068, 0), head + move(rim, 0, -.052), [((0, -.052, 0), glass)]))
    return foot, turning, bars


def spider():
    return twin_bars(.28, .115, .025)


def par_flat():
    return ([(BLACK, loft([(.04, .08, 2), (.035, .1, 2), (.0, .11, 2), (-.03, .11, 2), (-.036, .104, 2),
                           (-.036, .098, 2), (-.026, .096, 2)]))] + leds(-.027, .095, 1) + yoke(.112, .14, 0))


def par_can():
    can = [(.22, .03, 2), (.215, .06, 2), (.16, .075, 2), (.12, .105, 2), (-.2, .105, 2), (-.205, .112, 2),
           (-.215, .112, 2), (-.215, .1, 2), (-.18, .098, 2)]
    return ([(ALU, loft(can)), (GLASS, loft([(-.17, .098, 2), (-.185, .08, 2), (-.195, .04, 2)]))] +
            yoke(.112, .27, 0))


def par_doors():
    parts = [(BLACK, loft([(.13, .07, 3), (.125, .09, 3), (-.09, .095, 2.4), (-.1, .1, 2), (-.1, .09, 2), (-.08, .088, 2)])),
             (WHITE, loft([(-.075, .088, 2), (-.082, .05, 2)]))]
    for i in range(4):
        door = turn([(BLACK, box(-.07, .07, -.13, 0, -.002, .002, .001))], 0, -35)
        parts += turn(move(door, 0, -.1, .1), 1, 90 * i)
    return parts + yoke(.102, .2, .02)


def wall_spot():
    return [(DETAIL, loft([(.12, .045, 2), (.115, .05, 2), (-.115, .05, 2), (-.12, .045, 2), (-.12, .038, 2),
                           (-.1, .036, 2)], 0, 0, 24)),
            (GLASS, loft([(-.095, .036, 2), (-.105, .02, 2)], 0, 0, 24)),
            (DETAIL, box(-.03, .03, -.05, .05, -.09, -.04, .004)), (DETAIL, box(-.045, .045, -.08, .08, -.1, -.088, .004))]


def uplight():
    return ([(BLACK, box(-.1, .1, -.06, .06, -.1, .1, .02)), (DETAIL, box(-.085, .085, -.064, -.055, -.085, .085, .004)),
             (SCREEN, box(-.04, .04, -.02, .02, .098, .102, .001))] +
            [p for x in (-.042, .042) for z in (-.042, .042) for p in lens(x, z, -.068, .032)])


def wall_washer():
    return ([(BODY, box(-.5, .5, -.035, .035, -.035, .035, .008))] + row(12, .08, -.036, .024) +
            [(DETAIL, box(x - .015, x + .015, .0, .07, -.04, .04, .003)) for x in (-.35, .35)])


def uv_bar():
    return [(BLACK, box(-.5, .5, -.03, .05, -.05, .05, .008)), (WHITE, tube((-.47, -.035, 0), (.47, -.035, 0), .013, 12)),
            (BLACK, box(-.5, -.47, -.055, .03, -.05, .05, .004)), (BLACK, box(.47, .5, -.055, .03, -.05, .05, .004))]


def led_tube():
    return [(WHITE, tube((-.48, 0, 0), (.48, 0, 0), .022, 16)), (BLACK, tube((-.52, 0, 0), (-.48, 0, 0), .024, 16)),
            (BLACK, tube((.48, 0, 0), (.52, 0, 0), .024, 16))]


def flood():
    parts = [(BODY, box(-.18, .18, -.04, .02, -.13, .13, .01)), (WHITE, box(-.16, .16, -.044, -.036, -.11, .11, .002))]
    return parts + [(DETAIL, box(x - .004, x + .004, .015, .06, -.11, .11, .002))
                    for x in (-.15, -.1, -.05, 0, .05, .1, .15)] + yoke(.182, .12, 0)


def pinspot():
    return ([(BLACK, loft([(.07, .025, 2), (.065, .04, 2), (0, .055, 2), (-.06, .06, 2), (-.065, .055, 2), (-.05, .052, 2)])),
             (GLASS, loft([(-.045, .052, 2), (-.055, .03, 2)]))] + yoke(.062, .1, 0))


def party_bar():
    # four spots under a bar
    parts = [(BODY, rbox(-.5, .5, .05, .1, -.04, .04, .01)), (BODY, rbox(-.05, .05, .1, .16, -.06, .06, .01)),
             (WHITE, box(-.09, .09, .068, .082, .039, .0415, .0005))]
    lenses = []
    for x in (-.4, -.14, .14, .4):
        spot, glass = split(move(par_flat(), 0, 0, 0, .9))
        parts += move(spot, x, -.09)
        lenses.append(((x, -.126, 0), move(glass, 0, .036)))
    return parts, [], [((0, 0, 0), [], lenses)]


def fresnel():
    parts = [(BODY, box(-.12, .12, -.13, .13, -.12, .12, .02)), (GLASS, loft([(-.12, .085, 2), (-.135, .07, 2), (-.142, .03, 2)])),
             (DETAIL, box(-.06, .06, .13, .15, -.08, .08, .006))]
    for i in range(4):
        door = turn([(BLACK, box(-.09, .09, -.14, 0, -.002, .002, .001))], 0, -30)
        parts += turn(move(door, 0, -.13, .115), 1, 90 * i)
    return parts + yoke(.122, .26, 0)


def profile_spot():
    parts = [(BODY, loft([(.33, .07, 3), (.32, .1, 4), (.08, .11, 4), (.06, .075, 2), (-.3, .075, 2), (-.31, .085, 2),
                          (-.34, .085, 2), (-.34, .07, 2), (-.31, .068, 2)])),
             (GLASS, loft([(-.3, .068, 2), (-.315, .05, 2), (-.325, .02, 2)])),
             (DETAIL, loft([(-.05, .08, 2), (-.09, .08, 2)]))]
    parts += [(DETAIL, box(-.006, .006, .02, .05, .07, .16, .002)), (DETAIL, box(.07, .16, .02, .05, -.006, .006, .002))]
    return parts + yoke(.112, .36, .1)


def follow_spot():
    parts = [(BODY, loft([(.4, .1, 4), (.38, .13, 5), (.05, .14, 5), (.02, .1, 2), (-.36, .1, 2), (-.38, .11, 2),
                          (-.4, .11, 2), (-.4, .09, 2), (-.37, .088, 2)])),
             (GLASS, loft([(-.36, .088, 2), (-.375, .06, 2)])), (DETAIL, box(-.09, .09, .1, .3, .138, .16, .005)),
             (BLACK, tube((-.1, .42, .1), (.1, .42, .1), .012)), (BLACK, tube((-.1, .3, .1), (-.1, .42, .1), .01)),
             (BLACK, tube((.1, .3, .1), (.1, .42, .1), .01))]
    return parts + yoke(.142, .2, .1)


def blinder():
    parts = [(BODY, box(-.2, .2, -.03, .07, -.2, .2, .01)), (DETAIL, box(-.21, .21, -.04, -.03, -.21, .21, .003))]
    parts += [p for x in (-.1, .1) for z in (-.1, .1) for p in lens(x, z, -.055, .078, 24)]
    return parts + yoke(.212, .18, .02)


def laser():
    return ([(BODY, box(-.12, .12, -.09, .09, -.07, .07, .008)), (BLACK, box(-.05, .05, -.094, -.088, -.03, .03, .002)),
             (RED, box(.07, .095, -.093, -.088, -.012, .012, .002))] +
            [(DETAIL, box(-.121 - .004, .125, y - .003, y + .003, -.074, .074, .001)) for y in (0, .02, .04, .06)] +
            yoke(.128, .15, 0))


def derby_box():
    parts = [(BODY, box(-.16, .16, -.02, .1, -.1, .1, .01)), (DETAIL, loft([(-.02, .095, 2), (-.03, .09, 2)]))]
    parts += [p for x, z in [(0, 0)] + [(.06 * math.cos(i * math.pi / 3), .06 * math.sin(i * math.pi / 3)) for i in range(6)]
              for p in lens(x, z, -.045, .022, 12)]
    return parts


def derby():
    return derby_box() + yoke(.162, .17, .04)


def prism(outline, y0, y1):
    """Outline in x and z, extruded along y"""
    return solid([[(x, y, z) for x, z in outline] for y in (y0, y1)])


def multi_beam():
    # square box with cut corners: a block of lenses surrounded by five mirrors
    w, h, c = .135, .106, .028
    octagon = [(-w + c, -h), (w - c, -h), (w, -h + c), (w, h - c), (w - c, h), (-w + c, h), (-w, h - c), (-w, -h + c)]
    parts = [(BLACK, prism(octagon, -.088, .088)), (DETAIL, box(-.034, .034, -.11, -.088, -.034, .034, .002))]
    parts += [(GLASS, box(x - .002, x + .002, -.113, -.109, -.032, .032, .0005)) for x in (i * .0062 for i in range(-5, 6))]
    for i in range(5):
        mirror = move([(ALU, box(-.034, .034, -.094, -.087, -.018, .018, .001))], 0, 0, .074)
        parts += turn(mirror, 1, 72 * i)
    return parts + yoke(.138, .17, 0)


def moonflower():
    # wide sheet metal box, open like a fan: four big lenses, each one turned a little more to the side
    front = [(-.2375, .0), (-.13, -.075), (0, -.1), (.13, -.075), (.2375, .0)]
    parts = [(BODY, solid([[(x * k, y * k + .02 * (1 - k), z) for x, y in front + [(.115, .15), (-.115, .15)]]
                           for z, k in ((-.085, .97), (-.08, 1), (.08, 1), (.085, .97))]))]
    for (x0, y0), (x1, y1) in zip(front, front[1:]):
        x, y, angle = (x0 + x1) / 2, (y0 + y1) / 2, math.degrees(math.atan2(y1 - y0, x1 - x0))
        side = [(BLACK, box(-.059, .059, -.006, .002, -.074, .074, .003))] + optic(0, 0, -.008, .044, 28)
        side += [knob(a, -.006, b, .004, -.004, 1, ALU, 8) for a in (-.052, .052) for b in (-.066, .066)]
        parts += move(turn(side, 2, angle), x, y)
    # name on the top plate, screen and connectors on the short side at the back
    parts += [(WHITE, box(-.045, .015, -.02, -.008, .083, .0865, .0005)), (WHITE, box(-.06, .06, -.05, -.032, .083, .0865, .0005))]
    parts += turn(move(panel(.055, .018, 0, 0, .5), 0, .03, .15), 0, -90)
    parts += [knob(x, .148, .04, .014, .01, 1, BLACK, 16) for x in (-.06, -.02)]
    parts += [knob(s * x, y, .084, .004, .004, 2, ALU, 8) for s in (-1, 1) for x, y in ((.1, .12), (.2, .015), (.03, .1))]
    # the bracket is screwed on the top plate: two ears, two big knobs and an arch.
    # It leans by 45 degrees, to be vertical when the lights point at the dance floor
    for s in (-1, 1):
        parts += [(BLACK, solid([[(s * x, y, z) for y, z in ((.035, .084), (.14, .084), (.128, .122), (.108, .136), (.09, .13))]
                                 for x in (.06, .063)]))]
        parts += [(BLACK, box(*sorted((s * .042, s * .063)), y - .011, y + .011, .084, .088, .001)) for y in (.05, .128)]
        parts += [knob(s * .05, y, .087, .005, .003, 2, ALU, 8) for y in (.05, .128)]
        parts += [knob(s * .058, .11, .12, .005, s * .024, 0, ALU, 10), knob(s * .076, .11, .12, .021, s * .024, 0, BLACK, 18)]
    arch = [(.066, -.012), (.066, .145), (.061, .163), (.048, .176), (.03, .181)]
    arch += [(-x, y) for x, y in reversed(arch)]
    strips = [(BLACK, solid([[(x * k, y - (1 - k) * .06, z) for x, y in (a, b) for z in ((-.011, .011) if (x, y) == a else (.011, -.011))]
                             for k in (.96, 1)])) for a, b in zip(arch, arch[1:])]
    return parts + move(turn(strips, 0, 45), 0, .11, .12)


def party_derby():
    # bar with two spots in the middle and two derbys at the ends
    parts = [(BODY, rbox(-.5, .5, .05, .1, -.04, .04, .01)), (BODY, rbox(-.05, .05, .1, .16, -.06, .06, .01)),
             (WHITE, box(-.09, .09, .068, .082, .039, .0415, .0005))]
    for x in (-.14, .14):
        parts += move(par_flat(), x, -.09, 0, .9)
    for x in (-.4, .4):
        parts += move(derby_box(), x, -.045, 0, .72)
        parts += [(DETAIL, box(*sorted((x + s * .118, x + s * .124)), -.02, .055, -.012, .012, .002)) for s in (-1, 1)]
    return parts


def led_ball():
    # half ball full of lenses
    parts = [(BLACK, loft([(.08, .09, 2), (.07, .125, 2), (0, .13, 2), (-.01, .115, 2)], sides=28)),
             (GLASS, loft([(-.01, .11, 2), (-.05, .1, 2), (-.09, .065, 2), (-.108, .02, 2)], sides=28))]
    for tilt, count in ((18, 5), (45, 10), (68, 14)):
        for i in range(count):
            parts += turn(turn(lens(0, 0, -.112, .013, 10), 0, tilt), 1, 360 * i / count)
    return parts + yoke(.133, .18, .04)


def roller():
    # turning barrel covered with mirrors
    parts = [(BLACK, box(-.24, .24, .02, .13, -.1, .1, .01))]
    parts += [(BLACK, box(*sorted((s * .215, s * .24)), -.1, .03, -.07, .07, .006)) for s in (-1, 1)]
    for i in range(16):
        for j in range(10):
            mirror = [(ALU if (i + j) % 3 else WHITE, box(-.02, .02, -.075, -.07, -.0125, .0125, .0005))]
            parts += move(turn(mirror, 0, 22.5 * i + (j % 2) * 11), -.189 + j * .042, -.03)
    return parts + yoke(.243, .2, .08)


def led_panel():
    parts = [(BLACK, box(-.25, .25, -.03, .05, -.25, .25, .008))]
    return parts + [p for i in range(5) for j in range(5) for p in lens(-.19 + i * .095, -.19 + j * .095, -.045, .038)]


def sunstrip():
    return ([(BLACK, box(-.5, .5, -.03, .05, -.045, .045, .006))] + row(10, .096, -.045, .038) +
            [(DETAIL, box(x - .015, x + .015, .05, .08, -.03, .03, .003)) for x in (-.35, .35)])


def mirror_ball():
    parts, r, rows = [(BLACK, tube((0, .2, 0), (0, .32, 0), .004)), (BLACK, loft([(.36, .05, 2), (.32, .05, 2)], sides=16))], .2, 14
    for i in range(rows):
        a0, a1 = (math.pi * (i + k) / rows for k in (.04, .96))
        count = max(4, round(2 * math.pi * r * math.sin((a0 + a1) / 2) / (math.pi * r / rows)))
        for j in range(count):
            b0, b1 = (2 * math.pi * (j + k) / count for k in (.04, .96))

            def point(a, b, k):
                return (k * r * math.sin(a) * math.cos(b), k * r * math.cos(a), k * r * math.sin(a) * math.sin(b))
            corners = ((a0, b0), (a0, b1), (a1, b1), (a1, b0))
            # some mirrors are darker: it looks like reflections
            parts.append((WHITE if (i * 7 + j * 5) % 4 == 0 else ALU if (i + j) % 3 else GLASS,
                          solid([[point(a, b, .97) for a, b in corners], [point(a, b, 1) for a, b in corners]])))
    return parts


def nozzle_box(w, h, d, *more):
    return [(BLACK, box(-w, w, -h, h, -d, d, .012)), (SCREEN, box(-.045, .045, -h * .3, h * .3, d - .002, d + .002, .001))] + list(more)


def co2_jet():
    return nozzle_box(.13, .07, .13, (ALU, tube((0, .07, 0), (0, .2, 0), .022, 12)), (ALU, loft([(.2, .035, 2), (.24, .042, 2)], sides=16)),
                      (RED, tube((.13, 0, -.05), (.2, 0, -.05), .012)), (DETAIL, box(-.15, .15, -.075, -.068, -.15, .15, .003)))


def co2_gun():
    # held in the hands: the light and the jet go down like the other fixtures
    ring = [p for i in range(8) for p in lens(.05 * math.cos(i * math.pi / 4), .05 * math.sin(i * math.pi / 4), -.36, .014, 8)]
    return [(BLACK, loft([(-.2, .06, 2), (-.33, .075, 2), (-.355, .075, 2)], sides=24)), (BODY, box(-.035, .035, -.22, .2, -.045, .045, .01)),
            (ALU, tube((0, -.35, 0), (0, -.38, 0), .02, 12)), (BLACK, tube((0, .1, .04), (0, .14, .17), .02, 10)),
            (BLACK, tube((0, -.1, .04), (0, -.1, .15), .018, 10)), (RED, box(-.01, .01, .05, .09, .045, .065, .003)),
            (BLACK, tube((0, .2, 0), (0, .36, -.03), .016, 10))] + ring


def spark():
    return nozzle_box(.1, .12, .1, (DETAIL, loft([(.12, .045, 2), (.14, .04, 2), (.14, .025, 2), (.125, .02, 2)], sides=20)),
                      (BLACK, tube((-.07, .19, 0), (.07, .19, 0), .01)), (BLACK, tube((-.07, .11, 0), (-.07, .19, 0), .01)),
                      (BLACK, tube((.07, .11, 0), (.07, .19, 0), .01)))


def confetti():
    barrel = turn([(RED, loft([(0, .06, 2), (.55, .06, 2), (.55, .052, 2), (.5, .05, 2)], sides=20)),
                   (BLACK, loft([(.5, .063, 2), (.53, .063, 2)], sides=20))], 0, 25)
    return nozzle_box(.13, .07, .13) + move(barrel, 0, .04, -.02)


def bubble():
    wheel = [(DETAIL, tube((.0, 0, 0), (.0, 0, .02), .09, 24))]
    wheel += [(GREEN, tube((.065 * math.cos(i * math.pi / 4), .065 * math.sin(i * math.pi / 4), .018),
                           (.065 * math.cos(i * math.pi / 4), .065 * math.sin(i * math.pi / 4), .03), .018, 10)) for i in range(8)]
    return ([(BLACK, box(-.16, .16, -.12, .12, -.1, .1, .012))] + move(wheel, -.04, 0, .1) +
            [(BLACK, tube((-.1, .17, 0), (.1, .17, 0), .01)), (BLACK, tube((-.1, .11, 0), (-.1, .17, 0), .008)),
             (BLACK, tube((.1, .11, 0), (.1, .17, 0), .008))])


def flame():
    return nozzle_box(.15, .1, .15, (ALU, loft([(.1, .05, 2), (.18, .06, 2), (.18, .05, 2), (.12, .04, 2)], sides=20)),
                      (RED, box(-.12, .12, .1, .104, .09, .12, .001)))


def fog_jet():
    # stands on the floor and blows up, with LEDs around the nozzle: turn it to point the light up
    ring = [p for i in range(8) for p in lens(.075 * math.cos(i * math.pi / 4), .075 * math.sin(i * math.pi / 4), -.1, .02, 10)]
    return [(BLACK, box(-.15, .15, -.09, .09, -.15, .15, .015)), (ALU, tube((0, -.085, 0), (0, -.12, 0), .014, 12)),
            (SCREEN, box(-.045, .045, -.02, .04, .148, .152, .001))] + ring


def fan():
    parts = [(BLACK, tube((0, 0, -.06), (0, 0, -.045), .2, 28)), (DETAIL, tube((0, 0, -.045), (0, 0, .06), .035, 14))]
    for i in range(5):
        parts += turn(turn([(DETAIL, box(-.03, .03, .03, .18, -.003, .003, .001))], 1, 30), 2, 72 * i)
    for r in (.07, .12, .17, .21):
        points = [(r * math.cos(i * math.pi / 14), r * math.sin(i * math.pi / 14), .06) for i in range(29)]
        parts += [(BLACK, tube(a, b, .004, 5)) for a, b in zip(points, points[1:])]
    parts += [(BLACK, tube((.2 * math.cos(a), .2 * math.sin(a), -.05), (.21 * math.cos(a), .21 * math.sin(a), .06), .006, 6))
              for a in (i * math.pi / 4 for i in range(8))]
    return parts + [(BLACK, box(-.16, .16, -.25, -.235, -.1, .1, .004)), (BLACK, box(-.02, .02, -.24, -.18, -.055, -.03, .004))]


def other():
    return ([(BODY, box(-.24, .24, -.045, .045, -.15, .15, .006)), (BLACK, box(-.2, -.06, -.025, .025, .148, .153, .001))] +
            [(DETAIL, box(x, x + .03, -.012, .012, .148, .156, .003)) for x in (0, .05, .1, .15)])


MOVING = {"moving_head": spot_head, "moving_head_beam": beam_head, "moving_head_wash": wash_head,
          "moving_head_hybrid": hybrid_head, "moving_head_eye": eye_head, "moving_panel": panel_head}
BARS = (moving_bar, spider, twin_beam, beam_arm, party_bar)
LIGHTS = (par_flat, par_can, par_doors, wall_spot, uplight, wall_washer, uv_bar, led_tube, flood, pinspot,
          fresnel, profile_spot, follow_spot, blinder, derby, co2_gun, fog_jet,
          multi_beam, moonflower, party_derby, led_ball, roller, led_panel, sunstrip, laser)
OTHERS = (mirror_ball, co2_jet, spark, confetti, bubble, flame, fan, other)

if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))

    def picture(name, parts):
        # from below when the light is there, to see the lenses
        lit = name in MOVING or name == "par" or name in (f.__name__ for f in BARS + LIGHTS)
        preview(os.path.join(here, name + ".png"), parts, raised=-28 if lit else 22)

    for name, head in MOVING.items():
        write_head(name, head(), base(), arm(), (0, -.06929266, 0), (0, -.1893958, 0))
        picture(name, base() + move(arm(), 0, -.0693) + move(head(), 0, -.2587))
    write_head("par", par_head(), handle=par_handle())
    picture("par", par_head() + move(par_handle(), 0, -.0633))
    for shape in BARS:
        foot, turning, bars = shape()
        write_bars(shape.__name__, foot, turning, bars)
        parts = foot + turning
        for pivot, bar, lenses in bars:
            parts += move(bar + [p for place, glass in lenses for p in move(glass, *place)], *pivot)
        picture(shape.__name__, parts)
    for shape in LIGHTS:
        write_head(shape.__name__, shape())
        picture(shape.__name__, shape())
    for shape in OTHERS:
        write(shape.__name__ + ".dae", {"base": centered(shape())}, node("base", centered(shape())))
        picture(shape.__name__, shape())
