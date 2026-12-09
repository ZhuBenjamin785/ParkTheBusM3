# Revision 1 engineering review
8 December 2026

**GO for one first-article PCB set, using the fabrication process in Order-guide.md. NO-GO for autonomous battery operation or production release.** The supplied firmware enforces commissioning mode. No PCB was fabricated, flashed or physically tested. The five bridge footprints require filled, planarized, copper-capped thermal vias; obtain supplier acceptance of that process.

Revision 1 consolidates the reviewed prototype while retaining two Teensys, five onboard bridges, Pololu #3486 drives with #3499 encoders, #4841 roller, OpenMV N6 and 64 floor sensors. Originals and earlier deliveries were preserved. Direct wire connections need independent module supports and strain relief.

## Hardware fixes and capacity

| Issue | Implemented change | Evidence or limit |
|---|---|---|
| Power polarity/transients | Retains external #5386 protection, five fused VM pairs and SMBJ13A clamps; upgrades cans to 100 uF/35 V | Exact 6.3 mm diameter, 2.5 mm pitch Rubycon 35ZLJ100M6.3X11 specified. Scope braking; clamps have pulse ratings. |
| Brush interference | Specifies 100 nF/50 V at each motor terminal pair, short twisted motor leads | Restores legacy suppression at the noise source. Scope EMI and check sensor data under load. |
| Bridge heating | Five TMP1075DR sensors, individual bypasses, shared active-low ALERT and software interlock | 65/70 C PCB thresholds, stale/missing sensor shutdown. Not junction sensing. Nominal current chopping remains 0.971 A wheels, 1.998 A roller. Torque/continuous duty unqualified. |
| Missing actuators | MCP23008, six spare GPIO, J35 pulse/permit/charge interface, hardware one-shot cleared by drive permission | External kicker power/energy/discharge board required. Supplied firmware keeps requests low. Pulse width and permit-edge behavior must be measured. |
| Fan control | J38 four-wire 5 V fan, open collector PWM and tach | Pin13 now drives 25 kHz PWM; pin36 tach. Radio STATE hole removed. Fan <=100 mA. |
| Sensor expansion | J37 I2C, populated 4.7k pull-ups, J36 GPIO | Main I2C 100 kHz, external 3.3 V budget 100 mA total. Larger arrays need independent peripheral supply. |
| Front vision | Ring UART4 forwards checked N6 observations in protocol v5 | Both Teensy firmwares updated. Front template and diagnostics provided; autonomous fusion still software work. |
| Bridge wake | All PWM zero for 3 ms after wake, then fault check | Tests cover delayed nFAULT and STOP during wake. Power all five VM branches, only tested motor connected. |
| Package/solderability | Actual pin maps, bottom orientations, courtyards, wire clearances and via holes checked | Moved a ground via out of U14's SOIC lead pad. Only 30 designated bridge thermal vias remain in lands. Two-sided assembly and exact MPNs required. |
| Installed geometry | Main M3 holes 3.2 mm, ring screw-head envelope added, main USB orientation corrected | Ring heads <=5.5 mm diameter and <=1.3 mm height. Cans modeled with 13 mm allowance. Full chassis unverified. |

Hardware paths support mirror/front cameras, radio, IMU, line ring, scanning LiDAR, SPI flow, I2C expansion and fan together. External compute can use its USB host connected to the Teensy USB device, with its own power/mount. CM5 CSI/HDMI/Ethernet/USB-host circuitry is not integrated. Expansion paths do not imply legacy pin compatibility.

## Digital checks

- KiCad 10.0.6: zero configured DRC/ERC violations, opens and schematic parity issues on both boards after refill. Courtyard and component/pad type checks enabled. Ignored classes: via track centering, tuning-profile geometry and footprint-filter mismatch. Many existing module symbols use passive pins, limiting ERC electrical coverage.
- Independently reconciled 1,189 numbered pad identifiers against fresh schematic netlists and connections.csv. Checked Teensy assignments, five bridges, charge pumps, encoder translation, all 64 ADC/strobe mappings, new IC addresses/pins, positions and sides.
- 87 main and 193 line fitted parts per robot, excluding wire pads and mounts. Two robots: 560 placements including 128 QRE1113GR packages. Workbook, BOM and placement files reconcile.
- Both Teensy targets compile with platform 5.0.0/framework 1.59; supplied HEX bytes match build products. Shared protocol v5 uses 68-byte line frames. No board was flashed.
- Portable host tests pass for ring, commissioning main and explicitly enabled autonomous main. Coverage includes all 544 single-bit frame corruptions, camera CRC/sequence/staleness, ADC/calibration, stale inputs, driver wake, STOP, heartbeat service, jog timing/cooldown, current trips, MATCH lockout, thermal identity/threshold resets and expander faults. Synthetic N6 objects test initialization and image selection.
- UndefinedBehaviorSanitizer passes three C++ variants. AddressSanitizer failed during macOS runtime initialization before any test and provides no result.
- Numerical divider/current/wheel checks pass. Correct layers and separate PTH/NPTH drill files verified in archives. Schematic PDFs, STEP studies, wiring and workbook regenerated; formulas, native links and rendered views inspected.

