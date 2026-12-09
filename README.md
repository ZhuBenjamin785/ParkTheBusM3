# ParkTheBusM3 — Revision 1

Revision 1 is the sole current PCB package for two TheBus RoboCupJunior Soccer Vision robots.

- [Browse the complete package](Revision-1/)
- [Ordering and fabrication](Revision-1/Order-guide.md)
- [Engineering review and remaining acceptance work](Revision-1/Review.md)
- [Companion wiring and calibration](Revision-1/Companion-guide.md)
- [Interactive companion assembly map](Revision-1/Companion-wiring.html)
- [Main and line assembly/testing](Revision-1/Build-and-test.md)
- [Two-robot purchasing workbook](Revision-1/Revision-1-parts.xlsx)
- [Consolidated issue list](Revision-1/Issues.csv)
- [Rules and inspection check](Revision-1/Rules-check.md)

Each robot uses three PCBs: six-layer main-control with five onboard bridges; four-layer line-ring with 64 floor-facing sensors; and six-layer compute-expansion. The companion mounts a purchased CM5-NANO-B carrier and restores compute ports/controls, independent regulators and switch, radio STATE, auxiliary UART, BNO055/OTOS connections and a powered kicker-daughterboard interface. CM5 high-speed circuitry belongs to the factory carrier. The main and ring PCB files remain unchanged from the prior Revision 1.

Optional BNO055 calibration/quality checks and gyro correction, plus OTOS acquisition/calibration/scaling, are implemented and disabled at boot. The original motor, encoder, camera and line paths remain. Native KiCad projects, footprints, firmware, schematic PDFs, CAD studies, fabrication archives, assembly files and checks are in the package.

This is an **instrumented first-article fabrication package**. No PCB was fabricated, powered, flashed or physically tested. Supplied main firmware locks MATCH and kicker firing. Main exposed-pad vias require filled/capped processing. Complete the rail/thermal/transient, service-isolation, sensor, mechanical and field acceptance records before autonomous use. The external kicker driver/energy circuit is not included. The review documents factory-carrier substitutions and ESD limits.

`Revision-1/` is the only active release. `reference/` preserves the original 2026 projects. Superseded development releases remain in Git history and the dated external local archive.

## Repeat checks

With Python 3 and a C++17 compiler:

```sh
python3 Revision-1/checks/run-simulation.py
python3 Revision-1/checks/run-extended.py
python3 Revision-1/checks/run-companion.py
```

With KiCad 10 installed:

```sh
python3 Revision-1/checks/run-kicad.py
```

The KiCad checker is read-only. Refill/save zones and regenerate all derived fabrication files after any native CAD edit. Checks are digital evidence; see the review for physical acceptance gates and the unavailable AddressSanitizer result.
