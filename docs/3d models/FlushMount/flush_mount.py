"""
ComfoSense flush wall mount for the Waveshare ESP32-S3-Touch-LCD-4 (Rev 4)
==========================================================================
Bezel-free: the 84.2 mm glass is the whole front, on all four edges.
Mounts like a smart thermostat:

  plate   - flat plate screwed to the wall (3 screws), only for closing it
            up: a tongue along the top edge, two blocks at the bottom for
            the locking screws, a window for the cable saddle, and shallow
            wire channels.
  shell   - the walls and the board carrier in one part. The board screws
            onto it (4 x M2.5 into the board's standoffs). Tilt it, hook the
            two lips at the back of its top wall behind the plate's tongue,
            then swing the bottom in flat. The plate fills the shell to its
            bottom wall (0.3 mm gap), so once in it can't shift up or down;
            two M2.5 screws go up through its bottom wall and thread into
            the plate's blocks, pulling them down tight onto the shell.
  saddle  - cable clamp, 2 x M3 screws from the wall side into the shell's bridge

Coordinates (front view): X right, Y up, Z toward the viewer.
Z = 0 is the back of the LCD (glass front is at +3.2).
All dimensions in mm. Change the parameters below and re-run:

    python flush_mount.py            -> writes STL + 3MF next to this file

Needs: pip install manifold3d numpy
"""
import os, sys, zipfile
import numpy as np
from manifold3d import Manifold, CrossSection, JoinType, set_circular_segments

set_circular_segments(64)
OUT = os.path.dirname(os.path.abspath(__file__))

