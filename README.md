# ParkTheBusM3 — Revision 1

Revision 1 is the sole active package for two TheBus RoboCupJunior Soccer Vision robots.

Each robot uses **two custom PCBs**: a 156 mm six-layer main-control with five onboard motor bridges and integrated compute support, and the unchanged four-layer line-ring with 64 floor-facing sensors. The purchased CM5-NANO-B/CM5 and regulators mount on an insulating open frame tray above main-control. Factory hardware provides HDMI, Ethernet, USB and MIPI; its high-speed carrier is retained as a replaceable module.

- [Integrated wiring, power and mounting](Revision-1/Integration-guide.md)
- [Interactive assembly and solder map](Revision-1/Wiring.html)
- [Ordering and fabrication](Revision-1/Order-guide.md)
- [Engineering review and remaining acceptance](Revision-1/Review.md)
- [Assembly and physical tests](Revision-1/Build-and-test.md)
- [Two-robot purchasing workbook](Revision-1/Revision-1-parts.xlsx)
- [All issues and remaining work](Revision-1/Issues.csv)
- [Rules and inspection](Revision-1/Rules-check.md)

All original main pad assignments remain; R19 moves for solder clearance. Independent compute supplies, default-off switch, UART supply isolation, BNO055/3.0 V OTOS ports, radio STATE and a powered external kicker interface are integrated. Main firmware and line source are unchanged from corrected commit 30b5e76. Compass/flow features default off; supplied firmware locks MATCH and firing.

**GO for one instrumented first article; NO-GO for production or autonomous match use.** No board was fabricated, powered, flashed or physically tested. Main exposed-pad vias require filled/capped processing. Rail, inrush, thermal, transient, USB service, sensor, mechanical and field tests remain. The external kicker energy/driver circuit is not included, and factory-port ESD equivalence is unestablished.

`Revision-1/` is the only active release. `reference/` preserves the original 2026 projects. Superseded packages remain in Git history and the dated external local archive. Do not mix earlier Revision-1 main fabrication files with this integration.

## Repeat checks

With Python 3 and a C++17 compiler:

```sh
python3 Revision-1/checks/run-simulation.py
python3 Revision-1/checks/run-extended.py
python3 Revision-1/checks/run-integration.py
```

With KiCad 10:

```sh
python3 Revision-1/checks/run-kicad.py
```

The KiCad checker is read-only. Refill/save and regenerate fabrication files after any native CAD change. Checks are digital evidence; see Review.md for physical gates and the unavailable AddressSanitizer result.
