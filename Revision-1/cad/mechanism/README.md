# Mechanical manufacturing files

Revision 1, 17 December 2026. Read [Mechanism-guide.md](../../Mechanism-guide.md) and the [assembly PDF](../Mechanism-assembly.pdf). Manufacturing quantities/materials are in [mechanical-BOM.csv](../../fabrication/mechanical-BOM.csv); fastener sizes are in the adjacent fastener CSV.

The 28 unprefixed STEP/STL pairs are valid single-solid manufactured parts. Metal parts remain metal even though an STL is supplied. Core and mould use their own manufacturing datum; carrier, shaft, linkage, brackets and spacers use the assembly floor datum unless their guide says otherwise. Recenter for machining/printing without rescaling. Bellcrank DXF is local about its pivot. Millimetres throughout. Screw threads/tapped-hole requirements are specified in the guide; simplified cylindrical STEP surfaces do not replace a thread callout.

`check-*.step` are 100 exported component/fastener/harness envelopes. They are not extra manufactured parts. They include purchased-part envelopes and the new reserved cable lanes. Purchased pulley/solenoid dimensions must match these envelopes before acceptance. No original chassis battery, optical assembly, handle or marker installation is certified by this cassette.

`source/generate.py` and `geometry.py` are editable source for this mechanism. Tested with OCP8.0.1.1 and Shapely2.2.0. Generate only in a separate review copy: it replaces the mechanical STEP/STL/DXF files and assembled studies, relying on the matching native PCB STEP and tray. It does not route or alter a PCB. New output invalidates the old hash index and must undergo independent rechecking and release-manifest refresh before use. Do not treat a successful export as a clearance test.

Read-only checks from the release root:

```sh
python3 checks/run-mechanical.py
python3 checks/run-tension.py
```

The first checks current hashes, all manufactured solids, fixed parts, 51 travel positions and the sampled envelope. The second checks both motor adjustment endpoints at three kick positions. Intended mating pairs are enumerated, not counted as unwanted interference. AABB near-pair gap values are lower bounds; they are not exact clearances. CAD sampling does not prove continuous motion, deformation, strength, temperature or rules compliance. Complete the physical bench record separately for each robot.