# ---------------------------------------------------------------- parameters
P = dict(
    # board (Waveshare Rev 4 drawing + official STEP model)
    glass=84.2,          # cover glass outline, square
    glass_front=3.2,     # glass front, measured from the back of the display panel
    glass_back=2.5,      # glass is only 0.7 mm thick; the panel behind it is smaller
    vhb=0.4,             # VHB ring on the back of the glass (leave the liner on)
    pcb_back=-4.8,       # back face of PCB
    standoff_top=-8.83,  # end of the M2.5 SMT standoffs
    standoff_x=33.25, standoff_y_top=35.22, standoff_y_bot=-33.28,
    # shell
    wall=1.6,            # side walls
    wall_top=1.2,        # top wall (display ribbon sits just inside it)
    wall_bot=1.6,
    corner_r=2.0,
    rim_gap=0.1,         # gap between shell rim and the VHB ring
    floor=2.4,           # plate thickness
    spacer=5.4,          # carrier front face above standoff tops
    plate=2.5,           # carrier (middle bar) thickness
    rail_in=26.5,        # carrier rails run from here out to the side walls, back to the wall
    screw_clear=2.8,     # M2.5 clearance (carrier to standoffs)
    cbore_d=5.4, cbore_h=2.0,   # recess for the M2.5 head (from the carrier's back face)
    boss_fillet=1.5,     # fillet where the board-screw bosses meet the rails
    carrier_csk=True,    # 90 deg countersink at the bottom of the recess for flat heads
    # hanging: top hook
    bot_gap=0.3,         # plate bottom edge to the shell's bottom wall (print tolerance only)
    block_gap=0.4,       # plate blocks to the shell's screw pads (room for the swing; the screws pull it shut)
    pin_play=1.0,        # pin slots run this much further down, for the swing
    hook_e=1.5,          # how far the shell's lips go behind the plate's tongue
    rebate=1.3,          # tongue stands this far off the wall (lip is rebate - 0.2 thick)
    plate_x=26.2,        # plate half width (fits between the carrier rails)
    plate_top_gap=0.1,   # plate top edge to the shell's top wall when hung
    # hanging: bottom screws (M2.5 flat head, threaded into the shell, tip into the plate block)
    set_x=24.0,          # screw X (mirrored), between the plug and the rails
    set_pilot=2.1,       # self-tap pilot in the plate block (the screw threads in here)
    set_hole=2.8,        # clearance hole through the shell's bottom wall
    set_csk=4.9,         # countersink on the shell's underside (head flush)
    set_boss=1.0,        # pad inside the bottom wall so the countersink has wall under it
    block=(21.6, -31.0, -12.4),   # plate block: inner X, top Y, front Z
    pin_d=4.0, pin_clear=0.4, pin_x=20.0, pin_y=0.0,
    # cable: enters through the shell's top wall and is clamped to the shell. The saddle goes on
    # from the wall side, through a window in the plate, so you can clamp it with the board fitted.
    cable_d=5.5,         # Cat5e outside diameter (measured 5.3-5.5)
    cable_x=0.0,
    clamp_y=31.5,        # clamp centre (Y), low enough that its window stays below the plate's tongue
    bridge_front=-8.0,   # front face of the clamp bridge (board parts start at -4.8 up here)
    clamp_wall=1.2,      # clamp block walls around the saddle pocket
    win_gap=0.3,         # plate window around the clamp block: clearance on the sides
    win_bot_gap=0.5,     #   below it
    win_top_gap=1.0,     #   and above it (near the hook it moves most during the swing in)
    ridge=0.8,
    squeeze=1.6,
    saddle_t=2.8, tooth=1.0,
    saddle_csk_d=6.0,    # M3 flat-head countersink in the saddle top (0 = plain hole)
    saddle_clear=3.4,
    tap_d=2.7,           # self-tap pilot for M3 into the clamp posts
    # wire channel: the 4 conductors pass under the carrier's middle bar
    wire_x0=-6.0, wire_x1=15.5,
    wire_ch_carrier=1.3,
    wire_ch_floor=1.2,
    wire_y0=-30.0,
    wire_chamfer=1.0,
    wire_chamfer_bar=0.6,
    plug_trough=(-21.0, 21.0, -38.5, -14.0),   # pocket behind the green plug (runs off the plate's bottom edge)
    # wall screws (#6 / 3.5 mm countersunk)
    ws_d=4.0, ws_csk=8.0,
    ws_top=(0.0, 18.0), ws_bot=(-21.5, -8.0), ws_bot2=(21.5, -8.0), ws_slot=9.0,
    # one shell for both uses; the back plate comes in two versions that differ only in the wall-screw holes.
    # The shell always has magnet pockets in its bottom face (leave them empty on a wall).
    magnets=True,
    mag_d=3.2, mag_h=6.1,    # pockets for two stacked 3 x 3 mm magnets each, in the bottom face, glued in flush
    mag_x=(29.5, 33.5, 37.5),    # 3 per side, in the bottom ends of the solid side rails (mirrored)
    mag_z=(-16.6, -12.5),    # pocket rows: back row in the rails (-19.13..-14.23), front row in a block ahead of them
    mag_single=((33.5, -16.6),),   # (x, z) pockets that take one magnet: a board-screw counterbore sits right above
    mag_block_gap=0.6,       # plastic in front of the front row; the block stops there, short of the board
    # access holes in the right-hand wall
    usb_y=-10.7, usb_z=-5.97, usb_w=9.6, usb_h=4.0,
    reset_y=21.8, reset_z=-6.0, reset_d=2.0,
)
for a in sys.argv[1:]:                     # override: python flush_mount.py cable_d=6.5
    k, v = a.split('='); P[k] = (v.lower() in ('1','true')) if isinstance(P[k], bool) else type(P[k])(float(v)) if not isinstance(P[k], tuple) else eval(v)
p = type('P', (), P)

# ---------------------------------------------------------------- helpers
def rrect(w, h, r, cx=0.0, cy=0.0):
    r = min(r, w / 2 - 0.01, h / 2 - 0.01)
    return CrossSection.square([w - 2 * r, h - 2 * r], center=True) \
        .offset(r, JoinType.Round).translate([cx, cy])

def box3(x0, x1, y0, y1, z0, z1):
    return Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])

