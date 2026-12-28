"""
PHANTOM TVC-1  --  2-axis thrust-vector mount for A2212 + 2x MG996R
==================================================================
Parametric FreeCAD build. Run inside FreeCAD:

    exec(open(r".build_tvc.py").read())

Writes one .FCStd and one .stl per printable part into ./stl/
Units mm, +Z = thrust axis, origin = centre of the mount, base plate z 0..6.

Mechanism
---------
* base plate -> -X tower  : servo A (shaft along +X) + pitch bearing
* base plate -> -Y tower  : servo B (shaft along +Y)
* base plate -> +X post   : yaw bearing
* yoke  : pitches about X in the two towers, carries the cradle's yaw bearing
* cradle: yaws about Y inside the yoke, carries the A2212
* link  : printed 2.5 mm blade, 2 mm wire pins (bent over to retain)
No screws are needed anywhere except the two screws the servos ship with.
"""

import os
import math
import FreeCAD as App
import Part

HERE = os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() \
       else r"."
STL_DIR = os.path.join(HERE, "stl")

# ---------------------------------------------------------------- parameters
SHAFT_Z   = 31.0     # servo output-shaft height above the plate bottom
HORN_R    = 13.0     # lever arm at both the servo and the gimbal
PZ        = 72.0     # gimbal pivot plane

BASE_X0, BASE_X1 = -88.0, 38.0
BASE_Y0, BASE_Y1 = -88.0, 38.0
BASE_T    = 6.0

WALL_T    = 6.0      # servo tower wall thickness
XW_OUT    = -40.0    # -X tower outer face (servo ears bolt flat here)
YW_OUT    = -40.0    # -Y tower outer face
XP_IN     =  23.0    # +X post inner face
BOSS_IN   = -23.0    # yoke arm end face = tower boss end face
EAR_T     = 2.5      # MG996R ear-plate thickness
BOSS_L    = 4.0      # shaft boss length past the ear plane
HORN_D    = 16.0     # ear plane -> horn plane (nominal, +/-3 tolerated)

PIN_R     = 2.75     # trunnion pin radius  (D5.5)  -- was 2.5
BORE_R    = 2.95     # saddle bore          (D5.90) -- was 2.70
MOUTH     = 6.05     # saddle mouth width          -- was 5.6
PZ_T      = 8.0      # yoke plate thickness (z 68..76)
GUSSET    = 3.0      # frame / cradle rib thickness

MOTOR_Z0  = 84.0     # cradle top plate, motor bolts on top
MOTOR_T   = 10.0     # 8 -> 10: plate bending stiffness x1.95
MOTOR_W   = 38.0     # plate is MOTOR_W square

# servo local frame (shaft along +X, mounted on the -X tower)
AY = -2.0            # servo A body centre in Y  -> horn pin at AY - HORN_R
BX =  2.0            # servo B body centre in X  -> horn pin at BX + HORN_R
SERVO_H, SERVO_L, SERVO_W = 42.9, 40.7, 19.7
BODY_Z0 = SHAFT_Z - SERVO_W / 2.0        # 21.15
BODY_Z1 = SHAFT_Z + SERVO_W / 2.0        # 40.85

# link geometry
ROD_X     = -19.0    # rod A plane (x)  = link blade centre
ROD_Y     = -19.0    # rod B plane (y)
ARM_X     = -25.0    # nominal printed-horn-arm outer face (rod A)
ARM_Y     = -25.0    # nominal printed-horn-arm outer face (rod B)
TAB_Y     = AY - HORN_R          # -15.0  lever arm, rod A
TAB_X     = BX + HORN_R          # +15.0  lever arm, rod B

BLADE_T   = 2.5
BLADE_W   = 9.0
WIRE_R    = 1.2      # 2.4 hole for 2 mm wire

V = App.Vector


# ---------------------------------------------------------------- helpers
def box(x0, x1, y0, y1, z0, z1):
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    z0, z1 = min(z0, z1), max(z0, z1)
    return Part.makeBox(x1 - x0, y1 - y0, z1 - z0, V(x0, y0, z0))


