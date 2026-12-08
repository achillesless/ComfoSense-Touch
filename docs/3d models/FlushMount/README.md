# ComfoSense flush wall mount, v1 (bezel-free, no chin, cable out the top)

The glass is the whole front of the unit, on all four edges. The box sits behind the glass and is the same size, so its sides run flush with the glass edge. The top of the box walls is a flat, square-edged face that sits behind the glass. (`rim_chamfer=0.6` puts a chamfer back on the outer edge if you ever want one.) The green plug's wires go into the back of the plug, so no strip under the screen is needed.

![layout](layout.png)
![preview](preview.png)

| File | What it is |
|---|---|
| `ComfoSense flush mount.3mf` | All three parts, already laid flat for printing |
| `flush_box.stl`, `flush_carrier.stl`, `flush_cable_saddle.stl` | The same parts as separate files |
| `flush_mount.py` | Parametric source. Edit a number and re-run it, for example `python flush_mount.py cable_d=6.5` |

- **Size:** 84.2 × 84.2 mm (same as the glass), and 22.3 mm from the wall to the glass front.
- **Rim:** a flat face 1.6 mm wide on the sides and bottom (1.2 mm at the top, where the display ribbon is), 0.5 mm behind the glass. From the side you see the box wall, the 0.5 mm gap (filled by the VHB if you use it), then the 0.7 mm glass edge. To have the rim touch the glass with no tape, run `python flush_mount.py vhb=0 rim_gap=0`.

## Parts

- **Box:** screws to the wall through its back plate with 3 countersunk screws in a triangle, so it can't rock even on an uneven wall. You reach all three from the front before the screen goes on. The top hole (centre) is a slot, so you can level the box before tightening the lower screws. The two lower screws sit out to the sides, under the carrier's rails, so they're clear of the plug area; their heads sit just below the back-plate surface, so the carrier rests flat over them.
- **Wire channel:** a groove in the back plate plus a groove in the back of the carrier's middle bar, giving a 21 mm wide, 2.5 mm high tunnel. The back-plate groove carries on 1.2 mm deep below the bar, down to level with the lower wall screw (about 38 mm long in all), so the wires sit lower all the way to the plug and the box uses less plastic. The edges the wires bend over are chamfered at 45°: 1.0 mm on the back-plate groove, 0.6 mm where the groove meets the bar's top and bottom faces.
- **Behind the plug:** the wires come out of the back of the green plug, and there's 4.9 mm between the plug and the back plate, room for the conductors to bend over flat. (It was 2.9 mm; the carrier now stands 2 mm further off the board.) Behind the plug there's also a **trough** as wide as the plug (42 × 24.5 mm, 1.2 mm deep, chamfered edges), which makes it 6.1 mm to the plug and gives room to tuck in some slack. It joins the wire channel. For even more room, `plug_win=(-20.5,20.5,-38.5,-16.0)` cuts a window right through the back plate there.
- **Cable clamp:** the Cat5e comes in through a hole in the top wall and lies in a channel in the back plate. The **cable saddle** screws down over it with 2 screws. A tooth on the saddle and two ridges in the channel bite into the jacket from both sides, so a tug on the cable is taken by the box and the wall screws, not by the wires. The two clamp posts are joined to the top wall by a web and have a 1.5 mm fillet where they meet the back plate, so tightening the screws or tugging the cable can't snap them off at the base.
- **Carrier:** an H-shaped plate that screws onto the 4 M2.5 threaded standoffs on the back of the board. It sits 5.4 mm above the standoffs on 6.5 mm bosses: 2 mm more than the original spacers, to give the plug wires room. Two spring hooks on its sides click behind lips in the box, and two pins in the box line it up.
- **Right-hand side:** a USB-C slot (to reflash without taking it apart) and a pin hole for the RESET button.
- **Release slots:** one small slot low on each side wall, level with the hook. Push a paperclip or a 1.5 mm hex key in about 3 mm to press the hook in.
- **VHB is optional.** The hooks hold the screen, and the carrier sits flat on the back plate, so pressing the touchscreen pushes into the box, not into the rim. Without the tape there's a 0.5 mm gap between the glass and the rim, and up to 0.2 mm of in-and-out play. For a tighter fit with no stickiness, leave the VHB's backing paper on as a spacer. If you peel the backing and stick the screen to the rim, the release slots won't free it.