def ext(cs, z0, z1):
    return cs.extrude(z1 - z0).translate([0, 0, z0])

def cyl_z(d, z0, z1, x, y, d2=None):
    return Manifold.cylinder(z1 - z0, d / 2, (d2 if d2 else d) / 2).translate([x, y, z0])

def cyl_y(d, y0, y1, x, z, d2=None):
    """cylinder along +Y from y0 (diameter d) to y1 (diameter d2)"""
    return Manifold.cylinder(y1 - y0, d / 2, (d2 if d2 else d) / 2).rotate([-90, 0, 0]).translate([x, y0, z])

def chamfered_pocket(x0, x1, y0, y1, z_floor, z_open, c):
    """rectangular groove with 45 deg chamfers of size c on its open edges"""
    w, h = x1 - x0, y1 - y0
    base = CrossSection.square([w, h], center=True)
    m = ext(base, z_floor, z_open + 1)
    m += base.extrude(c + 0.01, scale_top=[(w + 2 * c) / w, (h + 2 * c) / h]).translate([0, 0, z_open - c])
    return m.translate([(x0 + x1) / 2, (y0 + y1) / 2, 0])

def _ccw(pts):
    a = sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]))
    return pts if a > 0 else pts[::-1]

YZX = [[0, 0, 1, 0], [1, 0, 0, 0], [0, 1, 0, 0]]   # maps (a, b, c) -> (X=c, Y=a, Z=b)

# ---------------------------------------------------------------- derived
half = p.glass / 2
bx = half                           # shell outer half width (flush with the glass)
ix = bx - p.wall                    # shell inner half width
top_o, bot_o = half, -half
top_i, bot_i = top_o - p.wall_top, bot_o + p.wall_bot
z_rim = p.glass_back - p.vhb - p.rim_gap
carrier_front = p.standoff_top - p.spacer
carrier_back = carrier_front - p.plate
floor_front = carrier_back          # plate front face (the carrier sits on it)
z_wall = floor_front - p.floor      # wall surface
# plate outline: top edge just under the shell's top wall when hung; bottom edge
# high enough that the shell's screw bosses pass under it while it goes on high
plate_top = top_i - p.plate_top_gap
lip_y0 = plate_top - p.hook_e                       # lower end of the shell's lips
tongue_y0 = lip_y0 - 0.3                            # rebate starts just below them
boss_y1 = bot_i + p.set_boss                        # top of the shell's screw pads
block_y0 = boss_y1 + p.block_gap                    # plate block bottom: right down on the pads
plate_y0 = bot_i + p.bot_gap                        # plate bottom edge (everywhere else)
set_z = (floor_front + p.block[2]) / 2              # bottom screw axis height
# cable clamp stack (from the plate up)
sad_front = z_wall + p.saddle_t                     # saddle: back flush with the wall, front here
ridge_top = sad_front + p.cable_d - p.squeeze + p.tooth   # cable squeezed between saddle tooth and ridges
chan_floor = ridge_top + p.ridge                    # floor of the cable channel in the bridge
cable_cz = ridge_top - p.cable_d / 2               # cable axis (for the notch in the top wall)
boss_dx = p.cable_d / 2 + 4.5
sad_L = 2 * boss_dx + 6.0                            # saddle length (X); it's 7 mm tall (Y)
clamp_hx = sad_L / 2 + 0.3 + p.clamp_wall          # clamp block half width
clamp_y0 = p.clamp_y - 3.5 - 0.3 - p.clamp_wall    # clamp block bottom edge
clamp_y1 = p.clamp_y + 3.8 + p.clamp_wall          # top of the part of the block that reaches the wall
cw = p.cable_d / 2 + 0.3                            # half width of the cable channel / notch

