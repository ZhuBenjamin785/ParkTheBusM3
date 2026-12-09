# Revision 1 — three-board engineering review
9 December 2026

The approved companion architecture restores the missing functional interfaces while retaining the main and line PCB files unchanged. Each robot now has main-control, line-ring and compute-expansion PCBs. The companion uses a factory CM5-NANO-B carrier; its high-speed circuitry is not a new custom CM5 layout.

**Release scope: instrumented first-article PCB fabrication, subject to Order-guide.md and Companion-guide.md. Autonomous/production release remains NO-GO.** No PCB was fabricated, powered, flashed or physically tested. The supplied HEX still locks MATCH and holds kicker/charger outputs low.

## Added hardware

- CM5 carrier installation with CSI/DSI, Ethernet, mini HDMI, USB host/service, boot/power controls, EEPROM-protection provision, status LEDs and fan interface.
- Dedicated compute 5 V regulator and separate auxiliary 3.3 V regulator, physically supported with direct solder links.
- Default-off P-channel high-side compute/auxiliary switch, gate clamp, input TVS and local bulk storage. Whole-robot master and referee interlocks retained.
- Powered three-wire kicker-daughterboard interface, separate fused supply, guarded FIRE/permit, charge output and series-protected ready input. No high-voltage energy or solenoid driver is supplied.
- Radio STATE restored to the main MCP GPIO7; CM5 auxiliary UART independent of the ring front camera.
- Powered BNO055 and OTOS connections behind separate I2C buffers, including a dedicated 3.0 V OTOS LDO with power-off isolation. UART buffer follows CM5 GPIO_VREF rather than the carrier's always-on header rail.

## Firmware

The original gyro, encoders, five motor channels, OpenMV camera paths, line protocol and safety gates remain. Optional sensors are disabled at boot. BNO055 NDOF acquisition, calibration/status/field checks, and opt-in slow gyro correction are implemented. OTOS acquisition, calibration, zeroing and scale commands are implemented. Invalid/stale sensor data is rejected. OTOS pose is exposed for diagnostics/localization; it does not replace wheel feedback or line safety. CM5 monitor.py sends read-only diagnostics and captures its independent AUX UART.

## Verification

All three boards pass configured KiCad DRC/ERC and schematic parity after zone refill. The main and line PCB files are byte-identical to the prior Revision 1. All assigned companion pins are checked against schematic netlist, actual PCB pads and connection table. Four C++ test variants (ring, commissioning main, retained autonomous main and optional navigation) pass host simulation and UndefinedBehaviorSanitizer. Both Teensy HEX files match final build outputs. OpenMV synthetic initialization/image-selection/CRC tests pass. AddressSanitizer remains unavailable because of macOS runtime initialization failure; it supplies no result.

The companion has 37 PCB-fitted components plus three independently wired module assemblies. Main/ring remain 87/193. Two robots require 634 PCB component placements, plus the two sets of wired modules. Direct wire pads and mounting hardware are excluded. The modules are purchased separately and must not be treated as pick-and-place IC packages. The workbook and separate module-installation BOM distinguish them.

All manufacturing archives, positions, BOMs, wiring, schematic PDFs and CAD are regenerated or byte-preserved as appropriate. See checks/Verification.txt and the individual JSON/text reports. Configured exclusions are documented; many original module symbols are passive, so ERC cannot establish voltage/current or real operation.

## Acceptance gates and known differences

1. Measure every rail, input inrush, reverse flow, repeated starts, branch transients, temperature, GPIO power-off isolation and every stop condition. TVS ratings are pulse ratings. No source/thermal/EMI test has occurred.
2. J3 must be open for USB-C programming power. GPIO_VREF must come from carrier H2.2 with the default 3.3 V selection. Never substitute its separately regulated GPIO40 pins 1/17. Follow all VIN/VUSB isolation instructions.
3. The companion's simplified installed envelope reaches about 140 mm above the floor and clears the old electronic/drive study. Actual cooler, module supports, cables, camera/mirror, intake, handle and marker remain unqualified. BNO/OTOS mounting and optical path are not included in that clearance claim.
4. Compass calibration, sign and motor-interference rejection require installed tests before enabling fusion. OTOS needs surface/height/strobe qualification and a suitable bracket; a working RoboCup-carpet result is not claimed. Sensor calibration/fusion defaults off at boot.
5. The factory carrier replaces original CM5 circuitry by function, not by identical parts. Mini HDMI replaces the full-size socket; use a matching cable. Its USB-A high-speed port has the manufacturer's ESD network; its USB-C service schematic does not reproduce the original separate D101 array. Equivalence to the reference HDMI PUSB arrays and Ethernet TPD arrays is also not established by this factory substitution. Qualify each exposed port; no IEC port-immunity equivalence is claimed. Use controlled service handling during first-article work. Do not attach long unqualified differential-pair jumpers to add protection.
6. The powered kicker connector restores the reference's supply/control interface, not a complete kicker energy board. External current/energy limits, arming and discharge remain required. The supplied firmware does not fire. The main one-shot is retriggerable and is not an independent energy safeguard.
7. Some factory controls are on the CM5 carrier: boot/power keys, H5 PMIC pads and optional R16 EEPROM strap. Confirm the purchased carrier revision. The dedicated AUX UART is Linux-owned; its availability requires the CM5 to boot, while the original main/line control does not.
8. Purchasing prices cover priced rows only. Obtain current quotes, correct factory modules and fabricator confirmation of the main board's filled/capped thermal vias. No order has been placed.

