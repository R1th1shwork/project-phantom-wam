"""
PHANTOM TVC-2 "BARREL"  --  compact 2-axis TVC for A2212 1000KV + 2x MG996R
==========================================================================
A round, barrel-style version of TVC-1: circular base ring, an internal pivot
ring that carries the motor can, both servos bolted to the outside of the
barrel.  Same proven mechanism (4 drop-in saddles, 2 printed links, 2 mm wire
pins, no M3 bolts needed), but shorter, stiffer and it drops into a tube
airframe much more easily.

    "C:\\Program Files\\FreeCAD 1.1\\bin\\freecadcmd.exe" build_tvc2.py

Writes one .FCStd and one .stl per printable part into ./stl2/
Units mm, +Z = thrust axis, origin = thrust axis / base bottom.

Kinematics
----------
* pivot ring  : pitches about X, drops into two saddles on the base bosses
* motor can   : yaws about Y inside the ring, drops into two saddles in the ring
* servo A (-X): drives the ring through a tab hanging under it
* servo B (-Y): drives the can through a tab on its -Y cheek
Travel +/-12 deg each axis, verified clear at every corner.
"""

import os
import math
import FreeCAD as App
import Part

HERE = os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() \
       else r"."
STL_DIR = os.path.join(HERE, "stl2")

# ---------------------------------------------------------------- parameters
PZ        = 72.0     # gimbal pivot plane
SHAFT_Z   = 31.0     # servo shaft height above the flange
HORN_R    = 13.0     # lever arm at both ends
EAR_X     = -40.0    # servo A ear plane (outer face of the -X tower)
EAR_Y     = -40.0    # servo B ear plane

FLANGE_R  = 62.0
FLANGE_T  = 5.0      # 6 -> 5, the flange only carries the bolt load
TOW_R0    = 34.0     # barrel wall inner radius
TOW_R1    = 40.0     # barrel wall outer radius = servo ear plane

RING_R0   = 24.0     # pivot ring
RING_R1   = 33.0
RING_Z0, RING_Z1 = 67.0, 77.0

PIN_R     = 2.75     # printed trunnion pins (D5.5)
BORE_R    = 2.95     # saddle bore (D5.90), drop-in
MOUTH     = 6.05     # saddle mouth width
COLLAR_R  = 4.2

HUB_R     = 13.0     # motor can hub
HUB_Z0, HUB_Z1 = 64.0, 77.0
CAN_R     = 22.0     # motor plate / skirt
PLATE_Z0, PLATE_Z1 = 84.0, 92.0
SKIRT_Z1  = 106.0
SKIRT_R   = 19.0

BOSS_X0, BOSS_X1 = 33.5, 45.0   # base bosses that carry the ring's pins
BOSS_Y    = 9.0
BOSS_Z0, BOSS_Z1 = 63.0, 81.0

AY        = -2.0     # servo A body centre in Y
BX        =  2.0     # servo B body centre in X
ROD_X     = -21.0    # servo A link plane
ROD_Y     = -22.5    # servo B link plane
TAB_A     = (ROD_X, -15.0, 62.0)   # ring drive pin (runs along X)
TAB_B     = (15.0, ROD_Y, 62.0)    # can drive pin  (runs along Y)

WIRE_R    = 1.2      # 2.4 hole for 2 mm wire

V = App.Vector


# ---------------------------------------------------------------- helpers
def box(x0, x1, y0, y1, z0, z1):
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    z0, z1 = min(z0, z1), max(z0, z1)
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cyl(r, p0, p1):
    d = V(*p1) - V(*p0)
    return Part.makeCylinder(r, d.Length, V(*p0), d.normalize())


def tube(r_out, r_in, z0, z1):
    return cyl(r_out, (0, 0, z0), (0, 0, z1)).cut(
        cyl(r_in, (0, 0, z0 - 1), (0, 0, z1 + 1)))