## Hardware

Both screw types come from the laptop screw kit (flat/countersunk heads, black):

- 4 × **M2.5 × 8 flat head** (kit #15), carrier to board. Each sits in a 2 mm recess on the back of the carrier with a 90° countersink at its floor, so the head ends up below the back face.
  - **Length:** the countersunk length includes the head. From the head's seat to the standoff is 5.9 mm, so the 8 mm screw gives about 2.1 mm of thread in the standoff (up to 2.5 mm if the head is smaller and sits deeper). Don't use the 4, 5 or 6 mm M2.5 screws: they won't reach the standoff thread.
- 2 × **M3 × 6 flat head** (kit #12) for the cable saddle. The saddle is 2.8 mm thick with a countersink, so the heads sit flush with its top. They self-tap about 3.2 mm into 2.7 mm pilot holes in the printed bosses (holes 5.3 mm deep). Don't use the M3 × 8: it would nearly bottom out and could split the boss.
- To go back to pan or button heads, run `python flush_mount.py carrier_csk=0 saddle_csk_d=0 saddle_t=2.2`.
- 3 × **#6 (3.5 mm) countersunk screws** with drywall anchors.

## Printing (Centauri Carbon, 0.6 mm nozzle)

- PETG or PLA, 0.3 mm layers, 3 walls, 20 % infill, **no supports**.
- The box prints on its back. The carrier prints with its flat back down. The saddle prints with its tooth up.
- **Test fit first:**
  1. Screw the carrier to the board and check that nothing touches.
  2. Snap the board into the box and check how it looks from the side.
  3. Clamp a scrap of your cable to check the grip.

## Installing on site

1. Screw the box to the wall, with the cable coming down the wall into the top hole. Put the top screw in first, level the box on its slot, then fit the two lower screws.
2. Lay the cable in the channel and screw the saddle down over it.
3. Strip the jacket just below the saddle. Cut the 4 unused conductors short, or double them up on VIN and GND.
4. Leave about **10 cm** of the 4 wires below the clamp. That is enough to hold the screen in front of the box while you plug in.
5. Wire VIN, GND, CAN L and CAN H into the green plug **off the board**, then press the plug onto the board.
6. Route the wires flat against the back plate:
   - from the clamp straight down,
   - through the **wire channel** under the carrier's middle bar (21 mm wide, 2.5 mm high, a groove in the back plate plus a groove in the carrier),
   - then over to the plug, bending into its back face (4.9 mm gap).
7. Fold the spare wire into the open space at the top of the box, around the clamp. The carrier has no top bar, so that space is clear from the back plate to the board, about 12 mm deep.
8. Push the screen straight in until both sides click.
9. To remove it: push a paperclip into one side's release slot and lift that side of the glass slightly, then do the same on the other side. Don't pry under the glass.

## Not verified

- Heights and the glass thickness come from Waveshare's STEP model, which is an older board revision. The Rev 4 terminal position comes from Waveshare's Rev 4 drawing. Collision checks pass, but test-fit before the trip.
- The clamp's saddle and screw heads come within 4.8 mm of the back of the board at the top centre (the flat heads sit flush with the saddle top). On Rev 4 that area is only printed lettering, but check it on the test fit.
- The wires go into the back of the green plug, perpendicular to the board. With no chin, the box's bottom inner wall is 1 mm below the plug's outline from the Rev 4 drawing. Check the plug fits on the test print.
- `cable_d` is set to 5.5 mm (your cable measured 5.3–5.5 mm). The channel is only 0.6 mm wider than the cable, so it can't roll off the tooth. The saddle tooth presses 1.6 mm into a 5.5 mm cable (1.4 mm into 5.3 mm), against two 0.8 mm ridges underneath. Tighten the saddle screws until the saddle seats on its bosses. If it still slips, raise `squeeze` (default 1.6) in steps of 0.3. If the saddle won't seat, lower it.
- If the snap is too tight or too loose, change `lip_in` (default 1.6) in steps of 0.2.
