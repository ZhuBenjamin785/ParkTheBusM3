# ParkTheBusM3 — Revision 1

Revision 1 is the sole active package for two TheBus RoboCupJunior Soccer Vision robots.

Each robot uses **two custom PCBs**: a 156 mm six-layer integrated main with five motor bridges plus a dedicated low-voltage kicker bridge, and an unchanged four-layer ring with 64 floor-facing sensors. The factory CM5-NANO-B/CM5 and regulators mount above main. Main has 180 fitted parts, ring 193; two robots require 746 fitted placements, excluding wired modules and wire lands.

- [Finished mechanism CAD, manufacture and assembly](Revision-1/Mechanism-guide.md)
- [Kicker and dribbler design, wiring and tests](Revision-1/Actuation-guide.md)
- [Compute wiring and mounting](Revision-1/Integration-guide.md)
- [Interactive solder map](Revision-1/Wiring.html)
- [PCB ordering and assembly](Revision-1/Order-guide.md)
- [Independent review and remaining acceptance](Revision-1/Review.md)
- [Build tests](Revision-1/Build-and-test.md) and [blank bench record](Revision-1/Bench-record.txt)
- [Two-robot purchasing workbook](Revision-1/Revision-1-parts.xlsx)
- [All issues](Revision-1/Issues.csv) and [rules inspection](Revision-1/Rules-check.md)

The existing Pololu #4841 roller gains encoder speed regulation, ramp/jam checks and independent coasting. U9 changes to PWM mode on the same MCU pins, so matching new firmware is mandatory. Onboard J48–J51 add separately fused kicker input, solenoid output, physical ARM and probes. The nominal 9.52 V circuit includes current limiting, rail supervision and non-retriggerable pulse/BUSY logic. Adafruit #413 now mounts transversely above the drive envelopes, driving a guided5 mm plate through a bellcrank. A32 x20 compliant roller, keyed shaft, adjustable belt drive, guard and moulds have matching manufacturing files. Physical fit and ball performance remain untested.

**GO for an instrumented PCB first article after assembler DFM review; NO-GO for finished-robot production or autonomous match use.** No board has been fabricated, powered, flashed or physically tested. MainControl.hex locks MATCH and never fires. KickerBench.hex is separate fixture firmware, with all five motor A/B pairs disconnected, for one physically armed pulse. Ball retention, kicking performance, thermal/fault waveforms, first-article tolerance/strength and full rules inspection remain open. See Review.md and Actuation-guide.md for limits.

`Revision-1/` is the only active release. `reference/` preserves original 2026 projects. Superseded files remain in Git history and a dated external local archive. Use the complete matching package and SHA256SUMS; do not mix old main PCBs or firmware. No purchases or release-asset uploads have been made.

With Python 3 and a C++17 compiler:

```sh
python3 Revision-1/checks/run-simulation.py
python3 Revision-1/checks/run-extended.py
python3 Revision-1/checks/run-integration.py
python3 Revision-1/checks/run-actuation.py
```

With KiCad 10:

```sh
python3 Revision-1/checks/run-kicad.py
```

The KiCad checker is read-only. Refill/save and regenerate fabrication files after native CAD edits. Digital checks do not establish physical operation or competition approval.

Mechanical checks: `python3 Revision-1/checks/run-mechanical.py` and `run-tension.py` require OCP (cadquery-ocp) and Shapely. See checks/Release-checks.txt for the actual evidence and limits.
