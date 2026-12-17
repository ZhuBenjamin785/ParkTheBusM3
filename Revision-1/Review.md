# Revision 1 — integrated main-control review
17 December 2026

**GO for one instrumented first-article set, subject to the fabrication and assembly process in Order-guide.md. NO-GO for autonomous battery operation or production.** No PCB has been fabricated, powered, flashed or physically tested. The supplied main HEX locks MATCH and keeps firing/charging requests low.

The compute-expansion functions are merged into main-control. There are now two custom PCBs per robot: 156 mm integrated main and the unchanged line-ring. The main retains the front internal cutout, four mounting holes, five motor bridges plus a dedicated sixth kicker bridge, Pololu #3486/#3499 drives, #4841 roller, two Teensy paths, OpenMV N6 interfaces and all 64 ring sensors. U17/U18/U19 are independently supported wired modules above main, including a factory CM5-NANO-B; high-speed CM5 circuitry is not newly routed on our PCB.

## Actuation additions

U25–U34 add a fused-input 9.52 V buck, approximately 0.982 A current-limited solenoid bridge, manual ARM, rail supervisor, non-retriggerable approximately 49.5 ms pulse and 1 s BUSY logic. J48–J51 are input/coil/ARM/probes. MainControl never fires; KickerBench is an isolated fixture image. U9 changes to PWM mode for roller coasting; encoder speed regulation includes sign commissioning, ramp, jam and stale-update faults. No new MCU pin assignment is needed. The first-article mechanical design now clears the modeled drive envelopes; physical fit, return and ball performance remain open.

## Implemented changes

- Integrates dedicated compute 5 V and auxiliary 3.3 V regulation, default-off high-side Q2, gate/input protection, BNO/OTOS buffers, 3.0 V OTOS LDO, radio STATE, independent UART and powered daughterboard interfaces.
- Replaces main-to-companion control, I2C, radio and READY jumpers with copper. The integrated-compute wiring remains; J23 adds pin 5 STATE. GP2 is external READY; GP3/4 are onboard kicker READY/FAULT; GP5/6 remain spare and GP7 is STATE.
- Preserves the original motor/encoder/control tracks and vias except two local IO_RESET tail segments replaced when moving R19 away from the roller-encoder solder row. Relative to the Dec 9 baseline, 694 of 695 numbered pad assignments remain; U9.16 intentionally changes GND to 3.3 V for independent roller coasting. Two redundant U9 PMODE ground segments are removed; all other Dec 9 tracks and every via remain exact. Ground planes are extended/refilled around the larger outline. The line PCB is byte-identical to the corrected pre-integration release.
- Adds Q3/R46/R47 to disable UART outputs with REG_5V off during USB-powered service; R48 adds 1 kΩ output series resistance. U21 follows CM5 H2.2 I/O reference. TI's inputs 2/5 and outputs 6/3 are checked independently.
- Retains local inactive bias on FIRE/permit/charge, independent power domains, manual J41 USB isolation, original heartbeat/referee safety and commissioning lockout.
- Uses a ventilated 2 mm insulating support tray on 25 mm main-to-tray spacers and 4 mm module supports. The simplified electronics envelope reaches about 164.15 mm above the floor after raising the main board for the finished mechanism. Actual module fastening, cooler, port/cable overhang, optics and whole-robot fit remain unqualified.

## Digital verification

Configured KiCad DRC/ERC, opens and schematic parity pass. Independently reconcile actual PCB pads, schematic netlists, connections, BOM/placement coordinates/sides and the workbook. See checks/Verification.txt and the JSON reports for exact counts and retained-route evidence. Main has 180 fitted parts; ring 193. Two robots need 746 fitted placements, excluding wire lands, holes and wired modules.

