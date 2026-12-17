# Revision 1 • prototype PCB order package
17 December 2026

**Release scope is first-article PCB fabrication.** The integrated main and line boards have completed the digital layout and manufacturing-file checks described in checks/Verification.txt. Use this revision's files together. These files have not been validated on fabricated hardware. Production quantities and autonomous battery operation require the physical acceptance record.

## Files to submit

- Main board uses fabrication/main-control-Gerbers.zip.
- Line board uses fabrication/line-ring-Gerbers.zip.
- For assembly, add the matching BOM.csv, placement.csv, schematic PDF from cad/, and the assembly notes below.
- BOM.csv quantities are per board. Revision-1-parts.xlsx has two-robot purchasing and assembly totals. There are 180 fitted parts on each integrated main and 193 on each line. Direct solder pads, modules wired above the PCBs and mounting hardware are excluded from fitted-part counts.
- The two custom boards together make one robot's PCB set. A prototype build can validate one set before committing to both complete robots. No order has been placed.

## Fabrication specification

| Item | Main | Line |
|---|---|---|
| Layers | 6 | 4 |
| Copper order | F, GND In1, signal In2, signal In3, GND In4, B | F, GND In1, GND In2, B |
| Finished thickness | 1.6 mm FR-4 | 1.6 mm FR-4 |
| Outer copper | 35 micrometres finished | 35 micrometres finished |
| Inner copper | At least 18 micrometres | At least 18 micrometres |
| Finish | ENIG | ENIG |
| Mask/legend | Green LPI, white legend both sides | Green LPI, white legend both sides |
| Routing | Exact supplied outline and internal cutouts | Exact supplied outline and internal cutouts |
| Drill data | Separate PTH and NPTH Excellon files | Separate PTH and NPTH Excellon files |
| Exposed-pad vias | 30 thermal vias under U5–U9 require filled, planarized and copper-capped processing | No via-in-pad optical lands |
| Main mounts | Four 3.2 mm NPTH holes | Existing 3.2/3.5 mm mounts as drawn |

The main thermal vias need resin-filled and copper-capped processing such as IPC-4761 Type VII, suitable for exposed-pad stencil assembly. Do not substitute open holes under the driver thermal pads. The supplier must confirm that process on the order. Other vias retain the mask and copper shown in the Gerbers. Do not silently alter copper, thermal connections, optical locations or drill sizes. Resolve any proposed DFM change against the source first.

Both projects retain a 0.15 mm global floor with their assigned net-class clearances; new signal routes are 0.20 mm. Review the supplied layer and drill previews before confirming the order. The assembly BOM and placement files are board-specific. Exported placement X/Y and rotations use KiCad's coordinate convention. Ask the assembler to show a pin-1 and polarity preview before production.

## Assembly notes

- Main and ring use two-sided assembly. New compute support parts are assembled on top. Main U2/U3, U10–U15, D1–D5 and several bypass parts are on the bottom. Line Q1–Q64 face the floor. Use the placement file, not this abbreviated list, for all sides.
- U5–U9 and U26 use the DRV8874PWPR PWP-16 exposed-pad package. Solder pad 17 to ground. U5–U9 have four paste windows and six filled/capped thermal vias each. U26 uses the same package lands with solid bottom ground return and outside-pad vias; it introduces no additional via-in-pad holes. Confirm exposed-pad solder quality and capped-via processing.
- C13/C17/C21/C25/C29 are Rubycon 35ZLJ100M6.3X11, 100 uF, 35 V, nominal 6.3 mm diameter, 11 mm body, 2.5 mm lead pitch. Pad 1 is positive. Placement origin is the positive lead. Hand-fit these cans with polarity inspection. Do not substitute the 8 mm, 3.5 mm-pitch part considered during development.
- D1–D5 are unidirectional SMBJ13A. The cathode stripe faces pad 1, local VM. A bidirectional CA part changes the reverse-polarity behavior and is not the listed part.
- U10–U14 are TMP1075DR SOIC-8. U15 is MCP23008-E/SO wide SOIC-18. Do not substitute pin-incompatible SSOP/QFN variants. U16 is SN74LVC1G123DCTR SSOP-8.
- Q1 on the main is BC817-40,215, with pin 1 base, 2 emitter, 3 collector. Q1 on the line is a different optical component. References are board-local.
- Custom vertical 0603 capacitor courtyards use a 0.10 mm high-density allowance. Other component courtyards and wire lands were checked separately. The bodies and copper lands remain at their full dimensions.
- Every J footprint is a direct solder connection. Do not buy or fit headers/sockets for those rows. Modules require independent insulating supports and insulated wire links.
- Keep flux, coating and solder away from the QRE optical windows. Confirm bottom-side pin 1 and sensor orientation in the assembler preview.
- Ring mounting screw heads must be at most 5.5 mm across and 1.3 mm high underneath, without a washer. An NBK SSH-M3-SD type is an example, with length chosen for the actual support. Standard 3 mm-high socket heads would lose floor clearance. Main hole size was increased to 3.2 mm.
- The STEP studies include simplified module envelopes, screw-head allowances and a conservative 13 mm capacitor-height allowance. Their USB orientation and ring controller position have been corrected. Full camera, mirror, intake, battery and enclosure geometry still needs chassis validation.