# ---------------------------------------------------------------- plate
def make_plate(wall_screws=True):
    outline = rrect(2 * p.plate_x, plate_top - plate_y0, 1.0, 0, (plate_top + plate_y0) / 2)
    for sx in (-1, 1):   # notches over the shell's screw bosses
        x0, x1 = sorted((sx * (p.set_x - 3.0 - 0.4), sx * (p.plate_x + 1)))
        outline -= CrossSection.square([x1 - x0, block_y0 - plate_y0 + 1]).translate([x0, plate_y0 - 1])
    m = ext(outline, z_wall, floor_front)
    # top tongue: back face rebated so the shell's lips slide in behind it
    m -= box3(-p.plate_x - 1, p.plate_x + 1, tongue_y0, plate_top + 1, z_wall - 1, z_wall + p.rebate)

    # locating pins
    for sx in (-1, 1):
        m += cyl_z(p.pin_d, floor_front - 0.01, carrier_front - 0.2, sx * p.pin_x, p.pin_y)
        m += cyl_z(p.pin_d, carrier_front - 0.2, carrier_front + 0.3, sx * p.pin_x, p.pin_y, p.pin_d - 1.0)

    # blocks the bottom screws go into
    for sx in (-1, 1):
        x0, x1 = sorted((sx * p.block[0], sx * p.plate_x))
        b = box3(x0, x1, block_y0, p.block[1], floor_front - 0.01, p.block[2])
        m += b
        m -= cyl_y(p.set_pilot, block_y0 - 1, p.block[1] - 1.0, sx * p.set_x, set_z)   # screw threads in

    # window for the lower part of the shell's clamp block (it reaches the wall), below the tongue,
    # and a slot up through the top edge for the cable
    m -= box3(p.cable_x - clamp_hx - p.win_gap, p.cable_x + clamp_hx + p.win_gap, clamp_y0 - p.win_bot_gap,
              clamp_y1 + p.win_top_gap, z_wall - 1, floor_front + 1)
    m -= box3(p.cable_x - cw, p.cable_x + cw, clamp_y1, plate_top + 1, z_wall - 1, floor_front + 1)

    # wire channel under the carrier's middle bar, trough behind the plug
    m -= chamfered_pocket(p.wire_x0, p.wire_x1, p.wire_y0, 8.0, floor_front - p.wire_ch_floor, floor_front, p.wire_chamfer)
    if p.plug_trough:
        t = p.plug_trough
        m -= chamfered_pocket(t[0], t[1], t[2], t[3], floor_front - p.wire_ch_floor, floor_front, p.wire_chamfer)

    # wall screws, countersunk from the front
    def csk(x, y, slot=0.0):
        h = Manifold()
        for xx in ([x] if slot == 0 else list(np.linspace(x - slot / 2 + p.ws_d / 2, x + slot / 2 - p.ws_d / 2, 9))):
            h += cyl_z(p.ws_d, z_wall - 1, floor_front + 1, xx, y)
            h += cyl_z(p.ws_d, floor_front - (p.ws_csk - p.ws_d) / 2 - 0.2, floor_front + 0.01, xx, y, p.ws_csk + 0.02)
            h += cyl_z(p.ws_csk + 0.02, floor_front, floor_front + 3, xx, y)
        return h
    if wall_screws:
        m -= csk(*p.ws_top, slot=p.ws_slot)
        m -= csk(*p.ws_bot)
        m -= csk(*p.ws_bot2)
    return m

