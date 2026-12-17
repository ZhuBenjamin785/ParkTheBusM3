# Revision 1 — compute integrated into main-control
17 December 2026

Each robot now uses two custom PCBs: integrated main-control and the unchanged line-ring. The separate compute-expansion PCB is removed. The factory CM5-NANO-B and two regulators remain replaceable, supported modules above main-control. HDMI, USB, Ethernet and MIPI circuits remain on the factory carrier; they are not newly routed high-speed circuits on our PCB.

The main PCB is 156 mm in diameter, with the original front internal cutout and four main mounting holes retained. Its 180 fitted components include the compute support circuitry. U17/U18/U19 are excluded from placement/BOM counts and listed in fabrication/main-control-modules.csv. Original motor, encoder, camera, referee, line, fan and diagnostic pad assignments remain. J23 retains pins 1–4 and adds STATE at pin 5. R19 moves away from the roller-encoder solder row; its local reset connection is rerouted.

## Modules and mounting

- U17: additional Pololu D42V55F5 #5571, dedicated compute 5 V. Pads 1/2/3 = switched protected 3S / GND / REG_5V. This is separate from the existing robot-logic/camera regulator.
- U18: Pololu D24V5F3 #2842, auxiliary 3.3 V. Pads 1/2/3/4 = switched protected 3S / GND / AUX_3V3 / SHDN left open.
- U19: Waveshare CM5-NANO-B plus CM5002016, 2 GB / 16 GB eMMC, no wireless. Its numbered lands are solder-wire points, not a physical module/header mating footprint.

Use four 25 mm insulating M3 spacers above the main PCB, the 2 mm open frame tray in cad/module-tray.step and module-tray.dxf, and at least 4 mm insulating support under each module. The modeled module base is 31 mm above main top. The simplified CM5/cooler envelope reaches approximately 164.15 mm above the floor after raising main on 42 mm carrier-to-main supports. Full optics, cooler, cable bends, brackets and enclosure remain unqualified.

The tray is a support blank with four registered M3 holes, ventilation openings and the front cutout. Fit module fastening/clamp details from the purchased parts before power; its hole pattern is not a certified module mounting template. Keep the main controller USB accessible. Independent supports carry all module weight; solder wires do not. Check the selected insulating material, stiffness and temperature rating. The carrier now has front relief and ring supports increase to 48 mm; use the current mechanism CAD and verify actual motor brackets.

Use short paired power/return leads. Large power lands have 1.6 mm drills and ordinary module lands 1.0 mm drills. Use 18 AWG for the large branch/regulator lands and two separate 20–22 AWG 5 V links to U19.2/4. Fit multiple module ground links and fine insulated signal wire, with off-board strain relief.

## CM5 wiring

U19.2/4 go to carrier GPIO40 pins 2/4. Grounds 6/9/14/20/25/30/34/39 go to their corresponding ground pins. U19.8/10 go to GPIO40 pins 8/10 (GPIO14 TX / GPIO15 RX).

**U19.41 goes to carrier H2 centre, GPIO_VREF, with the default 3.3 V H2 selection. Leave GPIO40 pins 1/17 unconnected.** Their separate always-on buck supply must not replace the processor I/O reference. Check the actual purchased carrier revision and inspect H2 soldering under magnification.

Boot uses carrier Key3 BOOT and Key2 PWR. H5 exposes PMIC_ENABLE at pin 3 and GND at pin 2; request OS shutdown before pulling PMIC_ENABLE low. The optional EEPROM write-protect strap is **R16 on the factory carrier**, not main-board R16; R18 on the carrier is the Bluetooth-enable strap. Leave protection straps open until configuring them deliberately.

## New ports and power

Square means pin 1, not necessarily supply positive. All J lands are direct solder connections.

