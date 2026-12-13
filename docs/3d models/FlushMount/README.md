# ComfoSense flush wall mount, v2 (bezel-free, hangs like a smart thermostat)

The glass is the whole front of the unit, on all four edges. Behind it is a shell the same size as the glass, so its sides run flush with the glass edge. The shell's rim is a flat, square-edged face that sits just behind the glass.

It mounts like a smart thermostat. A flat **wall plate** screws to the wall. The **shell** is the walls and the board carrier in one part, and the board screws onto it. The shell hooks onto the top of the plate, and two screws up through its bottom wall lock it.

![layout](layout.png)
![preview](preview.png)

| File | What it is |
|---|---|
| `ComfoSense flush mount.3mf` | All three parts, already laid flat for printing |
| `flush_shell.stl`, `flush_plate.stl`, `flush_cable_saddle.stl` | The same parts as separate files |
| `pendant_shell.stl`, `pendant_plate.stl`, `ComfoSense pendant.3mf` | Pendant version that stands on a steel hood on magnets (see below) |
| `flush_mount.py` | Parametric source. Edit a number and re-run it, for example `python flush_mount.py cable_d=6.5` |

- **Size:** 84.2 × 84.2 mm (same as the glass), and 22.3 mm from the wall to the glass front.
- **Rim:** a flat face 1.6 mm wide on the sides and bottom (1.2 mm at the top, where the display ribbon is), 0.5 mm behind the glass. From the side you see the shell wall, the 0.5 mm gap (filled by the VHB if you use it), then the 0.7 mm glass edge. To have the rim touch the glass with no tape, run `python flush_mount.py vhb=0 rim_gap=0`.

## Which way is up

**Up is the end with the cable notch in the top wall.** On the board, the green plug is at the bottom and USB-C is on the right-hand side as you face the screen. The firmware assumes this way up (cable side = top of the picture). If you ever mount it cable-down, tap **Setup → Turn screen upside down** once; the setting is saved and touch flips with it.

## Pendant version (stands on a steel hood on magnets)

`python flush_mount.py pendant=1` writes `pendant_shell.stl`, `pendant_plate.stl` and `ComfoSense pendant.3mf` (the saddle is the same as the flush one). It uses the same plate, lips and bottom screws, and stands upright on its bottom edge with the cable going up. The differences:

- The plate has no wall-screw holes. It's just the back cover, cable clamp included.
- **Twenty-two 3 × 3 mm magnets** go into **twelve pockets** in the **bottom face**: two rows (back and front) of three per side at 29.5, 33.5 and 37.5 mm from centre, beside the two bottom screws. That doubles the contact area.
  - The back row sits in the solid bottom ends of the side rails. The front row sits in a solid block added ahead of the rails, which stops 1.5 mm short of the board.
  - Pockets are 6.1 mm deep and take a **stacked pair**, except the middle back pocket on each side. It takes **one** magnet, because a board-screw counterbore sits right above it.
  - Every pocket has at least 0.4 mm of plastic around it.
  - Let each pair snap together first, then glue it in flush with CA or epoxy, all the same way round.
- 8 × 10 mm magnets don't fit. A stacked pair pulls roughly 1.5× a single magnet, not 2×. The front row puts magnets about 4 mm further from the back edge, which helps against tipping backward. A pull on the cable toward the back is still the weakest direction, so leave a slack loop and tie the cable down a few cm behind the unit. Settings: `mag_z` (rows), `mag_x`, `mag_h` (3.1 for single magnets), `mag_single`.
- **Near a range, print in PETG or ASA, not PLA.** PLA starts to soften at about 55 °C. Standard N-grade magnets are fine up to about 80 °C.

## Parts