# ---------------------------------------------------------------- shell
def make_shell():
    outer_cs = rrect(2 * bx, top_o - bot_o, p.corner_r)
    inner_cs = rrect(2 * ix, top_i - bot_i, 0.5, 0, (top_i + bot_i) / 2)
    m = ext(outer_cs, z_wall, z_rim) - ext(inner_cs, z_wall - 1, z_rim + 1)

    # carrier rails: solid from the wall to the carrier face, joined to the side walls
    for sx in (-1, 1):
        x0, x1 = sorted((sx * p.rail_in, sx * (ix + 0.5)))
        m += box3(x0, x1, bot_i - 0.5, top_i + 0.5, z_wall, carrier_front) ^ ext(outer_cs, z_wall - 1, z_rim)
    # middle bar across, sitting on the plate
    m += box3(-p.rail_in - 0.01, p.rail_in + 0.01, -6.0, 6.0, carrier_back, carrier_front)

    # lips at the back of the top wall, behind the plate's tongue
    lip_t = p.rebate - 0.2
    for sx in (-1, 1):
        lx0 = cw + 1.5
        x0, x1 = sorted((sx * lx0, sx * (p.rail_in + 0.01)))
        m += box3(x0, x1, lip_y0, top_i + 0.5, z_wall, z_wall + lip_t)

    # bottom screw pads + clearance holes, countersunk on the underside
    for sx in (-1, 1):
        x = sx * p.set_x
        m += box3(x - 3.0, x + 3.0, bot_i - 0.5, boss_y1, z_wall, set_z + 2.6)
        m -= cyl_y(p.set_hole, bot_o - 1, boss_y1 + 1, x, set_z)          # clearance: tightening pulls the block down onto the pad
        dc = (p.set_csk - p.set_hole) / 2
        m -= cyl_y(p.set_csk, bot_o - 0.01, bot_o + dc, x, set_z, p.set_hole)

    # standoff bosses, screw holes, recesses for the heads (from the back)
    for sx in (-1, 1):
        for sy in (p.standoff_y_top, p.standoff_y_bot):
            x = sx * p.standoff_x
            m += cyl_z(6.5, carrier_front - 0.01, p.standoff_top, x, sy)
            f, n = p.boss_fillet, max(1, int(round(p.boss_fillet / 0.25)))   # stepped fillet at the base
            for i in range(n):
                h = (i + 0.5) * f / n
                off = f - (f * f - (f - h) ** 2) ** 0.5
                m += cyl_z(6.5 + 2 * off, carrier_front - 0.01 + i * f / n, carrier_front + (i + 1) * f / n, x, sy)
            m -= cyl_z(p.screw_clear, z_wall - 1, p.standoff_top + 1, x, sy)
            zc = carrier_back + p.cbore_h
            m -= cyl_z(p.cbore_d, z_wall - 1, zc, x, sy)
            if p.carrier_csk:
                m -= cyl_z(p.cbore_d, zc - 0.01, zc + (p.cbore_d - p.screw_clear) / 2, x, sy, p.screw_clear)

    # slots for the plate's pins (run a little further down, for the swing in)
    for sx in (-1, 1):
        d = p.pin_d + p.pin_clear
        sl = rrect(d, d + p.pin_play, d / 2 - 0.01, sx * p.pin_x, p.pin_y - p.pin_play / 2)
        m -= ext(sl, carrier_back - 1, carrier_front + 1)

    # wire channel across the back of the middle bar
    m -= box3(p.wire_x0, p.wire_x1, -7.0, 7.0, carrier_back - 1, carrier_back + p.wire_ch_carrier)
    zc, c = carrier_back + p.wire_ch_carrier, p.wire_chamfer_bar
    for sy in (-1, 1):
        tri = [(6.0 + 0.01, zc - 0.01), (6.0 + 0.01, zc + c), (6.0 - c, zc - 0.01)]
        wedge = CrossSection([_ccw(tri)]).extrude(p.wire_x1 - p.wire_x0).transform(YZX).translate([p.wire_x0, 0, 0])
        m -= wedge if sy > 0 else wedge.mirror([0, 1, 0])

    # cable notch in the top wall, open at the back, arched over the cable
    m -= box3(p.cable_x - cw, p.cable_x + cw, top_i - 1, top_o + 1, z_wall - 1, cable_cz)
    m -= cyl_y(2 * cw, top_i - 1, top_o + 1, p.cable_x, cable_cz)
    # cable clamp: a block only as wide as the saddle, hanging from the top wall in front of the
    # plate's tongue (the lips run on behind it); its lower part reaches the wall face through a
    # window in the plate. Pocket for the saddle from the wall side, channel and ridges, tapped
    # for the saddle's two M3 screws.
    m += box3(p.cable_x - clamp_hx, p.cable_x + clamp_hx, clamp_y0, top_i + 0.5, floor_front + 0.2, p.bridge_front)   # over the tongue
    m += box3(p.cable_x - clamp_hx, p.cable_x + clamp_hx, clamp_y0, clamp_y1, z_wall, floor_front + 0.21)           # down to the wall
    m -= box3(p.cable_x - sad_L / 2 - 0.3, p.cable_x + sad_L / 2 + 0.3, p.clamp_y - 3.8, p.clamp_y + 3.8, z_wall - 1, sad_front)
    m -= box3(p.cable_x - cw, p.cable_x + cw, clamp_y0 - 1, top_i + 0.01, z_wall - 1, chan_floor)
    for dy in (-2.4, 2.4):
        r = [(dy - 0.6, chan_floor + 0.01), (dy + 0.6, chan_floor + 0.01), (dy + 0.25, ridge_top), (dy - 0.25, ridge_top)]
        m += CrossSection([_ccw(r)]).extrude(2 * cw).transform(YZX).translate([p.cable_x - cw, p.clamp_y, 0])
    for sx in (-1, 1):
        m -= cyl_z(p.tap_d, sad_front - 1, p.bridge_front - 0.6, p.cable_x + sx * boss_dx, p.clamp_y)

    # magnet pockets in the bottom face (pendant use), in the side rails and a block ahead of them
    if p.magnets:
        rows = p.mag_z if isinstance(p.mag_z, (tuple, list)) else (p.mag_z,)
        zt = max(rows) + p.mag_d / 2 + p.mag_block_gap
        for sx in (-1, 1):
            if zt > carrier_front:   # front row sits ahead of the rail: add a solid block for it
                x0, x1 = sorted((sx * p.rail_in, sx * (ix + 0.5)))
                m += box3(x0, x1, bot_i - 0.5, bot_o + p.mag_h + 0.8, carrier_front - 0.01, zt) ^ ext(outer_cs, z_wall - 1, z_rim)
            for z in rows:
                for x in p.mag_x:
                    h = 3.1 if (x, z) in tuple(tuple(q) for q in p.mag_single) else p.mag_h
                    m -= cyl_y(p.mag_d, bot_o - 1, bot_o + h, sx * x, z)

    # right wall: USB-C slot and RESET pin hole
    usb = rrect(p.usb_w, p.usb_h, p.usb_h / 2 - 0.01).extrude(p.wall + 2).transform(YZX)
    m -= usb.translate([ix - 1, p.usb_y, p.usb_z])
    rst = Manifold.cylinder(p.wall + 2, p.reset_d / 2).rotate([0, 90, 0])
    m -= rst.translate([ix - 1, p.reset_y, p.reset_z])
    return m