| Main connection | Pin order from square pin 1 | Use |
|---|---|---|
| J39 | protected 3S, GND | Separate 5 A fused, master-switched branch downstream of #5386. No motor VM current crosses this branch. |
| J40 | compute switch contact, GND | Close a maintained dry contact to enable Q2. Pack-related voltage: never connect to a GPIO or main J20. |
| J41 | REG_5V, CM5_5V | Removable service link. Both pins are positive rails; neither is GND. Initially leave open. |
| J42 | REG_5V, GND, AUX_TX, AUX_RX | CM5-owned UART, independent of ring front camera. 3.3 V signals; peripheral power <=500 mA within U17's budget. |
| J43 | AUX_3V3, GND, AUX_SDA, AUX_SCL | Remote Adafruit BNO055 #4646 VIN/GND/SDA/SCL at 0x28. Do not feed its 3Vo output. |
| J44 | OTOS_3V0, GND, OTOS_SDA, OTOS_SCL | SparkFun OTOS SEN-24904 at 0x17. Regulated 3.0 V only, <=100 mA. Never substitute the auxiliary 3.3 V or 5 V rail. |
| J45 | KICK_3S, GND | Separate protected, master-switched <=1 A fused branch for an external daughterboard. |
| J46 | guarded FIRE, KICK_3S, GND | Powered legacy daughterboard interface. Not a solenoid or high-voltage energy driver. |
| J47 | GND, CHARGE, READY, PERMIT | READY input <=3.3 V; charge and permit are 3.3 V outputs. |
| J23 | main 5 V, GND, radio TX, radio RX, STATE | Pins 1–4 retained. STATE pin 5 reads MCP GP7. Module TX goes to Teensy RX28; module RX receives TX29. Verify module-specific STATE output. |

Main J35/J36/J37 remain available as control/test points. GP2 (J36.3) is now READY and GP7 (J36.8) STATE; GP3/GP4 are onboard kicker READY/FAULT, and only GP5/GP6 remain general spare GPIO. IO_INT is an output and must not be driven externally. The former main-to-companion I2C/control/READY/radio jumpers are replaced by board copper.

Q2 is IRF4905, pin 1 gate / 2 drain / 3 source; its conductive tab is live drain. Its source/gate pull-up makes compute default OFF. D6 limits gate-source voltage. The whole-robot master and referee stop arrangement remains mandatory. Ground stays continuous.

U17 has a 5 A total design budget including CM5, USB peripherals, fan and J42. U18 external loads are limited to 400 mA until thermal qualification. U23 TPS7A2030 makes 3.0 V from REG_5V; its 2.955–3.045 V specified range fits OTOS. U18 can reach 3.432 V at +4% and must not feed OTOS directly. At 5.25 V and 100 mA, U23 dissipation is bounded at approximately 0.230 W before quiescent current. These budgets are not measured continuous-load ratings.

U20/U24 provide separate BNO 3.3 V and OTOS 3.0 V I2C B buses, sharing the main-side A bus at 100 kHz. Never join the B buses or cascade offset-buffer B sides. They isolate unpowered supplies, not stuck-low bus faults; a peripheral bus fault can inhibit the original gyro/temperature health path. Keep wires short and verify rise time, clock stretching and stop behavior.

## Service and UART guard

**Remove the pack and open J41 before USB-C flashing power. Keep J41 open while USB powers the CM5. Refit the insulated current-rated link only with every source off.** Otherwise USB may backfeed U17. Retain the Teensy VIN/VUSB trace-isolation procedure and test both directions of backfeed. Disconnect unnecessary peripherals during programming.

U21 follows carrier H2.2 I/O-reference power and supports powered-off isolation. TI's crossed channels are explicit: peripheral TX -> R35 -> pin 2 (1A) -> pin 6 (1Y) -> CM5 RX. CM5 TX -> pin 5 (2A) -> pin 3 (2Y) -> R48 -> peripheral RX. R48 is 1 kΩ series output resistance.

Q3 and R46/R47 keep active-low enables U21.1/7 pulled HIGH when REG_5V is off, including USB-powered CM5 service. When REG_5V is present, Q3 pulls them low. Verify actual supply ramps, powered-off leakage, output loading and UART edges on the first article; this circuit does not certify arbitrary peripheral power sequencing or 5 V logic compatibility.

R43/R44/R45 hold FIRE request, drive permit and charge inactive if the source controller is unpowered; R36 biases external FIRE low. Supplied firmware keeps firing/charging requests low. Use dummy loads to check startup, shutdown, reset, STOP and every mixed-supply case before attaching an external energy board.

## Firmware and staged acceptance

