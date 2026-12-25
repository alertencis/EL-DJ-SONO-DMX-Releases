#!/usr/bin/env python3
"""Generates the meshes of the moving heads and of the LED par for the 3D view.

Usage: python generate.py (writes the .dae files next to this script)
Y is up and the light goes down. The nodes must be named base, arm and head:
the 3D view turns "arm" around Y for the pan, and "head" around X for the tilt.
"""
import math
import os

BODY, DETAIL, GLASS, SCREEN = "body", "detail", "glass", "screen"
COLORS = {BODY: (.2, .2, .22), DETAIL: (.42, .42, .45), GLASS: (.5, .56, .66), SCREEN: (.1, .45, .75)}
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


def base():
    parts = [(BODY, box(-.36, .36, .262, .47, -.28, .28, .035)),
             (DETAIL, box(-.4, -.355, .32, .42, -.14, .14)), (DETAIL, box(.355, .4, .32, .42, -.14, .14)),
             (DETAIL, box(-.2, .2, .3, .43, .275, .292, .006)), (SCREEN, box(-.17, .02, .325, .405, .288, .3, .004)),
             (DETAIL, loft([(.25, .17, 2), (.27, .17, 2)]))]
    parts += [(DETAIL, loft([(.46, .035, 2), (.492, .03, 2)], x, z, 12)) for x in (-.27, .27) for z in (-.2, .2)]
    parts += [(DETAIL, box(x, x + .035, .345, .385, .288, .3, .005)) for x in (.05, .1, .15)]
    return parts


def arm():
    pivot = -.1893958
    parts = [(BODY, box(-.32, .32, .245, .315, -.15, .15, .02))]
    for side in (-1, 1):
        a, b = sorted((side * .262, side * .32))
        parts.append((BODY, side_arm(a, b, .3, pivot, .15, .1)))
        parts.append((DETAIL, side_arm(*sorted((side * .318, side * .328)), .2, pivot, .09, .06)))
        parts.append((DETAIL, box(*sorted((side * .15, side * .27)), pivot - .035, pivot + .035, -.035, .035)))
    return parts


def spot_head():
    profile = [(.3, .1, 3), (.285, .15, 4)] + [(y, r, n) for y, r, n in reversed(fins(.06, .27, 6, .185, 5))]
    profile += [(.04, .195, 5), (-.08, .19, 5), (-.1, .16, 3), (-.115, .145, 2), (-.2, .145, 2), (-.205, .152, 2),
                (-.235, .152, 2), (-.24, .145, 2), (-.318, .138, 2), (-.318, .112, 2), (-.3, .108, 2)]
    return [(BODY, loft(profile)), (GLASS, loft([(-.295, .108, 2), (-.302, .1, 2), (-.308, .06, 2)])),
            (DETAIL, box(-.08, .08, .02, .05, .175, .2, .006))]


def beam_head():
    profile = [(.31, .09, 3), (.295, .14, 4)] + [(y, r, n) for y, r, n in reversed(fins(.08, .28, 7, .165, 4))]
    profile += [(.06, .18, 4), (-.05, .18, 4), (-.075, .17, 2.4), (-.09, .165, 2), (-.33, .165, 2),
                (-.345, .16, 2), (-.345, .138, 2), (-.315, .132, 2)]
    return [(BODY, loft(profile)), (GLASS, loft([(-.31, .132, 2), (-.322, .115, 2), (-.332, .06, 2)])),
            (DETAIL, loft([(-.13, .17, 2), (-.15, .17, 2)])), (DETAIL, loft([(-.27, .17, 2), (-.29, .17, 2)]))]


def wash_head():
    profile = [(.15, .1, 2), (.14, .15, 2)] + [(y, r, n) for y, r, n in reversed(fins(.03, .13, 5, .2, 2))]
    profile += [(.02, .235, 2), (-.09, .25, 2), (-.13, .25, 2), (-.14, .243, 2), (-.14, .222, 2), (-.115, .218, 2)]
    return [(BODY, loft(profile))] + leds(-.117, .216, 2)


def par_head():
    profile = [(.206, .06, 2), (.2, .1, 2)] + [(y, r, n) for y, r, n in reversed(fins(.02, .19, 5, .125, 2))]
    profile += [(.01, .14, 2), (-.03, .15, 2), (-.175, .15, 2), (-.183, .146, 2), (-.183, .136, 2), (-.16, .132, 2)]
    return [(BODY, loft(profile))] + leds(-.162, .13, 2)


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
        positions, vectors = [], []
        for index, face in enumerate(faces):
            own = unit(normals[index])
            if own is None:
                continue
            for p in face:
                near = [normals[i] for i in around[tuple(round(x, 5) for x in p)]
                        if unit(normals[i]) and dot(own, unit(normals[i])) > .8]
                positions += p
                vectors += unit(tuple(map(sum, zip(*near))))
        gid, count = f"{name}-{material}", len(positions) // 3

        def source(kind, values):
            text = " ".join(f"{v:.5g}" for v in values)
            return (f'<source id="{gid}-{kind}"><float_array id="{gid}-{kind}-array" count="{len(values)}">{text}'
                    f'</float_array><technique_common><accessor source="#{gid}-{kind}-array" count="{count}" stride="3">'
                    '<param name="X" type="float"/><param name="Y" type="float"/><param name="Z" type="float"/>'
                    '</accessor></technique_common></source>\n')
        out += (f'<geometry id="{gid}" name="{gid}"><mesh>\n' + source("positions", positions) +
                source("normals", vectors) +
                f'<vertices id="{gid}-vertices"><input semantic="POSITION" source="#{gid}-positions"/></vertices>\n'
                f'<triangles material="{material}" count="{count // 3}">'
                f'<input semantic="VERTEX" source="#{gid}-vertices" offset="0"/>'
                f'<input semantic="NORMAL" source="#{gid}-normals" offset="0"/>'
                f'<p>{" ".join(map(str, range(count)))}</p></triangles></mesh></geometry>\n')
    return out


def node(name, parts, y, children=""):
    used = [m for m in COLORS if any(p[0] == m for p in parts)]
    instances = "".join(
        f'<instance_geometry url="#{name}-{m}"><bind_material><technique_common>'
        f'<instance_material symbol="{m}" target="#{m}"/></technique_common></bind_material></instance_geometry>\n'
        for m in used)
    return (f'<node id="{name}" name="{name}" type="NODE"><matrix sid="transform">1 0 0 0 0 1 0 {y} 0 0 1 0 0 0 0 1'
            f'</matrix>\n{instances}{children}</node>\n')


def write(filename, groups, nodes):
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
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), filename), "w", newline="\n") as f:
        f.write(text)


if __name__ == "__main__":
    for filename, head in (("moving_head.dae", spot_head), ("moving_head_beam.dae", beam_head),
                           ("moving_head_wash.dae", wash_head)):
        groups = {"base": base(), "arm": arm(), "head": head()}
        write(filename, groups,
              node("base", groups["base"], 0, node("arm", groups["arm"], -.06929266,
                                                   node("head", groups["head"], -.1893958))))
    groups = {"head": par_head(), "handle": par_handle()}
    write("par.dae", groups, node("head", groups["head"], 0) + node("handle", groups["handle"], -.06326137))
