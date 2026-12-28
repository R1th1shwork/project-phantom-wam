"""
PHANTOM TVC-3 "SLEEVE"  --  2-axis TVC for A2212 1000KV + 2x MG996R
===================================================================
Simplification of TVC-2 after the BPS.Space approach: the motor is no longer
bolted to an 8-hole motor plate.  It slides into a printed SLEEVE that grips the
can and seats on a floor; thrust presses it down into that floor, so no motor
screws are needed at all.

Three real parts + two small linkage parts:

   01_base    flange, two servo towers, two pitch-saddle bosses
   02_ring    annulus with +-X pitch pins, two drop-in cradles for the sleeve
   03_sleeve  cup that holds the motor, +-Y yaw pins, yaw drive arm
   04_link    printed pushrod blade, 2 mm wire pins at both ends
   05_horn_arm  bolts to the servo horn, unchanged from TVC-2

Motion: ring pitches about X (+-15 deg), sleeve yaws about Y (+-15 deg).
Both joints are drop-in saddles, so the whole thing assembles from above with
no tools, like TVC-1/TVC-2.

    "C:\\Program Files\\FreeCAD 1.1\\bin\\freecadcmd.exe" build_tvc3.py
"""

import os
import math
import FreeCAD as App
import Part

HERE = os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() \
       else r"."
STL_DIR = os.path.join(HERE, "stl3")

# ---------------------------------------------------------------- parameters
PZ        = 76.0     # both pivot axes lie in this plane
SHAFT_Z   = 31.0     # servo output shaft height
EAR_X     = -38.0    # servo A ear plane = outer face of the -X tower
EAR_Y     = -38.0    # servo B ear plane
AY, BX    = -2.0, 2.0

FLANGE_R  = 50.0
FLANGE_T  = 5.0
TOW_R0    = 32.0     # barrel wall inner radius (clearance for the ring)
TOW_R1    = 38.0
BOSS_X0, BOSS_X1 = 30.0, 40.0
BOSS_Y    = 6.0
BOSS_Z0, BOSS_Z1 = 66.0, 86.0

RING_R0, RING_R1 = 20.0, 28.0
RING_Z0, RING_Z1 = 70.0, 83.0

PIN_R     = 2.6      # printed trunnion pins (D5.2)
BORE_R    = 3.0      # saddle bore (D6.0) - loose so the pin can tilt
MOUTH     = 6.2      # drop-in slot width (yaw cradles)
MOUTH_W   = 8.8      # pitch saddle slot: must pass the D8.4 collars
COLLAR_R  = 4.2

SLEEVE_RI = 14.2     # A2212 is D27.8 -> 28.4 slip fit
SLEEVE_RO = 17.2
SLEEVE_Z0, SLEEVE_Z1 = 64.0, 98.0
FLOOR_Z1  = 67.0     # motor seats here; thrust pushes it down onto this floor
REL_R     = 8.0      # relief for the motor's rear boss + phase wires

ROD_X     = -21.0    # pushrod plane, servo A (pitch)
ROD_Y     = -25.5    # pushrod plane, servo B (yaw)
LINK_TOP  = 66.0     # link upper hole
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
    pts = [(0.0, 0.0)] + [(400 * math.cos(math.radians(t)),
                           400 * math.sin(math.radians(t))) for t in (a0, a1)]
    face = Part.Face(Part.makePolygon([V(x, y, 0) for x, y in pts] + [V(0, 0, 0)]))
    pie = face.extrude(V(0, 0, z1 - z0))
    pie.translate(V(0, 0, z0))
    return tube(r1, r0, z0, z1).common(pie)


def teardrop(shape, axis, centre, r, lo, hi):
    cx, cy, cz = centre
    g = r / math.sqrt(2.0)
    if axis == 'x':
        shape = shape.cut(cyl(r, (lo, cy, cz), (hi, cy, cz)))
        pts = [(cy - g, cz + g), (cy, cz + r + 0.02), (cy + g, cz + g)]
        w = Part.makePolygon([V(lo, p[0], p[1]) for p in pts] +
                             [V(lo, pts[0][0], pts[0][1])])
        return shape.cut(Part.Face(w).extrude(V(hi - lo, 0, 0)))
    shape = shape.cut(cyl(r, (cx, lo, cz), (cx, hi, cz)))
    pts = [(cx - g, cz + g), (cx, cz + r + 0.02), (cx + g, cz + g)]
    w = Part.makePolygon([V(p[0], lo, p[1]) for p in pts] +
                         [V(pts[0][0], lo, pts[0][1])])
    return shape.cut(Part.Face(w).extrude(V(0, hi - lo, 0)))


def saddle_x(shape, cx, half_len, wide):
    """Open-top bearing whose pin axis runs along X, pin drops in from +Z."""
    bore = cyl(BORE_R, (cx - half_len, 0, PZ), (cx + half_len, 0, PZ))
    mouth = box(cx - half_len - 0.5, cx + half_len + 0.5,
                -wide / 2, wide / 2, PZ, PZ + 20)
    return shape.cut(bore).cut(mouth)