def cyl(r, p0, p1, seg=None):
    # NOTE: Part.makeCylinder's 5th arg is the sweep ANGLE (degrees), not a
    # segment count.  Leave it at the default 360.
    d = V(*p1) - V(*p0)
    return Part.makeCylinder(r, d.Length, V(*p0), d.normalize())


def prism_yz(pts, x0, x1):
    w = Part.makePolygon([V(x0, p[0], p[1]) for p in pts] +
                         [V(x0, pts[0][0], pts[0][1])])
    return Part.Face(w).extrude(V(x1 - x0, 0, 0))


def prism_xz(pts, y0, y1):
    w = Part.makePolygon([V(p[0], y0, p[1]) for p in pts] +
                         [V(pts[0][0], y0, pts[0][1])])
    return Part.Face(w).extrude(V(0, y1 - y0, 0))


def teardrop(shape, axis, centre, r, x0, x1):
    """Cut a self-supporting (45 deg gable) round window through a vertical
    wall.  axis 'x' = the window's hole runs along X, wall is a YZ plate."""
    cx, cy, cz = centre
    if axis == 'x':
        shape = shape.cut(cyl(r, (x0, cy, cz), (x1, cy, cz)))
        g = r / math.sqrt(2.0)
        shape = shape.cut(prism_yz([(cy - g, cz + g), (cy, cz + r + 0.02),
                                    (cy + g, cz + g)], x0, x1))
    else:
        shape = shape.cut(cyl(r, (cx, x0, cz), (cx, x1, cz)))
        g = r / math.sqrt(2.0)
        shape = shape.cut(prism_xz([(cx - g, cz + g), (cx, cz + r + 0.02),
                                    (cx + g, cz + g)], x0, x1))
    return shape


def saddle(shape, axis, centre, half_len, wide):
    """Cut an open-top bearing: bore + mouth, pin drops in from +Z."""
    cx, cy, cz = centre
    if axis == 'x':
        bore = cyl(BORE_R, (cx - half_len, cy, cz), (cx + half_len, cy, cz))
        mouth = box(cx - half_len - 1, cx + half_len + 1,
                    cy - MOUTH / 2, cy + MOUTH / 2, cz, cz + 14)
    else:
        bore = cyl(BORE_R, (cx, cy - half_len, cz), (cx, cy + half_len, cz))
        mouth = box(cx - wide, cx + wide,
                    cy - half_len - 1, cy + half_len + 1, cz, cz + 14)
    return shape.cut(bore).cut(mouth)


def collar_pin(shape, axis, root, length, flange_at, r=PIN_R):
    """D5 pin from `root` outward `length`, with a D8 collar at `flange_at`
    (distance from root) that traps the pin axially against its saddle."""
    x, y, z = root
    if axis == 'x':
        p1 = (x - length, y, z)
        fx = x - flange_at
        shape = shape.fuse(cyl(r, (x, y, z), p1))
        shape = shape.fuse(cyl(4.0, (fx + 1.6, y, z), (fx - 1.6, y, z)))
    else:
        p1 = (x, y - length, z)
        fy = y - flange_at
        shape = shape.fuse(cyl(r, (x, y, z), p1))
        shape = shape.fuse(cyl(4.0, (x, fy + 1.6, z), (x, fy - 1.6, z)))
    return shape


