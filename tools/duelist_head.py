"""A sculpted duellist in the reference pose. Positions below are in millimetres."""
from math import asin, atan2, cos, exp, pi, radians, sin, tau

import bpy
from mathutils import Color, Vector

SKIN, HAIR = "Misura_skin", "Misura_hair"
INK, LIP, WHITE, IRIS = "Umber", "Russet", "Ivory", "Hazel"
COLOURS = {INK: "211818", LIP: "874b3c", WHITE: "e6d5bd", IRIS: "587876"}


def material(name):
    if name not in bpy.data.materials:
        m = bpy.data.materials.new(name)
        if bpy.app.version < (5, 0, 0):
            m.use_nodes = True
        rgb = [v/255 for v in bytes.fromhex(COLOURS[name])]
        shader = m.node_tree.nodes["Principled BSDF"]
        m.diffuse_color = (*Color(rgb).from_srgb_to_scene_linear(), 1)
        shader.inputs["Base Color"].default_value = m.diffuse_color
        shader.inputs["Roughness"].default_value = .48
    return bpy.data.materials[name]


class Surface:
    """Loft closed cross sections and open strips into a single editable mesh."""
    def __init__(self):
        self.vertices, self.faces, self.slots = [], [], []

    def loft(self, rows, slot, loop=True, flip=False):
        def add(indices):
            self.faces.append(tuple(reversed(indices)) if flip else tuple(indices))
            self.slots.append(slot)
        last = None
        for row in rows:
            ring = list(range(len(self.vertices), len(self.vertices) + len(row)))
            self.vertices.extend(row)
            if last:
                for j in range(0 if loop else 1, len(ring)):
                    add((last[j-1], last[j], ring[j], ring[j-1]))
            elif loop:
                add(ring[::-1])
            last = ring
        if loop:
            add(ring)

    def stroke(self, path, slot, normal=(0, 1, 0), n=6):
        # Swept ellipse along a line of (position, width radius, relief).
        rows = []
        pts = [Vector(p) for p, _, _ in path]
        for i, (p, (_, width, height)) in enumerate(zip(pts, path)):
            tangent = pts[min(i+1, len(pts)-1)] - pts[max(i-1, 0)]
            side = tangent.cross(Vector(normal)).normalized()
            up = side.cross(tangent).normalized()
            rows.append([p + up * (height*cos(tau*j/n)) + side * (width*sin(tau*j/n))
                         for j in range(n)])
        self.loft(rows, slot)

    def oval(self, centre, radius, slot, n=12, tilt=0):
        u, v, w = radius
        a, b, c = centre
        rows = []
        for i in range(7):
            lat = (i-3)*.50
            rows.append([(a+u*cos(lat)*cos(tau*j/n),
                          b+v*cos(lat)*sin(tau*j/n)+tilt*sin(lat),
                          c+w*sin(lat)) for j in range(n)])
        self.loft(rows, slot)

    def finish(self, name):
        obj = bpy.data.objects[name]
        mesh = obj.data
        mesh.clear_geometry()
        mesh.materials.clear()
        slots = list(dict.fromkeys(self.slots))
        for key in slots:
            mesh.materials.append(material(key))
        # Taper the lower face and ears into the original contact volume.
        def fit(x, y, z):
            if name == "head":
                y -= (7*exp(-((z-1594)/22)**2) + 3*exp(-((z-1630)/19)**2))*min(1, max(0, y/80))
                x -= 2*exp(-((abs(x)-84)/7)**2 - ((z-1673)/29)**2)*(1 if x>0 else -1)
            return Vector((x, y, z))*.001-obj.location

        mesh.from_pydata([fit(*v) for v in self.vertices], [], self.faces)
        for face, slot in zip(mesh.polygons, self.slots):
            face.material_index = slots.index(slot)
            face.use_smooth = True
        mesh.update()