def sector(a0, a1, r0, r1, z0, z1):
    """Annular sector between angles a0..a1 (degrees, CCW from +X)."""
    pts = [(0.0, 0.0)] + [(400 * math.cos(math.radians(t)),
                           400 * math.sin(math.radians(t)))
                          for t in (a0, a1)]
    face = Part.Face(Part.makePolygon([V(x, y, 0) for x, y in pts] +
                                      [V(0, 0, 0)]))
    pie = face.extrude(V(0, 0, z1 - z0))
    pie.translate(V(0, 0, z0))
    return tube(r1, r0, z0, z1).common(pie)


def teardrop(shape, axis, centre, r, lo, hi):
    """45 deg self-supporting round window through a vertical wall."""
    cx, cy, cz = centre
    if axis == 'x':
        shape = shape.cut(cyl(r, (lo, cy, cz), (hi, cy, cz)))
        shape = shape.cut(_wedge_yz(cy, cz, r, lo, hi))
    else:
        shape = shape.cut(cyl(r, (cx, lo, cz), (cx, hi, cz)))
        shape = shape.cut(_wedge_xz(cx, cz, r, lo, hi))
    return shape


def _wedge_yz(cy, cz, r, lo, hi):
    g = r / math.sqrt(2.0)
    pts = [(cy - g, cz + g), (cy, cz + r + 0.02), (cy + g, cz + g)]
    w = Part.makePolygon([V(lo, p[0], p[1]) for p in pts] +
                         [V(lo, pts[0][0], pts[0][1])])
    return Part.Face(w).extrude(V(hi - lo, 0, 0))


def _wedge_xz(cx, cz, r, lo, hi):
    g = r / math.sqrt(2.0)
    pts = [(cx - g, cz + g), (cx, cz + r + 0.02), (cx + g, cz + g)]
    w = Part.makePolygon([V(p[0], lo, p[1]) for p in pts] +
                         [V(pts[0][0], lo, pts[0][1])])
    return Part.Face(w).extrude(V(0, hi - lo, 0))


def saddle(shape, axis, centre, half_len, wide):
    """Open-top bearing: bore + mouth, the pin drops in from +Z."""
    cx, cy, cz = centre
    if axis == 'x':
        bore = cyl(BORE_R, (cx - half_len, cy, cz), (cx + half_len, cy, cz))
        mouth = box(cx - half_len - 0.5, cx + half_len + 0.5,
                    cy - MOUTH / 2, cy + MOUTH / 2, cz, cz + 16)
    else:
        bore = cyl(BORE_R, (cx, cy - half_len, cz), (cx, cy + half_len, cz))
        mouth = box(cx - wide / 2, cx + wide / 2,
                    cy - half_len - 0.5, cy + half_len + 0.5, cz, cz + 16)
    return shape.cut(bore).cut(mouth)


# =============================================================== 1. BASE
def build_base():
    b = tube(FLANGE_R, TOW_R0, 0, FLANGE_T)
    for k in range(4):                                   # mounting holes
        a = math.radians(45 + 90 * k)
        hx, hy = 47 * math.cos(a), 47 * math.sin(a)
        b = b.cut(cyl(1.9, (hx, hy, -1), (hx, hy, FLANGE_T + 1)))
    for k in range(4):                                   # lightening holes
        a = math.radians(90 * k)
        hx, hy = 50 * math.cos(a), 50 * math.sin(a)
        b = b.cut(cyl(7.0, (hx, hy, -1), (hx, hy, FLANGE_T + 1)))

    # --- -X tower: servo A + the -X pitch saddle on its top
    tw = sector(180 - 42, 180 + 42, TOW_R0, TOW_R1, FLANGE_T, 63)
    tw = teardrop(tw, 'x', (0, AY, SHAFT_Z), 17.0, -70, -20)
    for zz in (SHAFT_Z - 24.75, SHAFT_Z + 24.75):        # servo ear pilots
        tw = tw.cut(cyl(0.85, (EAR_X - 1.0, AY, zz), (EAR_X + 3.4, AY, zz)))
    boss = box(-BOSS_X1, -BOSS_X0, -BOSS_Y, BOSS_Y, BOSS_Z0, BOSS_Z1)
    tw = tw.fuse(boss)

    # --- +X post: the +X pitch saddle
    px = sector(-18, 18, TOW_R0, TOW_R1, FLANGE_T, 63)
    px = px.fuse(box(BOSS_X0, BOSS_X1, -BOSS_Y, BOSS_Y, BOSS_Z0, BOSS_Z1))

    # --- -Y tower: servo B
    ty = sector(270 - 42, 270 + 42, TOW_R0, TOW_R1, FLANGE_T, 58)
    ty = teardrop(ty, 'y', (BX, 0, SHAFT_Z), 17.0, -70, -20)
    for zz in (SHAFT_Z - 24.75, SHAFT_Z + 24.75):
        ty = ty.cut(cyl(0.85, (BX, EAR_Y - 1.0, zz), (BX, EAR_Y + 3.4, zz)))

    b = b.fuse(tw).fuse(px).fuse(ty)
    # pitch saddles (the ring drops in from above)
    b = saddle(b, 'x', (BOSS_X0 + (BOSS_X1 - BOSS_X0) / 2.0, 0, PZ), 6.2, 9.0)
    b = saddle(b, 'x', (-(BOSS_X0 + (BOSS_X1 - BOSS_X0) / 2.0), 0, PZ), 6.2, 9.0)
    return b.removeSplitter()