Main firmware and its HEX are rebuilt for encoder-regulated dribbling and PWM/coast control on the same MCU pins. Separate KickerBench source/HEX provides physically armed single-pulse testing. Line source/HEX remain byte-identical to 45b5403. Six C++ host variants and six UndefinedBehaviorSanitizer variants plus synthetic N6 tests are repeated. Fresh real Teensy toolchain builds cover MainControl, KickerBench and LineNode and reproduce all three supplied HEX files exactly. AddressSanitizer supplied no result because its macOS runtime initialization failed. No hardware flash occurred. See Actuation-guide.md for exact commands, current/timing/voltage corners, coil limitations and staged acceptance.

The projects have no individual DRC exclusions. Ignored classes remain footprint-filter mismatch, via track centering and tuning geometry. Many legacy symbols use passive pins; ERC alone cannot establish component function, power capacity or real operation. Native land geometry, polarity, functional pin contracts and solder access are checked separately. Main retains exactly 30 designated bridge thermal vias requiring filled/planarized/copper-capped fabrication.

## Remaining acceptance and differences

1. Measure rail tolerance/ripple, inrush, both-direction backfeed, Q2/regulator/bridge heat, current chopping and braking transients. TVS ratings are pulse ratings. Use an absorbing source; investigate VM reaching 22 V. PCB temperature is not junction temperature.
2. J41 is a manual service disconnect, initially open. Remove battery and open it before USB-C flashing power. Validate H2.2 wiring, VIN/VUSB isolation, UART disabling/leakage and every mixed-supply/startup/shutdown case. The UART guard does not certify arbitrary peripheral partial-power sequencing.
3. Complete tray fastening using the purchased modules before power. Verify clamp/screw clearances, live Q2 tab insulation, cooler airflow, USB/camera access, cables, full 180 mm inspection cylinder/height, handle, marker and referee mount. CAD envelopes are not physical assembly proof.
4. Calibrate compass mounting/sign/hard-soft-iron behavior and verify field/rejection under motor/roller loads before opt-in fusion. Qualify OTOS carpet/height/bracket/strobe behavior. Optional sensors default off; existing gyro and motion safety remain authoritative. A stuck I2C peripheral can inhibit motion.
5. Verify the selected radio/adapter's STATE pin or leave it disconnected. Packet integrity/freshness remains authoritative. GP2/GP7 test lands are no longer free outputs.
6. The powered J46 restores an external driver's supply/control interface. An onboard low-voltage driver is now included; the legacy external-driver ports remain independent and require their own energy qualification. MainControl never fires. The retriggerable main one-shot is not an independent energy safeguard.
7. The factory CM5 carrier substitutes port functions, including mini HDMI. Its USB-C schematic does not reproduce original D101, and HDMI/Ethernet dedicated ESD-array equivalence is unestablished. Qualify exposed ports; no IEC immunity or full legacy electrical/software equivalence is claimed.
8. Optional front-camera strategy fusion, field localization, installed boundary recovery and endurance remain development/field tests. Purchasing totals cover priced rows only; obtain quotes, capped-via process acceptance and assembler polarity previews.

Original 2026 references are preserved. Legacy-inventory.html retains all 324 original schematic-reference records and original pin fields. Integration-guide.md is the current wiring/service authority; Issues.csv is the consolidated issue list. Do not mix pre-integration main Gerbers, positions or guides with this package.

## Retained main and line design findings


The following reviewed hardware changes remain in the integrated main and unchanged ring and still need the stated physical acceptance.

