# 2026 legacy coverage and Revision 1 differences

The baseline is the connected root MainPCB/LinePCB hierarchy and routed boards, including nested CM5 sheets, from reference commits e96e161 and 520a0b5. Legacy-inventory.html and checks/legacy-pins.csv account for all 324 schematic references: 322 board footprints and two schematic-only references. The old line CSV describes another configuration; the connected board has six ADCs. Main has ten pre-existing schematic/board pin-list differences; line has none. Original files were preserved.

Core functions retained: two Teensys, five onboard motor bridges and their safety gates, both OpenMV UART paths, 64 line channels, encoders, break beam, referee/local RUN, radio packet behavior and the existing fan/telemetry paths. The two original PCB files remain byte-identical to the earlier Revision 1.

## Restored companion functions — December 9, 2026

The approved companion PCB restores the hardware functions listed below. The original main and line PCB files are unchanged. Purchased modules are explicitly identified; this does not claim their high-speed circuitry was rerouted on our PCB.

| Original function | Current implementation |
|---|---|
| CM5 CSI/DSI, Ethernet, HDMI, USB host/device | Companion U3: Waveshare CM5-NANO-B plus CM5002016. Factory high-speed ports; mini-HDMI connector instead of full size. |
| CM5 boot, power and write protection | Carrier Key2/Key3, H5 PMIC control and optional R16 EEPROM strap. |
| CM5 power/activity LEDs and fan | Carrier bicolour LED and fan port; main J38 fan PWM/tach also retained. |
| Independent 5 V/3.3 V regulator provision | Companion U1 #5571 and U2 #2842, with separate rails and power budgets. Existing main regulator unchanged. |
| Power-switch MOSFET | Companion Q1 high-side compute/auxiliary switch with default-off gate, clamp and dry-contact control. Existing whole-robot master retained; ground remains continuous. |
| Powered kicker-daughterboard connector | Companion J10 fused supply, J11 controls, J12 FIRE/3S/GND, J13 charge/ready/permit. Separate driver/energy board still needed, as the original connector was not itself such a board. |
| Radio STATE | Companion J4/J5 carry five wires; STATE reads through main GPIO7. Module-specific STATE pin must be verified. |
| Dedicated auxiliary serial | Companion J6 CM5-owned UART0, independent of the front camera on ring J6. 5 V power, buffered 3.3 V data. |
| BNO055 absolute orientation | Companion J8 powers a remote BNO055; new nonblocking NDOF driver, quality checks and opt-in complementary gyro correction. Calibration/sign/motor-interference acceptance still needed. |
| Optical-flow breakout | Original ring SPI port retained. Companion J9 adds OTOS with actual pose acquisition, calibration, scale and reset commands. Floor/height/bracket qualification remains. |

This table is the current disposition of the former omissions. Companion-guide.md is the authoritative wiring/power/service reference. Native per-reference inventory entries are updated to the companion implementation.

All three boards have digital checks; none has a physical test result. Whole-robot geometry, sensors and field behavior remain acceptance gates. Rules-check.md records the December 9 check of the official December 2, 2027 draft and remaining inspection work.

The factory CM5 implementation substitutes port functions. Original D101 USB-C protection and HDMI/Ethernet ESD-array equivalence are not certified by that substitution. These limitations are explicit in the per-reference inventory, Issues.csv and Review.md; no full legacy electrical equivalence is claimed.

## Retained main/ring substitutions and limits

| Legacy function | Revision 1 disposition | Limit |
|---|---|---|
| 48 receiver/emitter pairs, six ADCs | 64 QRE1113GR pairs, eight MCP3008s, two strobe halves | New bias/strobe arrangement needs optical qualification. |
| Two Teensys and UART line link | Retained; checked protocol v5 | Match both Revision 1 firmwares. Wire only 1,2,5,6 on main J16/ring J1; isolate local 3.3 V outputs. |
| Five VNH7070 stages | Five onboard DRV8874 bridges, fused VM pairs, local clamps and temperature sensors | Lower current/torque than high-current external drivers. Qualify actual motors/load. |
| Referee, switches and role | J17/J20/J21 with hardware heartbeat gate | External master harness/referee unit and stop tests required. |
| Break beam | J22, selected Adafruit pair at 3.3 V | Verify polarity/intake alignment. |
| Fan PWM/tach | J38 5 V four-wire fan, open collector PWM and GPIO36 tach | Test airflow/tach. Pin13 LED now fan PWM, not mode. |
| LiDAR data/PWM | Ring J5 and LD19 decoder | Physical levels and sector/field tests required. |
| Voltmeter | J18/J31 and telemetry, 180k/27k divider | Sense only, verify meter reading. |
| Other daughterboards | J36 six GPIO, J37 I2C, J32 5 V, shared SPI/UART | Current, voltage/address/bandwidth budgets apply. I2C GPIO is not fast encoder/PWM expansion. |
| Mounting/connectors | New outlines/carrier, direct wire rows, main holes 3.2 mm | Actual chassis/solder access required. No pin-compatible replacement claimed. |

Front-camera forwarding is implemented; autonomous strategy fusion is still work. Range/ToF mounting and application behavior require qualification. The complete 174 mm drive study is not the complete robot: optics, enclosure, roller, battery, cables, handle and marker remain unmeasured. Cover distracting indicators and inspect the final referee installation.