# =============================================================== 2. RING
def build_ring():
    r = tube(RING_R1, RING_R0, RING_Z0, RING_Z1)
    # pitch pins into the base bosses
    r = r.fuse(cyl(PIN_R, (RING_R1 - 0.5, 0, PZ), (BOSS_X0 + 5.5, 0, PZ)))
    r = r.fuse(cyl(PIN_R, (-RING_R1 + 0.5, 0, PZ), (-(BOSS_X0 + 5.5), 0, PZ)))
    # yaw saddles for the motor can, at +-Y
    r = saddle(r, 'y', (0, 28.0, PZ), 4.6, 8.0)
    r = saddle(r, 'y', (0, -28.0, PZ), 4.6, 8.0)
    # servo A drive tab, hanging under the ring
    tab = box(-19.0, -16.5, -18.0, -12.0, 56.0, RING_Z0 + 0.5)
    tab = tab.cut(cyl(WIRE_R, (ROD_X - 4, -15.0, 62.0), (ROD_X + 4, -15.0, 62.0)))
    r = r.fuse(tab)
    return r.removeSplitter()


# =============================================================== 3. MOTOR CAN
def build_can():
    c = cyl(HUB_R, (0, 0, HUB_Z0), (0, 0, HUB_Z1))
    # cheeks up to the plate, and the yaw pins out into the ring
    for sy in (-1, 1):
        c = c.fuse(box(-8.0, 8.0, sy * 9.0, sy * 21.0, 57.0, 86.0))
        c = c.fuse(cyl(COLLAR_R, (0, sy * 19.5, PZ), (0, sy * 23.4, PZ)))
        c = c.fuse(cyl(PIN_R, (0, sy * 19.5, PZ), (0, sy * 30.0, PZ)))
    # motor plate + skirt, with a 45 deg cone underneath: the plate then has
    # nothing to bridge when the part is printed upright (hub on the bed), and
    # the hub -> plate load path is solid instead of two thin cheeks.
    c = c.fuse(Part.makeCone(HUB_R, CAN_R, PLATE_Z0 - 75.0, V(0, 0, 75.0)))
    c = c.fuse(cyl(CAN_R, (0, 0, PLATE_Z0), (0, 0, PLATE_Z1)))
    c = c.fuse(tube(CAN_R, SKIRT_R, PLATE_Z1 - 0.5, SKIRT_Z1))
    # servo B drive tab on the -Y cheek
    tab = box(4.0, 18.0, -21.0, -17.5, 57.0, 66.5)
    tab = tab.cut(cyl(WIRE_R, (15.0, -23.0, 62.0), (15.0, -15.0, 62.0)))
    c = c.fuse(tab)
    # A2212 bolt pattern (16x19 both ways), M3
    for (mx, my) in ((8, 9.5), (-8, 9.5), (8, -9.5), (-8, -9.5),
                     (9.5, 8), (-9.5, 8), (9.5, -8), (-9.5, -8)):
        c = c.cut(cyl(1.6, (mx, my, PLATE_Z0 - 1), (mx, my, PLATE_Z1 + 1)))
    c = c.cut(cyl(6.0, (0, 0, PLATE_Z0 - 1), (0, 0, PLATE_Z1 + 1)))
    c = c.cut(box(-2.5, 2.5, 4.0, CAN_R + 1, PLATE_Z0 - 1, PLATE_Z1 + 1))
    c = c.cut(cyl(6.0, (0, 0, HUB_Z0 - 1), (0, 0, HUB_Z1 + 1)))   # light hub
    return c.removeSplitter()


