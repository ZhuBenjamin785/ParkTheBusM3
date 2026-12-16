# 2026 legacy coverage — integrated Revision 1

Legacy-inventory.html and checks/legacy-pins.csv retain all 324 original schematic references, including 322 board footprints and two schematic-only records. Nested CM5 sheets and original pin fields remain accounted for. Original references are preserved. The baseline had ten main schematic/PCB pin-list differences and none on line; no original file was repaired silently.

| Legacy function | Integrated implementation / limit |
|---|---|
| Five motor stages | Five motor DRV8874s plus a dedicated sixth kicker DRV8874, local clamps/current/temperature control. MCU assignments retained; U9 PMODE changes to 3.3 V for coasting; loaded torque/heat unqualified. |
| Line receivers/ADCs | 64 QRE channels / eight ADCs on unchanged ring, compared with 48 pairs / six ADCs originally. Optical qualification remains. |
| Teensys, referee, role, RUN, beam, encoders | Retained. Main R19 relocated for solder access; no logical pin reassignment. |
| CM5 high-speed ports and controls | Factory CM5-NANO-B plus eMMC CM5, mounted above integrated main as U19. HDMI is mini; carrier buttons/LEDs/fan/straps retained. |
| Compute power/MOSFET/3.3 V | Main U17/U18/Q2 with independent rails, fused branch, high-side switch and J41 service isolation. |
| Absolute orientation | Remote BNO on J43, nonblocking driver/quality checks and opt-in gyro correction; core gyro retained. |
| Flow | Ring SPI port/probe retained; main J44 adds 3.0 V OTOS with pose/calibration/zero/scale. Surface/bracket acceptance remains. |
| Radio STATE and auxiliary UART | J23.5 -> GP7; J42 separate CM5 UART. Ring J6 front camera remains. Module STATE capability must be verified. |
| Powered daughterboard | J45 independent fused supply, J46 FIRE/3S/GND and J47 charge/ready/permit. Onboard J48–J51 now supply a separately fused low-voltage solenoid stage; actuator force/fit unqualified. |
| Front camera, LiDAR, range and expansion | Original paths remain; GP2/3/4/7 reserved, two spare GPIO left. Front strategy/localization and installed calibration remain work. |
| Fan, voltage sense and probes | Original main ports and scaling retained. Compute rail probes are the new module/port lands. |

Factory port functions do not certify the original USB-C D101 or HDMI/Ethernet ESD-array networks. Full electrical/software/physical equivalence is not claimed. Rules-check.md records the official 2027 draft published December 2, 2026; complete robot inspection, capture, handle, marker, referee and field performance remain open. Integration-guide.md is the current wiring authority.