# Height, half breadth, front of face, occiput, projection and width of nose.
# The narrow rings at the nose keep it part of the face through a wound.
PROFILE = [
    (1577, 12, 72, 42, 0, 1), (1582, 25, 86, 18, 0, 1),
    (1591, 39, 94, -8, 0, 1), (1601, 51, 95, -21, 0, 1),
    (1610, 58, 92, -39, 0, 1), (1617, 62, 92, -46, 0, 1),
    (1624, 64, 97, -54, 0, 1), (1631, 65, 98, -61, 0, 1),
    (1639, 66, 99, -68, 0, 1), (1648, 68, 100, -72, 2, 6),
    (1653, 70, 99, -75, 7, 7), (1656, 71, 98, -77, 16, 12),
    (1661, 72, 97, -80, 24, 13), (1666, 73, 97, -83, 25, 11),
    (1673, 74, 96, -86, 21, 10), (1682, 75, 96, -90, 16, 10),
    (1691, 75, 95, -92, 11, 10), (1698, 75, 95, -94, 8, 9),
    (1704, 75, 97, -96, 5, 9), (1712, 76, 99, -97, 2, 10),
    (1721, 76, 98, -97, 0, 1), (1735, 76, 95, -96, 0, 1),
    (1748, 74, 90, -94, 0, 1), (1763, 70, 84, -91, 0, 1),
    (1776, 63, 73, -82, 0, 1), (1789, 52, 56, -67, 0, 1),
    (1800, 33, 35, -44, 0, 1), (1806, 12, 12, -20, 0, 1),
]


def sample(z):
    for lo, hi in zip(PROFILE, PROFILE[1:]):
        if z <= hi[0]:
            t = (z-lo[0])/(hi[0]-lo[0])
            return [a+(b-a)*t for a, b in zip(lo, hi)]
    return PROFILE[-1]


def sculpt(row, angle):
    z, r, front, back, nose, spread = row
    x, c = r*sin(angle), cos(angle)
    y = (front + back + c*(front-back))*.5
    if c > 0:
        def swell(cx, cz, w, h):
            return exp(-((abs(x)-cx)/w)**2 - ((z-cz)/h)**2)
        y += nose*exp(-(x/spread)**2)
        y += c*(13*swell(43, 1680, 21, 58) + 7*swell(25, 1610, 11, 26)
                - 10*swell(32, 1695, 18, 12) + 5*swell(31, 1710, 21, 9)
                + 6*swell(13, 1660, 6, 6) - 6*swell(40, 1645, 16, 17))
    return x, y, z


def face(x, z, lift=0):
    row = sample(z)
    y = sculpt(row, asin(x/row[1]))[1]
    return x, y+lift, z


def features(head, s):
    # Almond-shaped eye with a raised lid, a dark upper rim and a swept brow.
    eye = []
    for i in range(17):
        t = i/16
        width = max(.012, sin(pi*t)**.76)
        x, z = s*(15+34*t), 1692+3*t
        eye.append((x, 90-10*t+3*width, z-4*width, z+5*width))
    for k, colour in enumerate((SKIN, WHITE, INK, SKIN)):
        def point(row, top):
            x, y, lower, upper = row
            z = [lower-4, lower, upper, upper+1.5, upper+6][k+top]
            if k+top in (0, 4):
                return face(x, z, -.5)
            return x, y, z
        head.loft([[point(row, t) for row in eye] for t in (0, 1)], colour, False, s>0)
    head.oval((31*s, 89, 1694), (4.8, 1.9, 4.8), IRIS)
    head.oval((31*s, 90, 1694), (3.1, 1.8, 3.4), INK, 10)
    head.oval((31*s+1.5, 91.5, 1695.5), (.9, .6, .9), WHITE, 6)
    head.stroke([(face(x*s, z, 1), r, min(r, 2.4)) for x, z, r in
                 [(11, 1706, 1), (17, 1706, 4), (24, 1707, 4.7), (32, 1709, 4.3),
                  (41, 1711, 3.3), (48, 1710, 2.5), (54, 1707, .3)]], HAIR)
    head.oval((s*10, 108.8, 1657), (4, 2, 1.9), INK, 10)
    # Auricle, recessed bowl and helix.
    head.oval((s*74, 1, 1676), (10, 14, 28), SKIN, tilt=-6)
    head.oval((s*81, 2, 1677), (3.4, 9, 18), LIP, tilt=-4)
    head.stroke([((s*80, 3+11*cos(i*.55)-6*sin(i*.55), 1677+22*sin(i*.55)), 3.4, 3.7)
                 for i in range(10)], SKIN, (s, 0, 0))
    head.stroke([((s*83, y, z), r, r) for y, z, r in
                 [(11, 1668, .6), (5, 1670, 3), (0, 1674, 3), (-2, 1682, 2.6),
                  (1, 1689, 1)]], SKIN, (s, 0, 0))