# ---------------------------------------------------------------- saddle
def make_saddle():
    s = ext(rrect(sad_L, 7.0, 2.0), 0, p.saddle_t)
    tooth = [(-0.6, 0.01), (0.6, 0.01), (0.2, -p.tooth), (-0.2, -p.tooth)]   # in (Y, Z)
    w = 2 * cw - 0.4                     # tooth fits inside the bridge channel
    s += CrossSection([_ccw(tooth)]).extrude(w).transform(YZX).translate([-w / 2, 0, 0])
    for sx in (-1, 1):
        s -= cyl_z(p.saddle_clear, -2, p.saddle_t + 1, sx * boss_dx, 0)
        if p.saddle_csk_d > 0:
            dc = (p.saddle_csk_d - p.saddle_clear) / 2
            s -= cyl_z(p.saddle_clear, p.saddle_t - dc, p.saddle_t + 0.01, sx * boss_dx, 0, p.saddle_csk_d)
            s -= cyl_z(p.saddle_csk_d, p.saddle_t, p.saddle_t + 1, sx * boss_dx, 0)
    return s

# ---------------------------------------------------------------- output
def mesh_arrays(m):
    mm = m.to_mesh()
    return np.array(mm.vert_properties)[:, :3], np.array(mm.tri_verts)

