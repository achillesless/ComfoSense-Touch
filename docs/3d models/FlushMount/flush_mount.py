"""
ComfoSense flush wall mount for the Waveshare ESP32-S3-Touch-LCD-4 (Rev 4)
==========================================================================
Bezel-free: the 84.2 mm glass is the whole front, on all four edges. A shallow
back box sits behind the glass; the cable enters through its top wall and is
clamped inside. The green plug's wires leave its back face and bend over in a
window cut through the back plate.

Parts (all printed, no supports):
  box      - screws to the wall (2 screws); release slots in both side walls
  carrier  - screws to the 4 M2.5 standoffs on the back of the board,
             snaps into the box with two hooks
  saddle   - cable clamp, 2 x M3 screws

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
    pcb_x=37.26, pcb_top=39.23, pcb_bot=-37.29,
    # box
    inset=0.0,           # box outline inside the glass edge (per side); 0 = flush with the glass
    wall=1.6,            # side walls
    wall_top=1.2,        # top wall (display ribbon sits just inside it)
    wall_bot=1.6,
    corner_r=2.0,
    rim_chamfer=0.0,     # 45 deg chamfer on the outer front edge (0 = flat rim face to the glass)
    rim_gap=0.1,         # gap between box rim and the VHB ring
    floor=2.4,           # back plate thickness
    chin=0.0,            # strip below the glass (0 = none: plug wires enter from the back)
    chin_gap=0.4,        # gap between glass bottom edge and chin
    chin_front=1.6,      # chin front plate thickness (flush with the glass front)
    # carrier
    spacer=5.4,          # carrier front face above standoff tops (3.4 clears parts; +2 gives the plug wires room)
    plate=2.5,           # carrier plate thickness
    screw_clear=2.8,     # M2.5 clearance (carrier to standoffs)
    cbore_d=5.4, cbore_h=2.0,   # recess for the M2.5 head, so an 8 mm screw reaches the standoff
    carrier_csk=True,    # 90 deg countersink at the bottom of the recess for flat (countersunk) heads
    saddle_csk_d=6.0,    # M3 flat-head countersink in the saddle top (0 = plain hole for pan heads)
    saddle_clear=3.4,    # M3 clearance in the saddle
    pin_d=4.0, pin_clear=0.4, pin_x=20.0, pin_y=0.0,
    # snap hooks
    hook_y=2.0,          # hook centre (Y)
    hook_len=8.0,        # hook bump length (Y)
    hook_out=39.5,       # hook tip X (box inner wall is at glass/2-inset-wall)
    lip_in=1.6,          # lip protrudes this far from the box wall (edge at X 38.9, 0.6 under the hook tip)
    hook_play=0.2,       # Z play when latched
    release_w=5.0,       # release slot in each side wall (Y length), push a pin in to free the hook
    release_h=1.6,       # release slot height (Z)
    beam_w=1.8, beam_slot=1.2, beam_len=20.0,
    # cable (enters through the top wall, clamped just inside)
    cable_d=5.5,         # Cat5e outside diameter (measured 5.3-5.5)
    cable_x=0.0,         # cable entry X
    clamp_y=35.0,        # clamp centre Y
    pocket=1.4,          # cable channel sunk into the back plate
    ridge=0.8,           # gripping ridges across the channel floor
    squeeze=1.6,         # how far the saddle tooth presses into the jacket (at cable_d)
    saddle_t=2.8, tooth=1.0,
    tap_d=2.7,           # self-tap pilot for M3 into the printed clamp bosses
    post_fillet=1.5,     # fillet radius where the clamp posts meet the back plate
    # wire channel: the 4 conductors pass under the carrier's middle bar
    wire_x0=-6.0, wire_x1=15.5,
    wire_ch_carrier=1.3, # groove in the back of the middle bar
    wire_ch_floor=1.2,   # groove in the box back plate under it
    wire_y0=-30.0,       # groove runs down past the bar toward the plug, ending level with the lower wall screw
    wire_chamfer=1.0,    # 45 deg chamfer on the back-plate groove edges
    wire_chamfer_bar=0.6,  # 45 deg chamfer where the groove ceiling meets the bar's top/bottom faces
    # wall screws (#6 / 3.5 mm countersunk)
    ws_d=4.0, ws_csk=8.0,
    ws_top=(0.0, 18.0), ws_bot=(-31.5, -26.0), ws_bot2=(31.5, -26.0), ws_slot=9.0,   # lower screw sits under the carrier's left rail, clear of the plug trough
    plug_trough=(-21.0, 21.0, -38.5, -14.0),   # 1.2 mm deep pocket behind the green plug (x0, x1, y0, y1); 0 = none
    # window through the back plate behind the green plug, so the wires leaving the
    # back of the plug can bend over against the wall (x0, x1, y0, y1)
    plug_win=0,          # optional window, e.g. plug_win=(-20.5,20.5,-38.5,-16.0); move ws_bot out of it
    win_chamfer=1.0,     # front-edge chamfer on the window (wall side gets 0.6)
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

def chamfered_pocket(x0, x1, y0, y1, z_floor, z_open, c, open_up=True):
    """rectangular groove with 45 deg chamfers of size c on its open edges"""
    w, h = x1 - x0, y1 - y0
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    base = CrossSection.square([w, h], center=True)
    m = ext(base, min(z_floor, z_open) - (0 if open_up else 1), max(z_floor, z_open) + (1 if open_up else 0))
    sc = [(w + 2 * c) / w, (h + 2 * c) / h]
    ch = base.extrude(c + 0.01, scale_top=sc)
    if open_up:
        m += ch.translate([0, 0, z_open - c])
    else:
        m += ch.mirror([0, 0, 1]).translate([0, 0, z_open + c])
    return m.translate([cx, cy, 0])

def _ccw(pts):
    a = sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]))
    return pts if a > 0 else pts[::-1]

def prism_xz(pts, y0, y1):
    """polygon given in (X, Z), extruded along Y from y0 to y1"""
    m = CrossSection([_ccw(list(pts))]).extrude(y1 - y0)   # (u, v, w)
    return m.rotate([90, 0, 0]).translate([0, y1, 0])     # -> (u, y1 - w, v)

# ---------------------------------------------------------------- derived
half = p.glass / 2
bx = half - p.inset                 # box outer half width
ix = bx - p.wall                    # box inner half width
top_o = half - p.inset              # box outer top Y
top_i = top_o - p.wall_top
if p.chin > 0:
    chin_top = -half - p.chin_gap   # chin top face (just below the glass edge)
    bot_o = -half - p.chin          # box outer bottom Y
else:
    bot_o = -half + p.inset         # no chin: bottom edge tucked under the glass like the others
    chin_top = bot_o - 1.0
bot_i = bot_o + p.wall_bot
z_front = p.glass_front             # chin front flush with glass
z_rim = p.glass_back - p.vhb - p.rim_gap
carrier_front = p.standoff_top - p.spacer
carrier_back = carrier_front - p.plate
floor_front = carrier_back
z_wall = floor_front - p.floor      # wall surface
# cable clamp stack (from the back plate up)
cable_bot = floor_front - p.pocket + p.ridge
cable_cz = cable_bot + p.cable_d / 2
boss_top = cable_bot + p.cable_d - p.squeeze + p.tooth    # saddle plate rests here
boss_dx = p.cable_d / 2 + 4.5

YZX = [[0, 0, 1, 0], [1, 0, 0, 0], [0, 1, 0, 0]]   # maps (a, b, c) -> (X=c, Y=a, Z=b)

# ---------------------------------------------------------------- box
def make_box():
    outer_cs = rrect(2 * bx, top_o - bot_o, p.corner_r, 0, (top_o + bot_o) / 2)
    inner_cs = rrect(2 * ix, top_i - bot_i, 0.5, 0, (top_i + bot_i) / 2)
    shell = ext(outer_cs, z_wall, z_front) - ext(inner_cs, floor_front, z_front + 1)
    # open front behind the glass: walls stop at the rim (under the VHB ring)
    shell -= box3(-bx - 1, bx + 1, chin_top, top_o + 1, z_rim, z_front + 1)
    # chamfer the outer front edge
    if p.rim_chamfer > 0 and p.chin <= 0:
        c = p.rim_chamfer
        w, h = 2 * bx, top_o - bot_o
        cy0 = (top_o + bot_o) / 2
        base = rrect(w, h, p.corner_r)
        keep = base.extrude(c, scale_top=[(w - 2 * c) / w, (h - 2 * c) / h]).translate([0, cy0, z_rim - c])
        ring = ext(rrect(w + 2, h + 2, p.corner_r, 0, cy0), z_rim - c, z_rim + 0.01) - keep
        shell -= ring
    # chin front plate, flush with the glass front
    if p.chin > 0:
        plate = box3(-bx, bx, bot_o, chin_top, z_front - p.chin_front, z_front)
        shell += plate ^ ext(outer_cs, z_wall, z_front)

    # snap lips on both side walls
    hy0, hy1 = p.hook_y - p.hook_len / 2 - 2, p.hook_y + p.hook_len / 2 + 2
    z1, play = carrier_front, p.hook_play
    zf = lambda x: z1 - 0.9 + play + (p.hook_out - x)     # 45 deg face, parallel to hook
    lx = ix - p.lip_in
    lip = [(ix + 0.01, zf(ix)), (lx, zf(lx)), (lx, zf(lx) + 0.6), (ix + 0.01, zf(lx) + 2.3)]
    lipR = prism_xz(lip, hy0, hy1)
    shell += lipR + lipR.mirror([1, 0, 0])

    # locating pins
    for sx in (-1, 1):
        shell += cyl_z(p.pin_d, floor_front - 0.01, carrier_front - 0.2, sx * p.pin_x, p.pin_y)
        shell += cyl_z(p.pin_d, carrier_front - 0.2, carrier_front + 0.3, sx * p.pin_x, p.pin_y, p.pin_d - 1.0)

    # cable: hole through the top wall, channel in the back plate, ridges, clamp bosses
    hole = Manifold.cylinder(p.wall_top + 3, (p.cable_d + 0.6) / 2).rotate([-90, 0, 0])
    shell -= hole.translate([p.cable_x, top_i - 1, cable_cz])
    cw = p.cable_d / 2 + 0.3                                 # snug: the cable can't roll off the tooth
    shell -= box3(p.cable_x - cw, p.cable_x + cw, p.clamp_y - 6, top_i + 0.01,
                  floor_front - p.pocket, floor_front + 0.01)
    for dy in (-2.4, 2.4):                                  # ridges under the cable
        r = [(dy - 0.6, floor_front - p.pocket - 0.01), (dy + 0.6, floor_front - p.pocket - 0.01),
             (dy + 0.25, cable_bot), (dy - 0.25, cable_bot)]
        rg = CrossSection([_ccw(r)]).extrude(2 * cw).transform(YZX)
        shell += rg.translate([p.cable_x - cw, p.clamp_y, 0])
    # clamp posts: each post is joined to the top wall by a web, and both get a
    # fillet where they meet the back plate (stepped in 0.25 mm layers)
    keep_clear = box3(p.cable_x - cw - 0.3, p.cable_x + cw + 0.3, p.clamp_y - 8, top_o + 1, floor_front - 1, boss_top + 1)
    for sx in (-1, 1):
        bxp = p.cable_x + sx * boss_dx
        foot = (CrossSection.circle(3.0).translate([bxp, p.clamp_y])
                + CrossSection.square([6.0, top_i + 0.5 - p.clamp_y]).translate([bxp - 3.0, p.clamp_y]))
        post = ext(foot, floor_front - 0.01, boss_top)
        f, n = p.post_fillet, max(1, int(round(p.post_fillet / 0.25)))
        for i in range(n):
            h = (i + 0.5) * f / n
            off = f - (f * f - (f - h) ** 2) ** 0.5
            post += ext(foot.offset(off, JoinType.Round), floor_front - 0.01 + i * f / n, floor_front + (i + 1) * f / n)
        post = (post - keep_clear) ^ ext(inner_cs, floor_front - 1, boss_top + 1)
        shell += post
        shell -= cyl_z(p.tap_d, floor_front - 1.0, boss_top + 1, bxp, p.clamp_y)

    # wire channel under the carrier's middle bar
    shell -= chamfered_pocket(p.wire_x0, p.wire_x1, p.wire_y0, 8.0, floor_front - p.wire_ch_floor, floor_front, p.wire_chamfer)
    # trough as wide as the green plug, for the wires leaving its back and some slack
    if p.plug_trough:
        s0 = p.plug_trough
        shell -= chamfered_pocket(s0[0], s0[1], s0[2], s0[3], floor_front - p.wire_ch_floor, floor_front, p.wire_chamfer)

    # window behind the plug (wire bend room down to the wall surface)
    # 45 deg chamfers on both edges so the wires bend over a soft edge
    if p.plug_win:
        wx0, wx1, wy0, wy1 = p.plug_win
        w, h, c = wx1 - wx0, wy1 - wy0, p.win_chamfer
        cx, cy = (wx0 + wx1) / 2, (wy0 + wy1) / 2
        base = rrect(w, h, 2.0)
        win = ext(base, z_wall - 1, floor_front + 1)
        sc = [(w + 2 * c) / w, (h + 2 * c) / h]
        win += base.extrude(c + 0.01, scale_top=sc).translate([0, 0, floor_front - c])          # front edge
        cb = 0.6                                                                                  # wall-side edge
        back = base.offset(cb, JoinType.Round).extrude(cb + 0.01,
                 scale_top=[w / (w + 2 * cb), h / (h + 2 * cb)]).translate([0, 0, z_wall - 0.01])
        win += back
        shell -= win.translate([cx, cy, 0])

    # wall screws: countersunk from the front (reachable before the screen goes on)
    def csk(x, y, slot=0.0):
        h = Manifold()
        for xx in ([x] if slot == 0 else list(np.linspace(x - slot / 2 + p.ws_d / 2, x + slot / 2 - p.ws_d / 2, 9))):
            h += cyl_z(p.ws_d, z_wall - 1, floor_front + 1, xx, y)
            h += cyl_z(p.ws_d, floor_front - (p.ws_csk - p.ws_d) / 2 - 0.2, floor_front + 0.01, xx, y, p.ws_csk + 0.02)
            h += cyl_z(p.ws_csk + 0.02, floor_front, floor_front + 3, xx, y)
        return h
    shell -= csk(*p.ws_top, slot=p.ws_slot)
    shell -= csk(*p.ws_bot)
    if p.ws_bot2:
        shell -= csk(*p.ws_bot2)

    # release slots: a paperclip / 1.5 mm hex key through the side wall pushes the hook tip in
    rz0 = floor_front + 0.15
    for sx in (-1, 1):
        x0, x1 = sorted((sx * (ix + 0.01), sx * (bx + 1)))
        sl = rrect(p.release_w, p.release_h, p.release_h / 2 - 0.01).extrude(x1 - x0).transform(YZX)
        shell -= sl.translate([x0, p.hook_y, rz0 + p.release_h / 2])

    # right wall: USB-C slot and RESET pin hole
    usb = rrect(p.usb_w, p.usb_h, p.usb_h / 2 - 0.01).extrude(p.wall + 2).transform(YZX)
    shell -= usb.translate([ix - 1, p.usb_y, p.usb_z])
    rst = Manifold.cylinder(p.wall + 2, p.reset_d / 2).rotate([0, 90, 0])
    shell -= rst.translate([ix - 1, p.reset_y, p.reset_z])
    return shell

# ---------------------------------------------------------------- carrier
def make_carrier():
    z0, z1 = carrier_back, carrier_front
    px = p.pcb_x - 0.26          # carrier outer edge (inside PCB edge)
    rail_in = 27.0
    cs = CrossSection()
    for sx in (-1, 1):
        x0, x1 = sorted((sx * rail_in, sx * px))
        cs += CrossSection.square([x1 - x0, 76.6]).translate([x0, -37.8])   # top end covers the counterbore
    cs += CrossSection.square([2 * px, 12.0]).translate([-px, -6.0])        # middle bar
    # (the top is left open for the cable clamp)
    m = ext(cs, z0, z1)

    # spring beams + hooks
    by0 = p.hook_y - p.hook_len / 2 - 1.0
    by1 = by0 + p.beam_len
    for sx in (-1, 1):
        xo = px; xb = px - p.beam_w; xs = xb - p.beam_slot
        x0, x1 = sorted((sx * xs, sx * xb))
        m -= box3(x0, x1, by0 - p.beam_slot, by1, z0 - 1, z1 + 1)
        x0, x1 = sorted((sx * xs, sx * (xo + 1)))
        m -= box3(x0, x1, by0 - p.beam_slot, by0, z0 - 1, z1 + 1)
        hook = [(xo - 0.5, z0), (38.5, z0), (p.hook_out, z0 + 1.0), (p.hook_out, z1 - 0.9),
                (p.hook_out - 0.9, z1), (xo - 0.5, z1)]
        hk = prism_xz(hook, p.hook_y - p.hook_len / 2, p.hook_y + p.hook_len / 2)
        m += hk if sx > 0 else hk.mirror([1, 0, 0])

    # bosses on the standoffs, screw holes, counterbores (heads sit flush on the back)
    for sx in (-1, 1):
        for sy in (p.standoff_y_top, p.standoff_y_bot):
            x = sx * p.standoff_x
            m += cyl_z(6.5, z1 - 0.01, p.standoff_top, x, sy)
            m -= cyl_z(p.screw_clear, z0 - 1, p.standoff_top + 1, x, sy)
            m -= cyl_z(p.cbore_d, z0 - 1, z0 + p.cbore_h, x, sy)
            if p.carrier_csk:    # cone seat for a flat head, widening toward the recess
                zc = z0 + p.cbore_h
                m -= cyl_z(p.cbore_d, zc - 0.01, zc + (p.cbore_d - p.screw_clear) / 2, x, sy, p.screw_clear)
    for sx in (-1, 1):
        m -= cyl_z(p.pin_d + p.pin_clear, z0 - 1, z1 + 1, sx * p.pin_x, p.pin_y)
    # wire channel across the back of the middle bar
    m -= box3(p.wire_x0, p.wire_x1, -7.0, 7.0, z0 - 1, z0 + p.wire_ch_carrier)
    zc, c = z0 + p.wire_ch_carrier, p.wire_chamfer_bar
    for sy in (-1, 1):                       # soften the edges the wires bend round
        tri = [(6.0 + 0.01, zc - 0.01), (6.0 + 0.01, zc + c), (6.0 - c, zc - 0.01)]
        wedge = CrossSection([_ccw(tri)]).extrude(p.wire_x1 - p.wire_x0).transform(YZX).translate([p.wire_x0, 0, 0])
        m -= wedge if sy > 0 else wedge.mirror([0, 1, 0])
    return m

# ---------------------------------------------------------------- saddle
def make_saddle():
    L = 2 * boss_dx + 6.0
    s = ext(rrect(L, 7.0, 2.0), 0, p.saddle_t)
    tooth = [(-0.6, 0.01), (0.6, 0.01), (0.2, -p.tooth), (-0.2, -p.tooth)]   # in (Y, Z)
    w = p.cable_d + 1.0
    s += CrossSection([_ccw(tooth)]).extrude(w).transform(YZX).translate([-w / 2, 0, 0])
    for sx in (-1, 1):
        s -= cyl_z(p.saddle_clear, -2, p.saddle_t + 1, sx * boss_dx, 0)
        if p.saddle_csk_d > 0:   # flat head sits flush with the saddle top
            dc = (p.saddle_csk_d - p.saddle_clear) / 2
            s -= cyl_z(p.saddle_clear, p.saddle_t - dc, p.saddle_t + 0.01, sx * boss_dx, 0, p.saddle_csk_d)
            s -= cyl_z(p.saddle_csk_d, p.saddle_t, p.saddle_t + 1, sx * boss_dx, 0)
    return s, boss_top, boss_top - p.tooth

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
    box = make_box(); carrier = make_carrier()
    saddle, boss_top, rib_bottom = make_saddle()
    saddle_asm = saddle.translate([p.cable_x, p.clamp_y, boss_top])
    # merge coincident edges left by coplanar unions (keeps STL watertight)
    box, carrier, saddle = box.simplify(1e-3), carrier.simplify(1e-3), saddle.simplify(1e-3)
    saddle_asm = saddle.translate([p.cable_x, p.clamp_y, boss_top])
    return box, carrier, saddle, saddle_asm

if __name__ == '__main__':
    box, carrier, saddle, saddle_asm = build()
    # print orientation: box on its back (wall side down), carrier back face down,
    # saddle flat with rib up
    pb = to_bed(box); pc = to_bed(carrier); ps = to_bed(saddle.mirror([0, 0, 1]))
    for n, m in (('box', pb), ('carrier', pc), ('cable_saddle', ps)):
        write_stl(m, os.path.join(OUT, f'flush_{n}.stl'))
    write_3mf([('Box', pb, (0, 0)), ('Carrier', pc, (95, 0)), ('Cable saddle', ps, (95, 55))],
              os.path.join(OUT, 'ComfoSense flush mount.3mf'))
    for n, m in (('box', box), ('carrier', carrier), ('saddle', saddle)):
        bb = np.round(m.bounding_box(), 2)
        print(f'{n:8s} bbox {bb[:3]} .. {bb[3:]}  volume {m.volume()/1000:.1f} cm3  genus {m.genus()}')
    print('depth from wall to glass front: %.1f mm' % (p.glass_front - z_wall))