def beard(head):
    # A pair of narrow lips with a central line, framed by a forked moustache.
    for z, width, lift, colour in [(1627, 4, .2, LIP), (1630, 1, 1.1, INK)]:
        head.stroke([(face(i*4, z-.04*i*i, lift-.08*i*i), .25+width*(1-(i/6)**2), 2.6)
                     for i in range(-6, 7)], colour)
    for s in (-1, 1):
        head.stroke([(face(s*x, z, 1.2), width, depth) for x, z, width, depth in
                    [(0, 1641, 2, 2), (5, 1642, 5, 4), (11, 1641, 6, 5),
                     (17, 1639, 6, 5), (23, 1636, 5, 5), (30, 1634, 4, 4),
                     (37, 1635, 2.5, 3), (41, 1636, .4, 1)]], HAIR, n=9)
    # A short tapered beard, following the jaw into the sideburns.
    outline = [(1577, 0, 109), (1582, 0, 123), (1590, 0, 124),
               (1600, 0, 122), (1610, 0, 115), (1615, 0, 111),
               (1619, 16, 107), (1626, 23, 101), (1634, 27, 97),
               (1642, 32, 94), (1650, 44, 90), (1659, 58, 84),
               (1670, 68, 80), (1684, 70, 80), (1704, 69, 80),
               (1723, 66, 81)]
    for s in (-1, 1):
        rows = []
        for z, first, last in outline:
            row = []
            for i in range(25):
                u = i/24
                a = radians(first+(last-first)*u)
                x, y, _ = sculpt(sample(z), a)
                rise = 1.6 + 3*exp(-((z-1592)/22)**2)
                rise += .48*cos(35*a+.033*z)
                if i == 24 or (i == 0 and first > 0): rise = .8
                row.append((s*(x+rise*sin(a)), y+rise*cos(a), z))
            rows.append(row)
        head.loft(rows, HAIR, False, s>0)
    head.stroke([((0, 98, 1619), 6, 2), ((0, 97, 1614), 4, 4),
                 ((0, 94, 1605), 7, 4)], HAIR)


def coiffure(hair):
    # Hairline, in degrees away from the brow. Its low point at the temples
    # meets the sideburn just in front of the top of each ear.
    profile = [(0, 1759), (13, 1762), (32, 1755), (43, 1742), (54, 1742),
               (63, 1728), (71, 1698), (76, 1694), (81, 1705), (90, 1707),
               (99, 1697), (112, 1677), (136, 1668), (180, 1667)]
    rows = []
    for k in range(-1, 23):
        t = max(k, 0)/22
        row = []
        for j in range(-56, 56):
            deg = j*180/56
            a = radians(deg)
            for (b, low), (end, high) in zip(profile, profile[1:]):
                if abs(deg) <= end:
                    base = low + (high-low)*(abs(deg)-b)/(end-b)
                    break
            base += 1.7*sin(a*3)+1.3*sin(a*11)
            z = base + (1806-base)*sin(t*pi*.5)
            x, y, _ = sculpt(sample(z), a)
            # Swept tufts pass laterally over the crown and narrow at the nape.
            q = atan2(x, z-1703)
            sweep = q*17 + y*.028 + 2.7*cos(y*.022) + .35*sin(q*9)
            ridge = 2*cos(sweep)-.8*cos(2*sweep)
            volume = min(1, t*8)
            base_thickness = 1.4 + 2.5*volume
            depth = -4 if k < 0 else base_thickness + volume*(ridge+1.5)
            crest = 0 if k < 0 else 6.7 + 2.6*sin(q*2) + ridge
            row.append((x + depth*sin(a)*(1-t*t), y+cos(a)*depth*(1-t*t)
                        -2*(1-cos(a))*(1-t), z+crest*t))
        rows.append(row)
    hair.loft(rows, HAIR, True, True)


def build():
    head, hair = Surface(), Surface()
    arc = list(range(0, 60, 3)) + list(range(60, 180, 10))
    angles = [-180]+[-x for x in reversed(arc[1:])]+arc
    head.loft([[sculpt(row, radians(a)) for a in angles] for row in PROFILE], SKIN, True, True)
    for s in (-1, 1):
        features(head, s)
    beard(head)
    coiffure(hair)
    head.finish("head")
    hair.finish("hair")
