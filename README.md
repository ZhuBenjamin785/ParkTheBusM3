# ParkTheBusM3 — Revision 1

Revision 1 is the only current PCB release for the two TheBus RoboCupJunior Soccer Vision robots.

- [Download the release package](https://github.com/ZhuBenjamin785/ParkTheBusM3/releases/latest)
- [Fabrication and ordering instructions](Revision-1/Order-guide.md)
- [Engineering review and remaining issues](Revision-1/Review.md)
- [Assembly and bench testing](Revision-1/Build-and-test.md)
- [Two-robot purchasing workbook](Revision-1/Revision-1-parts.xlsx)
- [Hardware interfaces and limits](Revision-1/Hardware-capabilities.csv)

The main PCB has six copper layers, five onboard bridges, five temperature sensors, fan control and expansion interfaces. The four-layer line PCB has 64 floor-facing sensors. Native KiCad projects, custom footprints, schematic PDFs, STEP studies, fabrication archives, BOMs, placement files, firmware and check evidence are together in `Revision-1/`.

This release is for an instrumented first article. No PCB has been physically tested. The supplied main firmware locks MATCH. Follow the specified filled/capped thermal-via process and complete the bench record before autonomous operation. Compass fusion and some optional sensor algorithms remain unfinished. Kicker power circuitry and a CM5 carrier are separate hardware; the supplied pads do not power a kicker.

## Repository layout

- `Revision-1/`: sole current release; start with its ordering guide.
- `reference/`: preserved 2026 designs used for the legacy audit. These are historical references, not current order files.

Superseded development releases are retained in Git history and a dated local archive outside this repository. Revision 1 consolidates the reviewed prototype formerly called Revision I; the rename does not change hardware connectivity or firmware behavior.

## Repeat checks

With Python 3 and a C++17 compiler:

```sh
python3 Revision-1/checks/run-simulation.py
python3 Revision-1/checks/run-extended.py
```

With KiCad 10 installed:

```sh
python3 Revision-1/checks/run-kicad.py
```

Checks are digital evidence only. See the review for exclusions, physical acceptance gates and the unavailable AddressSanitizer result.