# =============================================================== 1. FRAME
def build_frame():
    f = box(BASE_X0, BASE_X1, BASE_Y0, BASE_Y1, 0, BASE_T)

    # ---- -X tower : servo A + pitch bearing
    xo, xi = XW_OUT, XW_OUT + WALL_T
    tw = prism_yz([(-38, BASE_T), (38, BASE_T), (33, 44), (16, 80),
                   (-16, 80), (-33, 44)], xo, xi)
    tw = tw.cut(prism_yz([(-34, 20), (-12, 20), (-12, 44), (-22, 54), (-34, 54)],
                         xo - 1, xi + 1))                     # lightening window
    # pitch bearing boss on the inner face
    tw = tw.fuse(cyl(7.5, (xi, 0, PZ), (BOSS_IN, 0, PZ)))
    tw = saddle(tw, 'x', ((xi + BOSS_IN) / 2.0, 0, PZ), (BOSS_IN - xi) / 2.0 + 0.5, 12)
    tw = tw.fuse(prism_yz([(-38, BASE_T), (-31, BASE_T), (-31, 20), (-38, 36)],
                          xo, xi))
    tw = tw.fuse(prism_yz([(31, BASE_T), (38, BASE_T), (38, 30), (31, 20)],
                          xo, xi))
    # servo A: shaft hole + two M2 pilots (ear holes are 49.5 apart)
    tw = teardrop(tw, 'x', (0, AY, SHAFT_Z), 17.0, xo - 1, xi + 1)
    for zz in (SHAFT_Z - 24.75, SHAFT_Z + 24.75):
        tw = tw.cut(cyl(0.85, (xo - 0.5, AY, zz), (xo + 3.4, AY, zz)))

    # ---- -Y tower : servo B
    yo, yi = YW_OUT, YW_OUT + WALL_T
    ty = prism_xz([(xo, BASE_T), (20, BASE_T), (20, 58), (12, 63),
                   (-24, 63), (xo, 46)], yo, yi)
    ty = ty.cut(prism_xz([(-26, 44), (-10, 44), (-10, 52), (-18, 58), (-26, 58)],
                         yo - 1, yi + 1))                     # lightening window
    ty = teardrop(ty, 'y', (BX, 0, SHAFT_Z), 17.0, yo - 1, yi + 1)
    for zz in (SHAFT_Z - 24.75, SHAFT_Z + 24.75):
        ty = ty.cut(cyl(0.85, (BX, yo - 0.5, zz), (BX, yo + 3.4, zz)))

    # ---- +X post : yaw bearing
    post = box(XP_IN, XP_IN + 8.0, -12, 12, BASE_T, PZ + 8)
    post = post.fuse(cyl(7.5, (XP_IN, 0, PZ), (XP_IN + 7.0, 0, PZ)))
    post = saddle(post, 'x', (XP_IN + 3.5, 0, PZ), 4.0, 12)
    post = post.fuse(prism_xz([(XP_IN, BASE_T), (XP_IN + 8, BASE_T),
                               (XP_IN + 8, 26), (XP_IN, 18)], -12, 12))
    # side ribs on the post.  The FEA hotspot under a 30 N side load sits at
    # (23.7, 11.3, 8.2) - the sharp corner where the post meets the plate.
    for sy in (-1, 1):
        rib = prism_xz([(XP_IN, BASE_T), (XP_IN + 10.0, BASE_T),
                        (XP_IN + 8.0, 26.0), (XP_IN + 8.0, BASE_T + 20.0)],
                       sy * 12.0, sy * (12.0 + GUSSET))
        post = post.fuse(rib)

    # ---- base plate details
    for (hx, hy) in ((BASE_X0 + 9, BASE_Y0 + 9), (BASE_X1 - 9, BASE_Y0 + 9),
                     (BASE_X0 + 9, BASE_Y1 - 9), (BASE_X1 - 9, BASE_Y1 - 9)):
        f = f.cut(cyl(1.9, (hx, hy, -1), (hx, hy, BASE_T + 1)))
    f = f.cut(box(-26, 18, -20, 30, 2.6, BASE_T + 1))         # lightening pocket

    return f.fuse(tw).fuse(ty).fuse(post).removeSplitter()