- **Wall plate** (52 × 77 mm, 2.4 mm thick): screws to the wall with 3 countersunk screws in a triangle. The top hole is a slot so you can level it before tightening the two lower ones. It carries:
  - **Cable clamp:** the Cat5e lies in a channel in the plate, and the **cable saddle** screws down over it with 2 screws. A tooth on the saddle and two ridges in the channel bite into the jacket, so a tug on the cable is taken by the plate and the wall screws, not by the wires. The two clamp posts are webbed to the plate's top edge and filleted at the base. (`post_tab=1` adds round pegs on the posts that go up into holes in the shell's top wall, as a second hook. They're off by default: the lips are enough and it prints easier without them.)
  - **Tongue:** along the top edge, the back of the plate is cut away 1.3 mm deep over the top 1.8 mm, so the edge stands off the wall. The shell's lips go behind it.
  - **Blocks:** two blocks at the bottom corners, 24 mm either side of centre, running right down to the shell's bottom wall (0.4 mm gap). The locking screws thread into them.
  - **Wire channel and plug trough:** a 1.2 mm deep channel down the middle (under the carrier's middle bar) and a plug-wide trough behind the green plug, with chamfered edges.
  - **Two locating pins** for the shell.
- **Shell** (walls + carrier in one part):
  - The board screws onto it with 4 M2.5 screws into its standoffs, through bosses that hold it 5.4 mm off the standoffs. The bosses have a 1.5 mm fillet where they meet the rails. The heads go in from the back, in recesses with countersinks.
  - Solid **rails** down both sides run from the wall to the carrier face, joined to the side walls, and a middle bar crosses between them. The middle bar has slots for the plate's pins and a groove for the wires.
  - **Top hook:** two 1.1 mm lips at the back of the top wall, either side of the cable notch, sit 1.5 mm up behind the plate's tongue, so the top can't pull away from the wall. The lips are flat on the wall side of the part, so they're easy to miss when you look at it.
  - **Locking screws:** two M2.5 × 8 flat heads go up from underside through clearance holes in the bottom wall (thickened by a 1 mm pad there, so the countersink has wall under it). They thread into the plate's blocks, so tightening pulls the plate down hard onto the shell's bottom wall. The top lips are behind the tongue and the bottom is pulled tight, so nothing can shift. The heads sit flush and only show from below.
  - A **notch** in the top wall for the cable, open at the back and arched over the cable so it prints cleanly.
  - A USB-C slot (to reflash without taking it apart) and a RESET pin hole in the right-hand wall.
- **Behind the plug:** 4.9 mm from the plug's back to the plate, 6.1 mm over the trough. The plate now goes all the way down, so tuck the wire slack around the clamp at the top.
- **VHB is optional.** The hook and screws hold the screen, and the carrier sits flat on the plate, so pressing the touchscreen pushes into the wall, not into the rim. Leave the VHB backing paper on as a spacer if you want a snug look.

## Hardware

All from the laptop screw kit (flat/countersunk heads), plus wall screws:

- 4 × **M2.5 × 8 flat head** (kit #15), board to shell. Each sits in a 2 mm recess with a 90° countersink, so the head ends up below the carrier's back face. About 2.1 mm of thread goes into the standoff.
- 2 × **M2.5 × 8 flat head** (kit #15), the locking screws. They pass through 2.6 mm of shell and a 0.4 mm gap, and about 5 mm threads into the plate's block.
- 2 × **M3 × 6 flat head** (kit #12) for the cable saddle.
- 3 × **#6 (3.5 mm) countersunk screws** with drywall anchors for the plate.

## Printing (Centauri Carbon, 0.6 mm nozzle)

- PETG or PLA, 0.3 mm layers, 3 walls, 20 % infill.
- **Wall plate:** wall side down, no supports. The tongue along the top edge is a short 1.8 mm overhang.
- **Shell:** wall side down (the rim face up). The rails, bosses and lips print from the bed. The middle bar is a 53 mm bridge, 2.4 mm above the bed: try it without supports; if your bridging sags, turn on supports for that area only.
- **Saddle:** tooth up.
- **Test fit first:**
  1. Screw the board onto the shell and check nothing touches.
  2. Hang the shell on the plate on the bench, fit the two locking screws and check it sits flat.
  3. Clamp a scrap of your cable to check the grip.

## Installing on site

1. Screw the wall plate to the wall, with the cable coming down the wall to the top of the plate. Put the top screw in first, level the plate on its slot, then fit the two lower screws.
2. Lay the cable in the channel and screw the saddle down over it.
3. Strip the jacket just below the saddle. Cut the 4 unused conductors short, or double them up on VIN and GND.
4. Leave about **10 cm** of the 4 wires below the clamp, enough to hold the screen in front of the wall while you plug in.
5. Wire VIN, GND, CAN L and CAN H into the green plug **off the board**, then press the plug onto the board (already screwed to the shell).
6. Route the wires down the plate's centre channel to the plug. Tuck the slack around the clamp at the top.
7. **Hang it:** tilt the screen, bottom away from the wall, and hook the top on first: the two lips at the back of the top wall go down behind the plate's tongue, and the cable goes into the notch. Then swing the bottom in until it sits flat. The plate fills the shell down to its bottom wall with only 0.3 mm to spare, so once it's in it can't shift up or down and the lips can't come off.
8. Put the two M2.5 × 8 screws up through the bottom wall until the heads are flush. Don't overtighten: they thread into plastic.
9. **To remove it:** take out the two bottom screws, swing the bottom out and lift the top off the tongue. Don't pry under the glass.

## Not verified

- Heights and the glass thickness come from Waveshare's STEP model, which is an older board revision. The Rev 4 terminal position comes from Waveshare's Rev 4 drawing. The collision checks and the tilt-in swing (hooked at the top, swung in from 10° to flat) pass, but test-fit before the trip.
- The locking screws sit about 4.5 mm off the wall, so you need a slim screwdriver with a long shaft, angled slightly.
- The clamp's saddle and screw heads come within 4.8 mm of the back of the board at the top centre. On Rev 4 that area is only printed lettering, but check it on the test fit.
- `cable_d` is set to 5.5 mm (your cable measured 5.3–5.5 mm). Tighten the saddle screws until the saddle seats on its posts. If the cable still slips, raise `squeeze` (default 1.6) in steps of 0.3.
- If the bottom won't swing in, raise `bot_gap` (default 0.3) or `block_gap` (default 0.6). If the top is hard to hook, lower `hook_e` (default 1.5).
- The previous design (box with side snap hooks) is in git history.