Evidence is in checks/Verification.txt, pin-audit.txt, pad-screen.txt, Expansion-checks.txt, Extended-checks.txt and KiCad JSON files. Run python3 checks/run-simulation.py and python3 checks/run-extended.py with a C++17 compiler. checks/run-kicad.py repeats read-only CAD checks with KiCad 10. Ideal I/O cannot reproduce physical EMI, timing, solder quality or thermal behavior.

## Remaining issues and acceptance gates

| Priority | Open issue | Closure |
|---|---|---|
| Critical before motion | Power, braking, current and temperature unmeasured | Absorbing supply, scope all VM branches, enable/heartbeat, STOP and fuses. Investigate VM reaching 22 V. Qualify sustained load and ambient margin. |
| Critical before kicker | No external power/energy circuit supplied | Separate driver with discharge/arming protections. Measure J35 with dummy loads and all permit transitions. Never connect coil/charger power to these logic pads. |
| Critical before match | Supplied HEX locks MATCH | Complete Bench-record.txt, then review deliberate THEBUS_VALIDATED_DRIVE rebuild. No runtime unlock. Simulation is not field acceptance. |
| Major | Compass fusion absent | J15 accesses MinIMU gyro/accelerometer/magnetometer. Code uses relative gyro yaw; BNO055 diagnostic only. Installed hard/soft-iron, tilt and motor-interference handling required for absolute heading. |
| Major | Optional flow/range/front-camera strategy incomplete | Ports supplied. Device drivers, mounting calibration, localization/fusion still required. Duplicate I2C addresses need mux or shutdown/address control. |
| Major | Full mechanical/rules fit unproven | Camera/mirror, intake, roller, battery, enclosure, handle, marker and referee unit must fit. Nominal drive 174.0 mm; local gaps 1.50/2.14 mm. Wheel drawing 38.1 mm; gauge actual assembly. |
| Major | Camera/line behavior unmeasured | Calibrate 64 sectors, strobes, camera mask/thresholds, beam, motor signs and loaded encoder distance. Prove stopping distance and field recovery. |
| Procurement | Quotes and availability incomplete | Subtotal covers priced rows only. Confirm exact MPNs, capped-via process and assembler pin-1/polarity preview. No purchase made. |

## Rules and comparison scope

The official Soccer page currently links the December 2, 2026 2027 draft. Vision succeeds Open. Confirm final/local event rules. Complete-robot dimensions, capture, handle, marker, indicators, communication and referee provisions need installed inspection; see Reference-comparison.md. Competitor features are optional engineering choices, not automatic requirements or proof of performance. Open-league-comparison.md compares three public team implementations.

## Primary references

- [DRV8874](https://www.ti.com/lit/ds/symlink/drv8874.pdf), [TMP1075](https://www.ti.com/lit/ds/symlink/tmp1075.pdf), [SN74LVC1G123](https://www.ti.com/lit/ds/symlink/sn74lvc1g123.pdf).
- [MCP23008](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP23008-and-MCP23008-Data-Sheet-DS20001919.pdf), [BC817](https://assets.nexperia.com/documents/data-sheet/BC817_SER.pdf), [TI reference BOM for exact Rubycon can](https://www.ti.com/lit/ug/slvuca6/slvuca6.pdf).
- [Reverse protector #5386](https://www.pololu.com/product/5386), [Noctua fan](https://www.noctua.at/en/products/nf-a4x10-5v-pwm), [PJRC Teensy](https://www.pjrc.com/store/teensy41.html), [NBK screw drawing](https://www.nbk1560.com/images/en/product/lowsmallheadscrew/SSH-SD/SSH-SD_1.pdf).
- [Official Soccer page](https://junior.robocup.org/soccer/) and [2027 draft](https://robocup-junior.github.io/soccer-rules/2027-soccer-draft-rules/rules.html), checked December 8, 2026.

Motor suppression follows [Pololu motor-noise guidance](https://www.pololu.com/docs/0j15/all); [KEMET part specification](https://search.kemet.com/component-documentation/download/specsheet/C315C104K5R5TA).