def cradle_y(shape, y_c, half_len, wide):
    """Open-top bearing whose pin axis runs along Y (drop-in from +Z)."""
    bore = cyl(BORE_R, (0, y_c - half_len, PZ), (0, y_c + half_len, PZ))
    mouth = box(-wide / 2, wide / 2, y_c - half_len - 0.5,
                y_c + half_len + 0.5, PZ, PZ + 20)
    return shape.cut(bore).cut(mouth)


# =============================================================== 1. BASE
def build_base():
    b = cyl(FLANGE_R, (0, 0, 0), (0, 0, FLANGE_T))
    for k in range(4):                                # airframe / bulkhead bolts
        a = math.radians(45 + 90 * k)
        hx, hy = 44 * math.cos(a), 44 * math.sin(a)
        b = b.cut(cyl(1.9, (hx, hy, -1), (hx, hy, FLANGE_T + 1)))
    for k in range(4):
        a = math.radians(90 * k)
        hx, hy = 41 * math.cos(a), 41 * math.sin(a)
        b = b.cut(cyl(6.0, (hx, hy, -1), (hx, hy, FLANGE_T + 1)))

    # -X tower: servo A + the -X pitch saddle
    tw = sector(180 - 40, 180 + 40, TOW_R0, TOW_R1, FLANGE_T, BOSS_Z1)
    tw = teardrop(tw, 'x', (0, AY, SHAFT_Z), 17.0, -70, -20)
    for zz in (SHAFT_Z - 24.75, SHAFT_Z + 24.75):     # self-tapping servo ears
        tw = tw.cut(cyl(0.85, (EAR_X - 1.0, AY, zz), (EAR_X + 3.4, AY, zz)))
    tw = tw.fuse(box(-BOSS_X1, -BOSS_X0, -BOSS_Y, BOSS_Y, BOSS_Z0, BOSS_Z1))

    # +X tower: carries the other pitch saddle, nothing else
    px = sector(-40, 40, TOW_R0, TOW_R1, FLANGE_T, BOSS_Z1)
    for sy in (-1, 1):
        px = px.cut(cyl(7.0, (35.0, sy * 13.0, 12), (35.0, sy * 13.0, 60)))
    px = px.fuse(box(BOSS_X0, BOSS_X1, -BOSS_Y, BOSS_Y, BOSS_Z0, BOSS_Z1))

    # -Y tower: servo B only (stops below the ring)
    ty = sector(270 - 40, 270 + 40, TOW_R0, TOW_R1, FLANGE_T, 60)
    ty = teardrop(ty, 'y', (BX, 0, SHAFT_Z), 17.0, -70, -20)
    for zz in (SHAFT_Z - 24.75, SHAFT_Z + 24.75):
        ty = ty.cut(cyl(0.85, (BX, EAR_Y - 1.0, zz), (BX, EAR_Y + 3.4, zz)))

    b = b.fuse(tw).fuse(px).fuse(ty)
    # MOUTH_W must clear the D8.4 pin collars, which have to travel down
    # through this slot during assembly (found by check_works.py: the ring
    # jammed 10 mm above its seat with a 6.2 mm slot).
    for cx in (BOSS_X0 + (BOSS_X1 - BOSS_X0) / 2.0,
               -(BOSS_X0 + (BOSS_X1 - BOSS_X0) / 2.0)):
        b = saddle_x(b, cx, 5.2, MOUTH_W)
    return b.removeSplitter()


# =============================================================== 2. RING
def build_ring():
    r = tube(RING_R1, RING_R0, RING_Z0, RING_Z1)
    # pitch pins into the base saddles
    for sx in (-1, 1):
        r = r.fuse(cyl(PIN_R, (sx * 26.0, 0, PZ), (sx * 38.5, 0, PZ)))
        r = r.fuse(cyl(COLLAR_R, (sx * 26.0, 0, PZ), (sx * 30.0, 0, PZ)))
    # yaw cradles: the sleeve's +-Y pins drop in from above
    for sy in (-1, 1):
        r = cradle_y(r, sy * 24.0, 4.4, MOUTH)
    # servo A drive tab, hanging under the ring at the -X/-Y quadrant
    tab = box(-19.5, -14.0, -19.0, -13.0, 61.0, RING_Z0 + 0.5)
    tab = tab.cut(cyl(WIRE_R, (-20.5, -16.0, LINK_TOP), (-11.5, -16.0, LINK_TOP)))
    r = r.fuse(tab)
    # Assembly window: the sleeve's yaw arm sits at r 14..29 in this sector, so
    # the ring MUST have a gap here or the sleeve cannot be lowered in at all.
    # check_works.py caught this: 430 mm3 of solid ring in the way.
    r = r.cut(box(7.4, 16.6, -24.6, -11.4, RING_Z0 - 2, RING_Z1 + 2))
    # Inner relief on the bottom edge: D48 at z=70 tapering to D40 at z=73.5.
    # The sleeve's yaw arm swings up into this band; without the relief it
    # clashed by 23.9 mm3 (measured, not guessed).
    r = r.cut(Part.makeCone(24.0, 20.0, 3.5, V(0, 0, RING_Z0)))
    return r.removeSplitter()