def write_stl(m, path):
    V, F = mesh_arrays(m)
    tri = V[F]
    n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    n /= np.linalg.norm(n, axis=1)[:, None] + 1e-12
    data = np.zeros(len(F), dtype=[('n', '<f4', 3), ('v', '<f4', (3, 3)), ('a', '<u2')])
    data['n'] = n; data['v'] = tri
    with open(path, 'wb') as f:
        f.write(b'ComfoSense flush mount'.ljust(80, b' '))
        f.write(np.uint32(len(F)).tobytes()); f.write(data.tobytes())

def write_3mf(parts, path):
    objs, items = [], []
    for i, (name, m, (ox, oy)) in enumerate(parts, 1):
        V, F = mesh_arrays(m)
        vs = ''.join(f'<vertex x="{x:.4f}" y="{y:.4f}" z="{z:.4f}"/>' for x, y, z in V)
        ts = ''.join(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a, b, c in F)
        objs.append(f'<object id="{i}" name="{name}" type="model"><mesh><vertices>{vs}</vertices>'
                    f'<triangles>{ts}</triangles></mesh></object>')
        items.append(f'<item objectid="{i}" transform="1 0 0 0 1 0 0 0 1 {ox} {oy} 0"/>')
    model = ('<?xml version="1.0" encoding="UTF-8"?><model unit="millimeter" '
             'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">'
             f'<resources>{"".join(objs)}</resources><build>{"".join(items)}</build></model>')
    with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('[Content_Types].xml', '<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>')
        z.writestr('_rels/.rels', '<?xml version="1.0" encoding="UTF-8"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
        z.writestr('3D/3dmodel.model', model)

def to_bed(m):
    """drop a part so its lowest point is on z=0, centred in X/Y"""
    (x0, y0, z0), (x1, y1, z1) = np.array(m.bounding_box()[:3]), np.array(m.bounding_box()[3:])
    return m.translate([-(x0 + x1) / 2, -(y0 + y1) / 2, -z0])

def build():
    plate, shell, saddle = make_plate(), make_shell(), make_saddle()
    plate, shell, saddle = plate.simplify(1e-3), shell.simplify(1e-3), saddle.simplify(1e-3)
    saddle_asm = saddle.mirror([0, 0, 1]).translate([p.cable_x, p.clamp_y, sad_front])   # tooth toward the board
    return plate, shell, saddle, saddle_asm

if __name__ == '__main__':
    plate, shell, saddle, saddle_asm = build()
    # print orientation: plate and shell on their wall side, saddle with the tooth up
    pp = to_bed(plate); psh = to_bed(shell); ps = to_bed(saddle.mirror([0, 0, 1]))
    pq = to_bed(make_plate(wall_screws=False).simplify(1e-3))
    for n, m in (('shell', psh), ('back_plate_wall', pp), ('back_plate_pendant', pq), ('cable_saddle', ps)):
        write_stl(m, os.path.join(OUT, f'{n}.stl'))
    for name, pl, label in (('ComfoSense wall mount', pp, 'Back plate (wall)'), ('ComfoSense pendant', pq, 'Back plate (pendant)')):
        write_3mf([('Shell', psh, (0, 0)), (label, pl, (95, 0)), ('Cable saddle', ps, (95, 55))],
                  os.path.join(OUT, name + '.3mf'))
    for n, m in (('plate', plate), ('shell', shell), ('saddle', saddle)):
        bb = np.round(m.bounding_box(), 2)
        print(f'{n:8s} bbox {bb[:3]} .. {bb[3:]}  volume {m.volume()/1000:.1f} cm3  genus {m.genus()}')
    print('depth from wall to glass front: %.1f mm' % (p.glass_front - z_wall))