# =============================================================== 2. YOKE
def build_yoke():
    z0, z1 = PZ - PZ_T / 2, PZ + PZ_T / 2
    y = box(-23, 23, -7, 7, z0, z1)                            # X bar
    y = y.fuse(box(-10.5, -6, -32, 32, z0, z1))                # -Y rail 3 -> 4.5
    y = y.fuse(box(6, 10.5, -32, 32, z0, z1))                  # +Y rail
    # gussets tying the rails to the X bar (they carry the cradle's whole load)
    for sx in (-1, 1):
        for sy in (-1, 1):
            y = y.fuse(box(sx * 5.5, sx * 9.5, sy * 3.5, sy * 7.0,
                           PZ - 6.5, PZ - 3.5))
    # bearing ears across the rails at y = +-26
    for sy in (-1, 1):
        ear = box(-10.5, 10.5, sy * 26 - 1.5, sy * 26 + 1.5, PZ - 10, z1)
        y = y.fuse(ear)
        y = saddle(y, 'y', (0, sy * 26, PZ), 2.0, 13)
    # trunnion pins (+collar) into the two towers
    y = y.fuse(cyl(PIN_R, (BOSS_IN, 0, PZ), (BOSS_IN - 6.0, 0, PZ)))
    y = y.fuse(cyl(PIN_R, (-BOSS_IN, 0, PZ), (-BOSS_IN + 6.0, 0, PZ)))

    # drive tab for servo A: hole at (TAB_Y, PZ)
    tx0, tx1 = ROD_X + 2.0, ROD_X + 4.5
    tab = box(tx0, tx1, TAB_Y - 3.0, TAB_Y + 3.0, PZ - 6, PZ + 6)
    tab = tab.cut(cyl(WIRE_R, (tx0 - 1, TAB_Y, PZ), (tx1 + 1, TAB_Y, PZ)))
    web = box(tx0, tx1, -12.0, -6.0, z0, z1)
    y = y.fuse(tab).fuse(web).removeSplitter()
    # flat feet: trim the saddle bosses just under the bore so the part prints
    # standing on two flat pads instead of two curved cylinder bottoms
    y = y.cut(box(-40, 40, -40, 40, 0, PZ - 6.5)).removeSplitter()
    return y


# =============================================================== 3. CRADLE
def build_cradle():
    hw = MOTOR_W / 2.0
    c = box(-hw, hw, -hw, hw, MOTOR_Z0, MOTOR_Z0 + MOTOR_T)
    c = c.cut(box(-hw + 6, hw - 6, -hw + 6, -6, MOTOR_Z0 + 5.6, MOTOR_Z0 + MOTOR_T + 1))
    c = c.cut(box(-hw + 6, hw - 6, -hw + 6, -6, MOTOR_Z0 - 1, MOTOR_Z0 + 2.4))
    # motor bolt circle: 16x19 and 19x16, M3
    for (mx, my) in ((8, 9.5), (-8, 9.5), (8, -9.5), (-8, -9.5),
                     (9.5, 8), (-9.5, 8), (9.5, -8), (-9.5, -8)):
        c = c.cut(cyl(1.6, (mx, my, MOTOR_Z0 - 1), (mx, my, MOTOR_Z0 + MOTOR_T + 1)))
    c = c.cut(cyl(6.0, (0, 0, MOTOR_Z0 - 1), (0, 0, MOTOR_Z0 + MOTOR_T + 1)))
    c = c.cut(box(-3, 3, 4, hw + 1, MOTOR_Z0 - 1, MOTOR_Z0 + MOTOR_T + 1))

    # trunnion pins for the yaw axis (drop into the yoke ears)
    for sy in (-1, 1):
        c = c.fuse(box(-4, 4, sy * 13.5, sy * 20.5, PZ - 10, MOTOR_Z0))
        c = c.fuse(cyl(PIN_R, (0, sy * 16, PZ), (0, sy * 29.5, PZ)))
        c = c.fuse(cyl(4.2, (0, sy * 24.4, PZ), (0, sy * 21.4, PZ)))
        # cheek gusset: spreads the pin root moment into the plate.  It runs
        # 0.5 mm into the cheek so the union has no coincident faces (gmsh and
        # ccx both hate those).
        c = c.fuse(prism_yz([(sy * 20.0, PZ - 10), (sy * 20.0, MOTOR_Z0 - 3.0),
                             (sy * 13.0, MOTOR_Z0 - 3.0)], -4.0, 4.0))

    # drive tab for servo B: hole at (TAB_X, PZ), plate faces the YZ plane
    ty0, ty1 = ROD_Y + 2.0, ROD_Y + 4.5
    tab = box(TAB_X - 3.0, TAB_X + 3.0, ty0, ty1, PZ - 6, MOTOR_Z0)
    tab = tab.cut(cyl(WIRE_R, (TAB_X, ty0 - 1, PZ), (TAB_X, ty1 + 1, PZ)))
    return c.fuse(tab).removeSplitter()