## Mandatory external hardware

Use the external Pololu #5386 reverse-voltage protector and fuses shown in Protection.html. All positive branches must come from its protected output. The five onboard bridges retain independent fused VM feed/return pairs. Cameras use separate regulated 5 V harness branches. Do not feed a camera through the thin ring supply trace or either UART signal row.

The main GPIO, fan and kicker interfaces are low-voltage control connections. J35 cannot power a solenoid, charger or energy-storage capacitor. The new onboard kicker uses J48–J51 and its own fused supply; follow Actuation-guide.md. J35 and J45–J47 remain external-driver ports. Factory compute modules mount above main; optional ToF/display loads remain subject to the stated electrical budgets.

## After delivery

Use Build-and-test.md and one Bench-record.txt per robot. Power all five VM branches when testing the common wake-up signal, while connecting only the motor under test. Scope the wake interval, heartbeat loss, STOP, branch braking peaks and pulse output. The supplied main HEX refuses MATCH and keeps kicker/charger requests low. Complete physical acceptance before rebuilding for autonomous operation.

The order package contains no test result from a real robot and no competition approval.

The SN74LVC1G123 is retriggerable: repeated triggers can extend FIRE. It is a pulse shaper, not an independent maximum-energy safeguard. An external kicker driver must enforce energy/pulse limits and safe discharge itself.

Five external 100 nF/50 V motor suppression capacitors per robot are included in the workbook harness list, not the PCB assembly BOM. Fit them directly at the motor terminals with insulated short leads.


## Integrated compute additions

The main outer diameter is now 156 mm. Retain its exact internal front cutout and four 3.2 mm mounting holes. Six layers, 1.6 mm FR-4 and 35 micrometre finished outer copper remain; this is not the former companion's 2 oz specification. Main fitted count is 180, ring 193. New compute circuits are on top; existing bottom-side components remain.

U17/U18/U19 are separately purchased wired-module assemblies, excluded from pick-and-place and fitted BOM counts. Use main-control-modules.csv and Integration-guide.md. Native module courtyards cover board-level solder lands; elevated body envelopes are checked in the installation study. Module body positions are not native mating-land patterns. Provide independent supports.

Q2 IRF4905: gate/drain/source pins 1/2/3; live drain tab. Q1/Q3 BC817: base/emitter/collector pins 1/2/3. D6 gate clamp cathode goes to source, anode to gate. D7/D8 SMBJ13A stripes face their positive rails. D9/D10 LED cathodes are pad 1/GND. Added C39 is the same Rubycon 100 uF/35 V can, positive pad 1. U21 uses crossed buffer channels: inputs 2/5, corresponding outputs 6/3. U23 is the 3.0 V LDO; do not substitute 3.3 V. TCA DGK lands use the manufacturer's 1.4 x 0.45 mm example.

J41 starts open. Both lands are positive 5 V rails; neither is ground. Fit the removable current-rated service link after bench rail checks. The main still needs the specified filled/capped 30 bridge thermal vias. No additional via-in-pad process is required by the integrated compute circuits.

CAD includes an open frame 2 mm insulating module tray, four 25 mm main-to-tray spacers and 4 mm under-module clearance. Fit module attachments from actual parts; the tray blank is not a certified module screw pattern. Inspect all fastener, cooler, connector, cable and solder clearances before power. No purchase or order has been placed.

## Kicker and roller assembly additions

U25 TPS54202DDCR uses the TI DDC0006A recommended land dimensions (1.1 x 0.6 mm pads at X +/-1.35 mm, 0.95 mm pitch), not a generic unverified SOT-23-6. L1 is SRP7050TA-220M with manufacturer recommended 2.95 x 3.5 mm pads, 2.5 mm gap. Do not substitute only by package name. U27/U28 must be LTC6993-1 non-retriggerable variants; SET resistors are 0.1%. U29 DCT has CLK pin 1, D pin 2. U31/U32 SN74LVC1G11 ground is pin 2, output pin 4. U34 SN74LVC1G08 is two-input: inputs 1/2, ground 3, output 4, VCC 5. U30 inverter input is pin 2, pin 1 NC.

D11 SMBJ10A and D13 SMBJ13A cathodes face their positive rails. D12 SS24 cathode is Coil A. C54 is a TOP-side Rubycon 100 uF/35 V can, positive pad 1; allow 13 mm body height. New coil/timing/logic parts are predominantly bottom-side: placement.csv is authoritative. U9.16 connects 3.3 V for PWM mode and must use this release firmware. Main has 180 fitted parts, line 193, total 746 for two robots.

Use the updated front-relieved carrier and 48 mm ring supports. Use 42 mm carrier-to-main supports and the finished mechanism parts/fastener list in Mechanism-guide.md. Confirm purchased pulley/solenoid drawings and first-article tolerances before ordering mechanics. PCB first-article fabrication can proceed after assembler DFM review; completed-robot/production readiness still requires physical acceptance.

Current mechanical authority: [Mechanism-guide.md](Mechanism-guide.md). Stack: ring48 / carrier2 / upper42 mm; main underside Z96.55 mm; tray underside Z123.15 mm. All physical acceptance remains unperformed.
