# 2026 legacy coverage and Revision 1 differences

The baseline is the connected root MainPCB/LinePCB hierarchy and routed boards, including nested CM5 sheets, from reference commits e96e161 and 520a0b5. Legacy-inventory.html and checks/legacy-pins.csv account for all 324 schematic references: 322 board footprints and two schematic-only references. The old line CSV describes another configuration; the connected board has six ADCs. Main has ten pre-existing schematic/board pin-list differences; line has none. Original files were preserved.

| Legacy function | Revision 1 disposition | Limit |
|---|---|---|
| 48 receiver/emitter pairs, six ADCs | 64 QRE1113GR pairs, eight MCP3008s, two strobe halves | New bias/strobe arrangement needs optical qualification. |
| Two Teensys and UART line link | Retained; checked protocol v5 | Match both Revision 1 firmwares. Wire only 1,2,5,6 on main J16/ring J1; isolate local 3.3 V outputs. |
| Five VNH7070 stages | Five onboard DRV8874 bridges, fused VM pairs, local clamps and temperature sensors | Lower current/torque than high-current external drivers. Qualify actual motors/load. |
| Referee, switches and role | J17/J20/J21 with hardware heartbeat gate | External master harness/referee unit and stop tests required. |
| Break beam | J22, selected Adafruit pair at 3.3 V | Verify polarity/intake alignment. |
| BNO055 orientation | J15 MinIMU exposes all nine axes; optional BNO diagnostic on shared I2C | Relative gyro yaw in motion code. Absolute compass fusion absent. |
| CM5 CSI/vision | N6 mirror vision plus front N6 on ring J6 | Front forwarding/diagnostics supplied; autonomous fusion absent. No CSI connector. |
| CM5 Ethernet/HDMI/USB/boot/LEDs | Separate compute carrier; USB host on carrier can connect to Teensy USB device | Own supply/mount. These carrier circuits are not on either PCB. Observe VUSB/VIN isolation. USB diagnostics replace some status functions. |
| Fan PWM/tach | J38 5 V four-wire fan, open collector PWM and GPIO36 tach | Test airflow/tach. Pin13 LED now fan PWM, not mode. |
| Radio UART/STATE | J23 four-wire UART7 | STATE retired to free tach GPIO. |
| Arduino auxiliary port | Ring J6 UART4 with front camera forwarding | Other UART4 equipment replaces front camera on that port; external compute can use USB. |
| LiDAR data/PWM | Ring J5 and LD19 decoder | Physical levels and sector/field tests required. |
| SPI flow | Ring J4 keeps 3.3 V/SPI/CS/MOTION ordering and register probe | Tracking driver/calibration absent. Optional I2C OTOS can use expansion; no implemented driver. |
| Kicker daughterboard | J35 FIRE/PERMIT/CHARGE controls, hardware pulse shaper, GP2 ready option on J36 | Separate power/energy/discharge board required. Supplied HEX does not fire; this is not the legacy power connector. |
| Voltmeter | J18/J31 and telemetry, 180k/27k divider | Sense only, verify meter reading. |
| Power MOSFET | External #5386 positive-path reverse protection | Mandatory ahead of all positive load branches. |
| Standalone 3.3 V converter | Teensy local rails, optional independent #2842 peripheral supply | External converter. Never parallel outputs; leave port VCC empty with separate supply. |
| Other daughterboards | J36 six GPIO, J37 I2C, J32 5 V, shared SPI/UART | Current, voltage/address/bandwidth budgets apply. I2C GPIO is not fast encoder/PWM expansion. |
| Mounting/connectors | New outlines/carrier, direct wire rows, main holes 3.2 mm | Actual chassis/solder access required. No pin-compatible replacement claimed. |

## Complete-robot inspection

The [official Soccer site](https://junior.robocup.org/soccer/) currently links the [December 2 draft for 2027](https://robocup-junior.github.io/soccer-rules/2027-soccer-draft-rules/rules.html), rechecked December 8, 2026. Confirm final/local rules.

For Vision (formerly Open), check the complete 180 mm diameter/height envelope, <=15 mm capture depth, handle hand access, visible white marker, covered distracting indicators and protected referee-module placement. Apply the actual communication, ball and field provisions. Autonomy and out-of-bounds response require field tests. A powered kicker requires the event's kicker-power procedure; no kicker power circuit is supplied here.

The 174.0 mm drive study does not certify the complete robot. Camera/mirror, intake, roller, battery, handles, marker, brackets and wires can exceed it. Gauge actual assembly and record results. Vendor wheel drawing labels 38.1 mm; use measured parts rather than nominal diameter alone.

New ports accommodate additional hardware within electrical budgets. Optional optical-flow tracking, field localization, compass fusion and front-camera strategy still require software and physical qualification. Features on other Open/Vision robots are not all rules requirements.
