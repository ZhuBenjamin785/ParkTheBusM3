# Revision 1 • prototype PCB order package
9 December 2026

**Release scope is first-article PCB fabrication.** The integrated main and line boards have completed the digital layout and manufacturing-file checks described in checks/Verification.txt. Use this revision's files together. These files have not been validated on fabricated hardware. Production quantities and autonomous battery operation require the physical acceptance record.

## Files to submit

- Main board uses fabrication/main-control-Gerbers.zip.
- Line board uses fabrication/line-ring-Gerbers.zip.
- For assembly, add the matching BOM.csv, placement.csv, schematic PDF from cad/, and the assembly notes below.
- BOM.csv quantities are per board. Revision-1-parts.xlsx has two-robot purchasing and assembly totals. There are 128 fitted parts on each integrated main and 193 on each line. Direct solder pads, modules wired above the PCBs and mounting hardware are excluded from fitted-part counts.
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
- U5–U9 use the DRV8874PWPR PWP-16 exposed-pad package. Solder pad 17 to ground. Four paste windows and six thermal vias per bridge are intentional. Confirm exposed-pad solder quality and capped-via processing.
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

The main GPIO, fan and kicker interfaces are low-voltage control connections. J35 cannot power a solenoid, charger or energy-storage capacitor. A kicker needs its own driver, current-rated supply/fuse, energy control and discharge design. Only its control interface is provided here. Factory compute modules mount above main; optional ToF/display loads remain subject to the stated electrical budgets.

## After delivery

Use Build-and-test.md and one Bench-record.txt per robot. Power all five VM branches when testing the common wake-up signal, while connecting only the motor under test. Scope the wake interval, heartbeat loss, STOP, branch braking peaks and pulse output. The supplied main HEX refuses MATCH and keeps kicker/charger requests low. Complete physical acceptance before rebuilding for autonomous operation.

The order package contains no test result from a real robot and no competition approval.

The SN74LVC1G123 is retriggerable: repeated triggers can extend FIRE. It is a pulse shaper, not an independent maximum-energy safeguard. An external kicker driver must enforce energy/pulse limits and safe discharge itself.

Five external 100 nF/50 V motor suppression capacitors per robot are included in the workbook harness list, not the PCB assembly BOM. Fit them directly at the motor terminals with insulated short leads.


## Integrated compute additions

The main outer diameter is now 156 mm. Retain its exact internal front cutout and four 3.2 mm mounting holes. Six layers, 1.6 mm FR-4 and 35 micrometre finished outer copper remain; this is not the former companion's 2 oz specification. Main fitted count is 128, ring 193. New compute circuits are on top; existing bottom-side components remain.

U17/U18/U19 are separately purchased wired-module assemblies, excluded from pick-and-place and fitted BOM counts. Use main-control-modules.csv and Integration-guide.md. Native module courtyards cover board-level solder lands; elevated body envelopes are checked in the installation study. Module body positions are not native mating-land patterns. Provide independent supports.

Q2 IRF4905: gate/drain/source pins 1/2/3; live drain tab. Q1/Q3 BC817: base/emitter/collector pins 1/2/3. D6 gate clamp cathode goes to source, anode to gate. D7/D8 SMBJ13A stripes face their positive rails. D9/D10 LED cathodes are pad 1/GND. Added C39 is the same Rubycon 100 uF/35 V can, positive pad 1. U21 uses crossed buffer channels: inputs 2/5, corresponding outputs 6/3. U23 is the 3.0 V LDO; do not substitute 3.3 V. TCA DGK lands use the manufacturer's 1.4 x 0.45 mm example.

J41 starts open. Both lands are positive 5 V rails; neither is ground. Fit the removable current-rated service link after bench rail checks. The main still needs the specified filled/capped 30 bridge thermal vias. No additional via-in-pad process is required by the integrated compute circuits.

CAD includes an open frame 2 mm insulating module tray, four 25 mm main-to-tray spacers and 4 mm under-module clearance. Fit module attachments from actual parts; the tray blank is not a certified module screw pattern. Inspect all fastener, cooler, connector, cable and solder clearances before power. No purchase or order has been placed.
