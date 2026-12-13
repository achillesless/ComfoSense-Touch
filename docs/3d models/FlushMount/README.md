# ComfoSense mount, v3 (bezel-free, hangs like a smart thermostat)

The glass is the whole front of the unit, on all four edges. Behind it is a shell the same size as the glass, so its sides run flush with the glass edge. The shell's rim is a flat, square-edged face that sits just behind the glass.

**One shell, two back plates.** The **shell** is the walls, the board carrier and the cable clamp in one part, and the board screws onto it. The **back plate** only closes it up: the shell hooks onto its top edge, and two screws up through the shell's bottom wall pull it tight. The plate comes in two versions with the same shape, one with wall-screw holes and one without.

![layout](layout.png)
![preview](preview.png)

| File | What it is |
|---|---|
| `ComfoSense wall mount.3mf` | Shell + wall back plate + cable saddle, laid flat for printing |
| `ComfoSense pendant.3mf` | Shell + pendant back plate + cable saddle |
| `shell.stl` | The shell (same for both) |
| `back_plate_wall.stl` | Back plate with 3 countersunk wall-screw holes |
| `back_plate_pendant.stl` | Same plate, no screw holes |
| `cable_saddle.stl` | Cable clamp saddle (same for both) |
| `flush_mount.py` | Parametric source. Edit a number and re-run it, for example `python flush_mount.py cable_d=6.5` |

- **Size:** 84.2 × 84.2 mm (same as the glass), and 22.3 mm from the wall to the glass front.
- **Rim:** a flat face 1.6 mm wide on the sides and bottom (1.2 mm at the top, where the display ribbon is), 0.5 mm behind the glass. From the side you see the shell wall, the 0.5 mm gap (filled by the VHB if you use it), then the 0.7 mm glass edge. To have the rim touch the glass with no tape, run `python flush_mount.py vhb=0 rim_gap=0`.

## Which way is up

**Up is the end with the cable notch in the top wall.** On the board, the green plug is at the bottom and USB-C is on the right-hand side as you face the screen. The firmware assumes this way up (cable side = top of the picture). If you ever mount it cable-down, tap **Setup → Turn screen upside down** once; the setting is saved and touch flips with it.

## Parts