# =============================================================== 3. SLEEVE
def build_sleeve():
    s = cyl(SLEEVE_RO, (0, 0, SLEEVE_Z0), (0, 0, SLEEVE_Z1))
    s = s.cut(cyl(SLEEVE_RI, (0, 0, FLOOR_Z1), (0, 0, SLEEVE_Z1 + 1)))
    s = s.cut(cyl(REL_R, (0, 0, SLEEVE_Z0 - 1), (0, 0, FLOOR_Z1 + 1)))
    # yaw pins out into the ring's cradles
    for sy in (-1, 1):
        s = s.fuse(cyl(PIN_R, (0, sy * 14.0, PZ), (0, sy * 22.0, PZ)))
        s = s.fuse(cyl(COLLAR_R, (0, sy * 14.0, PZ), (0, sy * 19.0, PZ)))
    # yaw drive arm: flat plate on the bed, reaches out past the ring
    # Arm top at 67.5 and only 6 mm wide in x: a yaw of +-15 deg lifts the
    # outboard edge by x*sin15, so 16 mm of reach put the corner at 71.9 mm,
    # 1.9 mm inside the ring's annulus (23.9 mm3 clash). At x=15 it lifts to
    # ~20.6 mm radius, which the ring's inner relief below clears.
    arm = box(9.0, 15.0, -24.0, -12.0, SLEEVE_Z0, 67.5)
    arm = arm.cut(cyl(WIRE_R, (12.0, -27.0, LINK_TOP), (12.0, -18.0, LINK_TOP)))
    s = s.fuse(arm)
    # two vents so the motor can breathe
    for sx in (-1, 1):
        s = s.cut(box(sx * 9.0, sx * 12.0, -1.5, 1.5, FLOOR_Z1 + 6, SLEEVE_Z1 - 3))
    return s.removeSplitter()


# =============================================================== 4. LINK
def build_link(z_top=LINK_TOP):
    z_bot = SHAFT_Z
    s = box(-1.25, 1.25, -4.5, 4.5, z_bot - 6.0, z_top + 3.5)
    s = s.fuse(box(-3.0, 11.0, -4.5, 4.5, z_bot - 6.0, z_bot + 6.0))
    s = s.cut(cyl(WIRE_R, (-5, 0, z_top), (5, 0, z_top)))
    s = s.cut(cyl(1.3, (-5, 0, z_bot), (13, 0, z_bot)))
    s = s.cut(box(-5, 5, -5.5, -3.3, z_bot + 9.0, z_top - 9.0))
    s = s.cut(box(-5, 5, 3.3, 5.5, z_bot + 9.0, z_top - 9.0))
    return s.removeSplitter()


# =============================================================== 5. HORN ARM
def build_horn_arm():
    """Unchanged from TVC-2: clamps on the MG996R horn, gives the wire pin a
    clean pivot 13 mm from the shaft."""
    a = box(-4.5, 4.5, -11.0, 16.0, 0, 3.0)
    for sy in (-1, 1):
        a = a.cut(box(-1.1, 1.1, sy * 7 - 3.0, sy * 7 + 3.0, -1, 4))
    a = a.cut(cyl(1.2, (-6, 13.0, -1), (6, 13.0, -1 + 5)))
    a = a.cut(cyl(2.6, (-6, 0, -1), (6, 0, -1 + 5)))
    a = a.cut(box(-5, 5, 9.4, 11.0, 1.4, 3.4))
    return a


# =============================================================== export
PRINT_ORIENT = {
    "01_base":     None,                  # flange on the bed
    "02_ring":     ((1, 0, 0), 180.0),    # flat face down, cradles open upward
    "03_sleeve":   None,                  # cup upright, floor + arm on the bed
    "04_link":     ((0, 1, 0), 90.0),     # blade flat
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
    name = "TVC3"
    if name in [d.Name for d in App.listDocuments().values()]:
        App.closeDocument(name)
    doc = App.newDocument(name)
    parts = {
        "01_base":     build_base(),
        "02_ring":     build_ring(),
        "03_sleeve":   build_sleeve(),
        "04_link":     build_link(),
        "05_horn_arm": build_horn_arm(),
    }
    for nm, sh in parts.items():
        o = doc.addObject("Part::Feature", nm)
        o.Shape = sh
        if o.ViewObject:
            o.ViewObject.ShapeColor = (0.85, 0.87, 0.9)
    doc.recompute()
    print("%-14s %9s %7s" % ("part", "vol cm3", "solids"))
    for nm, sh in parts.items():
        path, vol, n = export(sh, nm)
        print("%-14s %9.1f %7d  %s" % (nm, vol, n, os.path.basename(path)))
    doc.saveAs(os.path.join(HERE, name + ".FCStd"))
    print("saved:", os.path.join(HERE, name + ".FCStd"))


if not os.environ.get("TVC3_NOBUILD"):
    main()