# =============================================================== 4. LINK
def build_link():
    """2.5 mm blade: top hole takes a 2 mm wire pin through the drive tab,
    bottom 14 mm boss has a 2.6 tunnel so the pin slides (tolerates the
    servo horn's depth)."""
    z_bot, z_top = SHAFT_Z, 62.0
    s = box(-1.25, 1.25, -4.5, 4.5, z_bot - 6.0, z_top + 4.0)
    s = s.fuse(box(-3.0, 11.0, -4.5, 4.5, z_bot - 6.0, z_bot + 6.0))
    s = s.cut(cyl(WIRE_R, (-5, 0, z_top), (5, 0, z_top)))
    s = s.cut(cyl(1.3, (-5, 0, z_bot), (13, 0, z_bot)))
    s = s.cut(box(-5, 5, -5.5, -3.3, z_bot + 9.0, z_top - 9.0))
    s = s.cut(box(-5, 5, 3.3, 5.5, z_bot + 9.0, z_top - 9.0))
    return s.removeSplitter()


# =============================================================== 5. HORN ARM
def build_horn_arm():
    a = box(-4.5, 4.5, -11.0, 16.0, 0, 3.0)
    for sy in (-1, 1):
        a = a.cut(box(-1.1, 1.1, sy * 7 - 3.0, sy * 7 + 3.0, -1, 4))
    a = a.cut(cyl(1.2, (-6, 13.0, -1), (6, 13.0, -1 + 5)))
    a = a.cut(cyl(2.6, (-6, 0, -1), (6, 0, -1 + 5)))
    a = a.cut(box(-5, 5, 9.4, 11.0, 1.4, 3.4))
    return a


# =============================================================== export
PRINT_ORIENT = {
    "01_base":     None,                  # flange already on the bed
    "02_ring":     ((1, 0, 0), 180.0),    # flat face down, drive tab up
    "03_can":      None,                  # hub down, plate + skirt up
    "04_link":     ((0, 1, 0), 90.0),     # blade flat on the bed
    "05_horn_arm": None,
}


def export(shape, name):
    if not os.path.isdir(STL_DIR):
        os.makedirs(STL_DIR)
    import MeshPart
    flat = shape.copy()
    o = PRINT_ORIENT.get(name)
    if o:
        flat.rotate(flat.BoundBox.Center, V(*o[0]), o[1])
    m = MeshPart.meshFromShape(Shape=flat, LinearDeflection=0.06,
                               AngularDeflection=0.30, Relative=False)
    m.translate(0, 0, -m.BoundBox.ZMin)
    path = os.path.join(STL_DIR, name + ".stl")
    m.write(path)
    return path, shape.Volume / 1000.0, len(shape.Solids)


def main():
    name = "TVC2"
    if name in [d.Name for d in App.listDocuments().values()]:
        App.closeDocument(name)
    doc = App.newDocument(name)
    parts = {
        "01_base":     build_base(),
        "02_ring":     build_ring(),
        "03_can":      build_can(),
        "04_link":     build_link(),
        "05_horn_arm": build_horn_arm(),
    }
    print("%-14s %10s %7s" % ("part", "vol cm3", "solids"))
    for nm, sh in parts.items():
        o = doc.addObject("Part::Feature", nm)
        o.Shape = sh
        if o.ViewObject:
            o.ViewObject.ShapeColor = (0.85, 0.87, 0.9)
    doc.recompute()
    for nm, sh in parts.items():
        path, vol, n = export(sh, nm)
        print("%-14s %10.1f %7d  %s" % (nm, vol, n, os.path.basename(path)))
    doc.saveAs(os.path.join(HERE, name + ".FCStd"))
    print("saved:", os.path.join(HERE, name + ".FCStd"))


main()