Original 2026 references remain intact. Legacy-inventory.html accounts for all 324 schematic references with original pins and current dispositions. Companion-guide.md contains manufacturer links and exact wiring. Full electrical/firmware/physical equivalence to the 2026 robot is not claimed.

Issues.csv provides the consolidated fixed/open/substituted issue list. Companion-wiring.html provides the native-coordinate solder and assembly map.

## Retained main and line design findings

The following reviewed hardware changes remain in the unchanged main/ring PCBs and still need the stated physical acceptance.

| Issue | Implemented change | Evidence or limit |
|---|---|---|
| Power polarity/transients | Retains external #5386 protection, five fused VM pairs and SMBJ13A clamps; upgrades cans to 100 uF/35 V | Exact 6.3 mm diameter, 2.5 mm pitch Rubycon 35ZLJ100M6.3X11 specified. Scope braking; clamps have pulse ratings. |
| Brush interference | Specifies 100 nF/50 V at each motor terminal pair, short twisted motor leads | Restores legacy suppression at the noise source. Scope EMI and check sensor data under load. |
| Bridge heating | Five TMP1075DR sensors, individual bypasses, shared active-low ALERT and software interlock | 65/70 C PCB thresholds, stale/missing sensor shutdown. Not junction sensing. Nominal current chopping remains 0.971 A wheels, 1.998 A roller. Torque/continuous duty unqualified. |
| Missing actuators | MCP23008, six spare GPIO, J35 pulse/permit/charge interface, hardware one-shot cleared by drive permission | External kicker power/energy/discharge board required. Supplied firmware keeps requests low. Pulse width and permit-edge behavior must be measured. |
| Fan control | J38 four-wire 5 V fan, open collector PWM and tach | Pin13 now drives 25 kHz PWM; pin36 tach. Main tach assignment retained; companion GPIO7 restores radio STATE. Fan <=100 mA. |
| Sensor expansion | J37 I2C, populated 4.7k pull-ups, J36 GPIO | Main I2C 100 kHz, external 3.3 V budget 100 mA total. Larger arrays need independent peripheral supply. |
| Front vision | Ring UART4 forwards checked N6 observations in protocol v5 | Both Teensy firmwares updated. Front template and diagnostics provided; autonomous fusion still software work. |
| Bridge wake | All PWM zero for 3 ms after wake, then fault check | Tests cover delayed nFAULT and STOP during wake. Power all five VM branches, only tested motor connected. |
| Package/solderability | Actual pin maps, bottom orientations, courtyards, wire clearances and via holes checked | Moved a ground via out of U14's SOIC lead pad. Only 30 designated bridge thermal vias remain in lands. Two-sided assembly and exact MPNs required. |
| Installed geometry | Main M3 holes 3.2 mm, ring screw-head envelope added, main USB orientation corrected | Ring heads <=5.5 mm diameter and <=1.3 mm height. Cans modeled with 13 mm allowance. Full chassis unverified. |


Host coverage retains all 544 single-bit line-frame corruptions, camera CRC/sequence/staleness, ADC/calibration, stale inputs, driver wake/STOP, heartbeat service, jog timing/cooldown, current trips, MATCH lockout, thermal identity/threshold resets and expander faults. The optional-navigation variant adds BNO quality/failure/fusion and OTOS calibration/scale/status/staleness checks. These use ideal I/O; physical EMI and timing remain untested.

Optional front-camera strategy fusion and multi-sensor field localization remain development work. LiDAR/ToF behavior, optical alignment and duplicate I2C addressing require installed qualification. The 174.0 mm drive study, nominal 1.50/2.14 mm local gaps and 38.1 mm wheel drawing do not prove whole-robot clearance. Gauge the assembled chassis, wires, handles, marker, camera/mirror, roller and referee hardware.

## Final pinout correction

The final manufacturer/independent-symbol check found and corrected the companion U5 dual-buffer channel assignment. TI specifies inputs 2/5 and outputs 6/3, respectively. The corrected copper routes peripheral TX to CM5 RX and CM5 TX to peripheral RX without output contention. Earlier net-consistency checks alone did not establish this component function. Native schematic pin labels now show IC functions. checks/UART-pin-crosscheck.txt records the independent evidence. Commit fb588b6 is superseded and must not be fabricated; use the final package containing this correction.

Companion R14/R15/R16 provide local inactive bias for FIRE request, permit and charge if the main control harness disconnects. Disconnection and mixed-supply dummy-load tests are explicit physical acceptance cases.