| Issue | Implemented change | Evidence or limit |
|---|---|---|
| Power polarity/transients | Retains external #5386 protection, five fused VM pairs and SMBJ13A clamps; upgrades cans to 100 uF/35 V | Exact 6.3 mm diameter, 2.5 mm pitch Rubycon 35ZLJ100M6.3X11 specified. Scope braking; clamps have pulse ratings. |
| Brush interference | Specifies 100 nF/50 V at each motor terminal pair, short twisted motor leads | Restores legacy suppression at the noise source. Scope EMI and check sensor data under load. |
| Bridge heating | Five TMP1075DR sensors, individual bypasses, shared active-low ALERT and software interlock | 65/70 C PCB thresholds, stale/missing sensor shutdown. Not junction sensing. Nominal current chopping remains 0.982 A wheels, 2.020 A roller. Torque/continuous duty unqualified. |
| Missing actuators | MCP23008, two spare GPIO (GP2/3/4/7 reserved), legacy J35 interface plus new J48–J51 onboard power stage | MainControl keeps requests low; separate bench image tests onboard driver. Actual pulse, force, temperature and STOP behavior require physical tests. |
| Fan control | J38 four-wire 5 V fan, open collector PWM and tach | Pin13 now drives 25 kHz PWM; pin36 tach. Main tach assignment retained; main GPIO7 restores radio STATE. Fan <=100 mA. |
| Sensor expansion | J37 I2C, populated 4.7k pull-ups, J36 GPIO | Main I2C 100 kHz, external 3.3 V budget 100 mA total. Larger arrays need independent peripheral supply. |
| Front vision | Ring UART4 forwards checked N6 observations in protocol v5 | Both Teensy firmwares updated. Front template and diagnostics provided; autonomous fusion still software work. |
| Bridge wake | All PWM zero for 3 ms after wake, then fault check | Tests cover delayed nFAULT and STOP during wake. Power all five VM branches, only tested motor connected. |
| Package/solderability | Actual pin maps, bottom orientations, courtyards, wire clearances and via holes checked | Moved a ground via out of U14's SOIC lead pad. Only 30 designated bridge thermal vias remain in lands. Two-sided assembly and exact MPNs required. |
| Installed geometry | Main M3 holes 3.2 mm, ring screw-head envelope added, main USB orientation corrected | Ring heads <=5.5 mm diameter and <=1.3 mm height. Cans modeled with 13 mm allowance. Full chassis unverified. |


Host coverage retains all 544 single-bit line-frame corruptions, camera CRC/sequence/staleness, ADC/calibration, stale inputs, driver wake/STOP, heartbeat service, jog timing/cooldown, current trips, MATCH lockout, thermal identity/threshold resets and expander faults. The optional-navigation variant adds BNO quality/failure/fusion and OTOS calibration/scale/status/staleness checks. These use ideal I/O; physical EMI and timing remain untested.

Optional front-camera strategy fusion and multi-sensor field localization remain development work. LiDAR/ToF behavior, optical alignment and duplicate I2C addressing require installed qualification. The 174.0 mm drive study, nominal 1.50/2.14 mm local gaps and 38.1 mm wheel drawing do not prove whole-robot clearance. Gauge the assembled chassis, wires, handles, marker, camera/mirror, roller and referee hardware.

Mechanical update, 17 December: the rejected solenoid placement is replaced by an elevated transverse mount, 5 mm bellcrank/guide mechanism, bearing-supported 32 x20 compliant roller and controlled belt/shaft/guard parts. See Mechanism-guide.md, the exported-part travel and tension checks, and the mechanical BOM. Full modeled envelope includes standard bolt/nut envelopes and new coil/motor cable lanes. These checks do not establish strength, incoming-part tolerance, optics/battery/handle placement or physical operation. GO for controlled first-article fabrication after drawing/DFM acceptance; NO-GO for production/autonomous match use until both bench records pass.

Current mechanical authority: [Mechanism-guide.md](Mechanism-guide.md). Stack: ring48 / carrier2 / upper42 mm; main underside Z96.55 mm; tray underside Z123.15 mm. All physical acceptance remains unperformed.

Kicker margin: the calculated9.104V buck minimum excludes bridge and harness drops. The selected actuator is not guaranteed >=9V at its terminals across all corners. Measure differential coil voltage and loaded force/return; rail/TVS or actuator changes may be necessary before production. This is an explicit first-article acceptance limit, not a claimed fully qualified kicker.