# =============================================================== 4. LINK
def build_link():
    """One rigid link, printed flat.  Top: 2.4 hole for the 2 mm wire pin
    through the drive tab.  Bottom: an 8 mm-thick boss with a 2.6 mm tunnel -
    the steel pin slides in it, so the servo horn's exact depth does not
    matter (+/- 4 mm of build tolerance)."""
    z_bot, z_top = SHAFT_Z, PZ
    s = box(-1.25, 1.25, -4.5, 4.5, z_bot - 6.0, z_top + 4.0)
    s = s.fuse(box(-3.0, 11.0, -4.5, 4.5, z_bot - 6.0, z_bot + 6.0))
    s = s.cut(cyl(WIRE_R, (-5, 0, z_top), (5, 0, z_top)))
    s = s.cut(cyl(1.3, (-5, 0, z_bot), (13, 0, z_bot)))
    s = s.cut(box(-5, 5, -5.5, -3.3, z_bot + 9.0, z_top - 9.0))
    s = s.cut(box(-5, 5, 3.3, 5.5, z_bot + 9.0, z_top - 9.0))
    return s.removeSplitter()


# =============================================================== 5. HORN ARM
def build_horn_arm():
    """slides onto the servo's round horn, gives a pin hole at 13 mm"""
    a = box(-4.5, 4.5, -11.0, 16.0, 0, 3.0)
    # radial slots that pick up the round horn's two holes
    for sy in (-1, 1):
        slot = box(-1.1, 1.1, sy * 7 - 3.0, sy * 7 + 3.0, -1, 4)
        a = a.cut(slot)
    a = a.cut(cyl(1.2, (-6, 13.0, -1), (6, 13.0, 4)))
    a = a.cut(cyl(2.6, (-6, 0, -1), (6, 0, 4)))
    a = a.cut(box(-5, 5, 9.4, 11.0, 1.4, 3.4))   # slot so it flexes over the horn
    return a


# =============================================================== export
# print orientation per part: (axis to rotate about, degrees), applied to a copy
PRINT_ORIENT = {
    "01_frame":    None,        # base plate already on the bed
    "02_yoke":     None,        # sits on its two saddle-boss pads
    "03_cradle":   ((1, 0, 0), 180.0),   # plate face down, trunnion pins up
    "04_link":     ((0, 1, 0), 90.0),    # blade flat on the bed, pin holes vertical
    "05_horn_arm": None,        # already flat
}


def export(shape, name):
    """Mesh one part in its print orientation, sitting on z = 0."""
    if not os.path.isdir(STL_DIR):
        os.makedirs(STL_DIR)
    import MeshPart
    flat = shape.copy()
    o = PRINT_ORIENT.get(name)
    if o:
        flat.rotate(flat.BoundBox.Center, App.Vector(*o[0]), o[1])
    m = MeshPart.meshFromShape(Shape=flat, LinearDeflection=0.06,
                               AngularDeflection=0.30, Relative=False)
    m.translate(0, 0, -m.BoundBox.ZMin)   # mesh bounds are exact
    path = os.path.join(STL_DIR, name + ".stl")
    m.write(path)
    return path, shape.Volume / 1000.0, len(shape.Solids)


def main():
    name = "TVC1"
    if name in [d.Name for d in App.listDocuments().values()]:
        App.closeDocument(name)
    doc = App.newDocument(name)

    parts = {
        "01_frame":     build_frame(),
        "02_yoke":      build_yoke(),
        "03_cradle":    build_cradle(),
        "04_link":      build_link(),
        "05_horn_arm":  build_horn_arm(),
    }
    for nm, sh in parts.items():
        o = doc.addObject("Part::Feature", nm)
        o.Shape = sh
        if o.ViewObject:                      # absent in headless FreeCAD
            o.ViewObject.ShapeColor = (0.85, 0.87, 0.9)
    doc.recompute()
    App.setActiveDocument(name)

    print("part                solid vol cm3   solids")
    for nm, sh in parts.items():
        p, vol, ns = export(sh, nm)
        print("%-18s %8.1f  %5d  %s" % (nm, vol, ns, os.path.basename(p)))
    doc.saveAs(os.path.join(HERE, "TVC1.FCStd"))
    print("\nsaved:", os.path.join(HERE, "TVC1.FCStd"))


main()