- **Shell** (walls + carrier + cable clamp in one part):
  - The board screws onto it with 4 M2.5 screws into its standoffs, through bosses that hold it 5.4 mm off the standoffs. The bosses have a 1.5 mm fillet where they meet the rails. The heads go in from the back, in recesses with countersinks.
  - Solid **rails** down both sides run from the wall to the carrier face, joined to the side walls, and a middle bar crosses between them. The middle bar has slots for the plate's pins and a groove for the wires.
  - **Cable clamp:** built into the filled top, right up against the inside of the top wall. The saddle pocket is in its back face, with the cable channel running from the top-wall notch down through it and two ridges. Only a 7 mm strip (the saddle's height) stands forward of the rest, to give the channel a floor and the screws depth. The **cable saddle** goes on from the wall side, over the cable, with 2 M3 screws. A tooth on the saddle and the ridges bite into the jacket, so a tug on the cable is taken by the shell, not by the wires. The cable stays clamped to the unit when you lift it off. The clamp is 3.2 mm clear of the back of the board.
  - **Filled top and hook:** the shell is solid between the rails across the top, only 9 mm tall: just enough for the cable clamp, standing on the wall face. A 1.1 mm lip along its bottom edge hangs 1.5 mm down behind the plate's straight top edge, so the top can't pull away from the wall. The lip has a 6 mm gap in the middle where the cable channel runs out, so the cable and wires lay straight in. The lip is flat on the wall side of the part, so it's easy to miss when you look at it.
  - **Locking screws:** two M2.5 × 8 flat heads go up from underneath through clearance holes in the bottom wall (thickened by a 1 mm pad there, so the countersink has wall under it). They thread into the plate's blocks, so tightening pulls the plate down hard onto the shell's bottom wall. With the lip behind the plate edge and the bottom pulled tight, nothing can shift. The heads sit flush and only show from below.
  - A **notch** in the top wall for the cable, open at the back and arched over the cable so it prints cleanly.
  - **Magnet pockets** in the bottom face (for the pendant; leave them empty on a wall). See below.
  - A USB-C slot (to reflash without taking it apart) and a RESET pin hole in the right-hand wall.
- **Back plate** (52 × 72 mm, 2.4 mm thick), only for closing it up. It stops just under the shell's filled top, with a straight top edge:
  - **Tongue:** along the straight top edge, the back of the plate is cut away 1.3 mm deep over the top 1.8 mm, so the edge stands off the wall. The shell's lip goes behind it.
  - **Blocks:** two blocks at the bottom corners, 24 mm either side of centre, running down to the shell's bottom wall (0.4 mm gap). The locking screws thread into them. Elsewhere the plate's bottom edge is 0.3 mm from the shell's bottom wall.
  - **Wire channel and plug trough:** a 1.2 mm deep channel down the middle (under the carrier's middle bar) and a plug-wide trough behind the green plug, with chamfered edges.
  - **Two locating pins** for the shell.
  - **Wall version only:** 3 countersunk screw holes in a triangle. The top hole is a slot so you can level the plate before tightening the two lower ones.
- **Behind the plug:** 4.9 mm from the plug's back to the plate, 6.1 mm over the trough. Tuck spare wire between the clamp and the middle bar.
- **VHB is optional.** The hook and screws hold the screen, and the carrier sits flat on the plate, so pressing the touchscreen pushes into the wall, not into the rim. Leave the VHB backing paper on as a spacer if you want a snug look.

## Pendant use (stands on a steel hood on magnets)

Print the pendant back plate. The unit stands upright on its bottom edge with the cable going up.

- **Twenty-two 3 × 3 mm magnets** go into **twelve pockets** in the **bottom face**: two rows (back and front) of three per side at 29.5, 33.5 and 37.5 mm from centre, beside the two bottom screws.
  - The back row sits in the solid bottom ends of the side rails. The front row sits in a solid block ahead of the rails, which stops 1.5 mm short of the board.
  - Pockets are 6.1 mm deep and take a **stacked pair**, except the middle back pocket on each side. It takes **one** magnet, because a board-screw counterbore sits right above it.
  - Every pocket has at least 0.4 mm of plastic around it.
  - Let each pair snap together first, then glue it in flush with CA or epoxy, all the same way round.
- A stacked pair pulls roughly 1.5× a single magnet, not 2×. A pull on the cable toward the back is the weakest direction, so leave a slack loop and tie the cable down a few cm behind the unit. Settings: `mag_z` (rows), `mag_x`, `mag_h` (3.1 for single magnets), `mag_single`; `magnets=0` leaves the pockets out.
- **Near a range, print in PETG or ASA, not PLA.** PLA starts to soften at about 55 °C. Standard N-grade magnets are fine up to about 80 °C.

## Hardware

All from the laptop screw kit (flat/countersunk heads), plus wall screws:

- 4 × **M2.5 × 8 flat head** (kit #15), board to shell. Each sits in a 2 mm recess with a 90° countersink, so the head ends up below the carrier's back face. About 2.1 mm of thread goes into the standoff.
- 2 × **M2.5 × 8 flat head** (kit #15), the locking screws. They pass through 2.6 mm of shell and a 0.4 mm gap, and about 5 mm threads into the plate's block.
- 2 × **M3 × 8 or × 10 flat head** for the cable saddle. They pass through the 2.8 mm saddle; the holes in the clamp block are 7.7 mm deep.
- Wall version: 3 × **#6 (3.5 mm) countersunk screws** with drywall anchors.

## Printing (Centauri Carbon, 0.6 mm nozzle)

- PETG or PLA, 0.3 mm layers, 3 walls, 20 % infill.
- **Back plate:** wall side down, no supports. The tongue along the top edge is a short 1.8 mm overhang.
- **Shell:** wall side down (the rim face up). The rails, filled top, pads and lip print from the bed. The middle bar is a 53 mm bridge, 2.4 mm above the bed: try it without supports; if your bridging sags, turn on supports for that area only. The roof of the saddle pocket is a 22 mm bridge.
- **Saddle:** tooth up.
- **Test fit first:**
  1. Screw the board onto the shell and check nothing touches.
  2. Clamp a scrap of your cable in the shell to check the grip.
  3. Hang the shell on the plate on the bench, fit the two locking screws and check it sits flat.

## Installing on site

1. **Wall version:** screw the back plate to the wall, below where the cable comes down. Put the top screw in first, level the plate on its slot, then fit the two lower screws.
2. With the board already screwed to the shell, lay the cable down through the notch in the top wall and into the channel in the clamp block. Put the saddle in its pocket over the cable, tooth toward the cable, and screw it down until it seats.
3. Strip the jacket just below the saddle. Cut the 4 unused conductors short, or double them up on VIN and GND.
4. Wire VIN, GND, CAN L and CAN H into the green plug **off the board**, then press the plug onto the board. Run the wires down the middle under the middle bar.
5. **Hang it:** tilt the screen, bottom away from the wall, and hook it on first: the lip along the bottom of the filled top goes down behind the plate's top edge. Then swing the bottom in until it sits flat. The plate fills the shell down to its bottom wall with only 0.3 mm to spare, so once it's in it can't shift up or down.
6. Put the two M2.5 × 8 screws up through the bottom wall and tighten until the heads are flush. Don't overtighten: they thread into plastic.
7. **To remove it:** take out the two bottom screws, swing the bottom out and lift the top off the tongue. The cable stays clamped to the shell. Don't pry under the glass.

## Not verified

- Heights and the glass thickness come from Waveshare's STEP model, which is an older board revision. The Rev 4 terminal position comes from Waveshare's Rev 4 drawing. The collision checks, board clearance and the tilt-in swing against the plate (hooked at the lip, swung in from 10° to flat, saddle included) pass. The shell above the lip leans into the wall by about 0.19 mm per degree of tilt while you hook it on; test-fit first.
- The locking screws sit about 4.5 mm off the wall, so you need a slim screwdriver with a long shaft, angled slightly.
- `cable_d` is set to 5.5 mm (your cable measured 5.3–5.5 mm). Tighten the saddle screws until the saddle seats in its pocket. If the cable still slips, raise `squeeze` (default 1.6) in steps of 0.3.
- If the bottom won't swing in, raise `bot_gap` (default 0.3) or `block_gap` (default 0.4). If the top is hard to hook, lower `hook_e` (default 1.5).
- Earlier designs (plate-mounted clamp, drop-on hang, box with side snap hooks) are in git history.