Line protocol v5/calibration and line source/HEX remain unchanged. Main source/HEX are rebuilt for the U9 PWM-mode dribbler; matching firmware is required. Optional BNO/OTOS acquisition and fusion default off. CM5 is optional; the Teensy/OpenMV core and hardware motor gates remain authoritative.

1. Populate and inspect the bare integrated board; prove main logic and all original main/ring tests first, with no modules or motors attached.
2. Fit U17/U18 only after inspecting polarities. Use a current-limited source; J40 open must leave compute OFF. Close J40 and measure REG_5V, AUX_3V3 and OTOS_3V0 with J41 open. Verify independent rails, load/ripple, inrush, Q2/regulator temperatures and no unintended injection.
3. Fit the tray/supports and U19 after rails pass. Verify J41 isolation, H2.2 reference, boot/shutdown, USB host/service, HDMI, Ethernet, MIPI, fan and LEDs. Test main off/compute on and the reverse. Verify UART disabling with REG_5V off and CM5 USB-powered.
4. With local RUN open, use `compass on`, `compass`, `compass sign 1` or `-1`, and finally `compass fuse on` after installed calibration/sign/field checks. Fusion rejects stale/poorly calibrated/abnormal-field/large-tilt data and large or fast corrections. Recheck under motor/roller load. Fusion is opt-in, not persisted automatically.
5. Use `flow on`, `flow`, `flow calibrate`, `flow zero`, and `flow scale LINEAR ANGULAR` (0.872–1.127). PLAY aborts calibration. Qualify carpet, 10–27 mm optical height, strobe interaction, sensor bracket and measured distance/rotation. Flow is diagnostics/localization data, not replacement wheel or line safety.
6. `radio state` and `kicker ready` read restored GP7/GP2. Verify radio STATE availability and pin order; packet freshness remains authoritative. Prove gated FIRE/permit with dummy loads and power/disconnection tests.
7. Complete Bench-record.txt separately for both robots. No physical measurements, flash or fabrication have occurred.

Flash compatible Raspberry Pi OS to eMMC through USB-C with J41 open. The selected eMMC CM5 does not boot from the carrier microSD slot. Enable `uart0-pi5` for GPIO14/15, remove any serial console and confirm the actual Linux tty device. firmware/Compute/monitor.py uses pyserial for read-only Teensy diagnostics and separate AUX capture; it sends no motion commands.

Factory-carrier substitutions do not establish original USB-C D101 or HDMI/Ethernet ESD-array equivalence. Port immunity and the complete robot remain qualification work. No high-voltage kicker board, complete field strategy, or full legacy electrical/software equivalence is claimed.

Primary references: [Waveshare carrier and schematic](https://www.waveshare.com/wiki/CM5-NANO-B), [CM5 hardware](https://www.raspberrypi.com/documentation/computers/compute-module.html), [UART overlays](https://github.com/raspberrypi/firmware/blob/master/boot/overlays/README), [TI buffer](https://www.ti.com/lit/ds/symlink/sn74lvc2g125.pdf), [TCA9517A](https://www.ti.com/lit/ds/symlink/tca9517a.pdf), [TPS7A20](https://www.ti.com/lit/ds/symlink/tps7a20.pdf), [Pololu #5571](https://www.pololu.com/product/5571), [#2842](https://www.pololu.com/product/2842), [Adafruit BNO wiring](https://learn.adafruit.com/adafruit-bno055-absolute-orientation-sensor/arduino-code), [OTOS](https://docs.sparkfun.com/SparkFun_Optical_Tracking_Odometry_Sensor/single_page/).

Actuation additions: [Actuation-guide.md](Actuation-guide.md) defines J48–J51, dedicated low-voltage kicker and U9 roller PWM/coasting. GP3/4 are reserved READY/FAULT inputs; GP5/6 remain spare. Use 48 mm ring supports and updated carrier study. The mechanism is dimensioned in Mechanism-guide.md; physical operation remains unqualified.

Current mechanical authority: [Mechanism-guide.md](Mechanism-guide.md). Stack: ring48 / carrier2 / upper42 mm; main underside Z96.55 mm; tray underside Z123.15 mm. All physical acceptance remains unperformed.
