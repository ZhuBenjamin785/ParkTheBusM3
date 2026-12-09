# Revision 1 compute and legacy-expansion companion
9 December 2026

The approved third-board architecture preserves the main and line PCBs. Their copper, footprints, outline, assigned pins and motor/line interfaces are unchanged. The companion provides the previously missing compute, power and auxiliary interfaces. All connections are soldered wire links; modules require independent insulating supports. Use short paired power/return leads, 18 AWG for the large branch/regulator lands, two separate 20–22 AWG 5 V links to U3.2/4 and multiple ground links. The 1.0 mm module-land drills need wire that fits freely before soldering. Anchor leads off-board and inspect fine H2.2 soldering under magnification. The CM5 never supplies the Teensy's drive permission.

## Restored compute hardware

U3 is a **factory-assembled Waveshare CM5-NANO-B carrier plus a Raspberry Pi CM5002016 (2 GB, 16 GB eMMC, no wireless)**. The carrier provides two 22-pin CSI/DSI ports, Gigabit Ethernet, mini HDMI, USB host, USB-C programming, boot/power buttons, status LED and fan control. This is purchased module circuitry, not a newly routed high-speed CM5 design on our PCB. Use the carrier's ports directly; the OpenMV cameras remain on their original UART paths.

The numbered U3 pads are wire-link points, not the physical GPIO-header footprint. Wire only the assigned pins. U3.2/4 go to the carrier GPIO40 pins 2/4 (5 V); grounds go to the corresponding ground pins; U3.8/10 go to GPIO40 pins 8/10 (GPIO14 TX / GPIO15 RX). **U3.41 goes to the carrier H2 centre pad, GPIO_VREF. Keep the default H2 selection at 3.3 V. Do not substitute GPIO40 pins 1/17:** those use the carrier's separate buck rail and can remain powered after the CM5 shuts down. The auxiliary UART buffer must follow the processor I/O reference to prevent back-powering. GPIO40 pins 1/17 are deliberately unconnected on our board.

Boot/programming uses the carrier's Key3 BOOT and Key2 PWR buttons. Its H5 pads expose PMIC_ENABLE on pin 3 and ground on pin 2 for an external dry contact if required. Pull PMIC_ENABLE low only after clean OS shutdown. EEPROM write protection is the carrier's **R16** optional ground strap; leave it open until configuring protection using Raspberry Pi documentation. R18 is the Bluetooth-enable strap, not EEPROM protection. Confirm the actual manufactured carrier revision before fitting any strap.

## Power and service isolation

- J1 takes protected, master-switched 3S pack power: square pin 1 positive, pin 2 ground. Add a separate 5 A harness fuse. All positives must remain downstream of the existing #5386 reverse protector. No motor VM current passes through this PCB.
- Q1 is an IRF4905 P-channel high-side switch for compute/auxiliary loads. Ground remains continuous. Its gate pull-up makes it default off; D1 limits gate-source voltage. This replaces the legacy switching function with a high-side branch switch. The existing master and referee stop architecture remains mandatory.
- J2 is a maintained dry contact: close to enable compute/auxiliary power. It can sit at pack-related voltage. **Never connect J2 to a Teensy GPIO or main J20.** Use an insulated switch with reliable low-current contacts.
- U1 is a separate #5571 5 V regulator, dedicated to CM5 and auxiliary loads. The existing robot logic/camera regulator remains separate. Budget at most 5 A total from U1, including CM5, USB devices and the J6 auxiliary load. Actual voltage/ripple and cooling must be measured.
- U2 is a #2842 3.3 V regulator from switched protected 3S. Limit external auxiliary loads to 400 mA total until thermal qualification. It does not parallel either Teensy or the CM5 regulator.
- U7 TPS7A2030PDBVR makes the dedicated 3.0 V optical-tracker rail from REG_5V, with 10 uF input/output capacitors. Its specified 2.955–3.045 V range fits the OTOS 2.8–3.3 V supply requirement. U2 may reach 3.432 V at its +4% tolerance and must not power OTOS directly. The 5 V input avoids a low-dropout headroom dependence on U2. Keep J9 below 100 mA; at 5.25 V this bounds U7 dissipation to 0.230 W before quiescent current. Measure the installed rail, ripple and temperature.
- J3 joins REG_5V to CM5_5V using a removable, insulated, current-rated service link. **Remove the pack and open J3 before connecting a PC to the carrier's USB-C flashing port. Keep J3 open while USB supplies the module.** Otherwise USB can feed back into U1. Initially leave J3 unlinked. Fit the insulated removable link only after rail checks, with all sources off. Label the installed link RUN/USB SERVICE.
- The Teensy VIN/VUSB isolation procedure still applies when connecting the CM5 USB host to the main Teensy. Test both directions of backfeed. GPIO40 and USB power must not bypass the service isolation.

D2 and C2 protect/stabilize the pack input; TVS clamps have pulse ratings. D4/D5 indicate the companion's 5 V and 3.3 V rails. Inspect Q1's pin order and conductive drain tab; insulate the tab from the chassis. Current rating, fuse coordination, inrush and heat need first-article measurements. Stop at rail sag, excessive current, unexpected warmth or a VM excursion reaching 22 V.

## Port wiring

| Companion | Wire order from square pin 1 | Connection and limit |
|---|---|---|
| J4 | MAIN_5V, GND, radio TX, radio RX, STATE | Main J23 pins 1–4 straight through; J4.5 to main J36.8 (GPIO7). |
| J5 | MAIN_5V, GND, radio TX, radio RX, STATE | Five-wire radio port. Pin 3 receives the module's TX into Teensy RX28; pin 4 sends Teensy TX29 to module RX. STATE must be <=3.3 V. Verify the chosen module's STATE capability/pin. |
| J6 | REG_5V, GND, AUX_TX, AUX_RX | Independent CM5 UART on GPIO14/15 through U5. Signals are 3.3 V; power is 5 V. Limit peripheral power to 500 mA within U1's total budget. |
| J7 | MAIN_3V3, GND, MAIN_SDA, MAIN_SCL | Main J37 straight through. Main supply is a reference for the buffer only; do not bridge it to AUX_3V3. |
| J8 | AUX_3V3, GND, AUX_SDA, AUX_SCL | Adafruit #4646 BNO055: connect pin 1 to VIN, not its 3Vo output; default address 0x28. Keep away from motors, magnets and buck converters. |
| J9 | OTOS_3V0, GND, OTOS_SDA, OTOS_SCL | SparkFun OTOS SEN-24904 at 0x17. Dedicated 3.0 V rail, <=100 mA total. Never substitute 3.3 V or 5 V. |
| J10 | KICK_3S, GND | Separate protected, master-switched, fused input for the legacy powered connector, <=1 A. Do not draw this supply through J1 or the sense pads. |
| J11 | MAIN_3V3, GND, FIRE, PERMIT, CHARGE, IO_INT | Main J35 straight through. IO_INT is an output, not a ready input. |
| J12 | guarded FIRE, KICK_3S, GND | Restored three-wire powered kicker-daughterboard connector. A separate driver/energy/discharge board is still required. Not a direct solenoid connector. |
| J13 | GND, CHARGE, READY, PERMIT | External daughterboard controls. READY is a <=3.3 V input with series resistor and pull-down. |
| J14 | READY, GND | To main J36.3 (GPIO2) and main ground. |
| J15 | IO_INT, GND | Output test points only. Do not drive them externally. |

U4 and U8 TCA9517A buffers share their main-side A bus and provide separate isolated B buses: U4 for 3.3 V BNO, U8 for 3.0 V OTOS. The B buses are never joined. They run at 100 kHz and isolate unpowered peripheral rails. Keep wires short. These buffers provide level translation and power-off isolation, not isolation of a stuck-low bus. A failed peripheral can stall the shared main I2C bus; the original gyro/temperature health checks then inhibit driving. Prove this fault path on the first article. Do not connect another offset-buffer B-side directly to its B-side. Optional devices must fit the address, capacitance, current and pull-up budgets. No Linux I2C controller is connected to this bus; the Teensy remains its controller.

## UART buffer pin cross-check

U5 uses TI's crossed channel pinout: pin 2 (1A) receives peripheral TX through R6, and pin 6 (1Y) drives CM5 RX. Pin 5 (2A) receives CM5 TX, and pin 3 (2Y) drives peripheral RX. Pins 1/7 are active-low enables, pin 4 ground and pin 8 CM5 I/O reference. This was checked against TI SCES204Q page 4 and KiCad's independent standard symbol. See checks/UART-pin-crosscheck.txt. The intermediate fb588b6 assignment is superseded; use this corrected complete package and its SHA256SUMS.

Local R14/R15/R16 10 kΩ pull-downs hold FIRE request, drive permit and charge inactive with the main control harness disconnected. R7 also holds the external FIRE line low when its gate is unpowered. Verify connected/disconnected and each supply-order case with dummy loads.

## Firmware and calibration

Both Teensy images are rebuilt with the new main firmware. The line firmware/protocol and all five motor channels retain their previous behavior. The commissioning image still locks MATCH and holds kicker/charger requests low. Missing companion hardware does not disable the original gyro/encoder path. Optional sensors are disabled at boot.

With RUN open:

1. `compass on` configures a BNO055 at 0x28 for NDOF. Keep the robot stopped through initialization, then perform Bosch's installed sensor calibration. `compass` reports heading, magnetic field and calibration. Rotate the unpowered drive assembly by hand while RUN stays open.
2. Check yaw sign against the gyro with a known rotation. Select `compass sign 1` or `compass sign -1`. After calibration/freshness/field checks pass, `compass fuse on` enables slow gyro-drift correction. It rejects excessive heading residual, fast rotation, large tilt, poor calibration, stale data and abnormal field strength. `compass fuse off` restores gyro-only correction. Recheck with motors and roller loaded. Fusion defaults off and settings are not automatically persisted.
3. `flow on` starts OTOS acquisition. `flow` reports metres, heading and optical-status flags. `flow calibrate` performs nonblocking IMU calibration while stopped; PLAY aborts calibration. `flow zero` resets the tracking origin. `flow scale LINEAR ANGULAR` accepts 0.872–1.127 scalars after measured travel/rotation. Unreliable optical tracking and stale data invalidate the result.
4. `kicker ready` reads GPIO2; `radio state` reads restored STATE at main GPIO7. Existing team behavior continues to use checked UART packets and freshness.

OTOS position is available for diagnostics/localization development; it does not replace wheel feedback or the boundary-safety path. Its published working range is 10–27 mm, with surface-dependent requirements. Real RoboCup carpet, strobe interaction, optical path and the sensor bracket must be qualified. The full OTOS/BNO mechanical installation is not certified by the electronics STEP study.

The original SPI-flow port on the ring remains available for another compatible sensor. It retains its register probe; the new implemented tracking driver targets OTOS. No full 2026 software equivalence is claimed from matching interfaces.

## CM5 software

Flash a compatible Raspberry Pi OS image to eMMC through USB-C with J3 open and the pack removed. The carrier microSD slot works only with a Lite CM5 variant; it is not the boot medium for this selected eMMC module. Enable the `uart0-pi5` overlay for GPIO14/15 and remove any serial console from the selected UART. Confirm the actual `/dev/ttyAMA*` device on that OS. The USB link uses the Teensy's stable `/dev/serial/by-id/...` path. firmware/Compute/monitor.py uses pyserial to request read-only USB diagnostics and independently log AUX UART bytes. It sends no motion commands. The existing N6 vision scripts remain unchanged.

## Installation and first article

The companion is 110 x 105.5 mm and uses the four existing main-support positions with 3.2 mm holes. Use four insulated 35 mm spacers above the main PCB (main top 64.15 mm -> companion underside 99.15 mm). Existing main controller service clearance is retained. Modules have independently supported bodies and insulated wire links; no sockets are fitted. The simplified study allows 4 mm under each module and 35 mm above the CM5 carrier body. Check actual support locations, cooler, port overhang, cable bend radius, USB access, full robot diameter/height, top marker/handle and camera/mirror.

Start with the companion alone on a current-limited absorbing source, no CM5, kicker or other external loads. Check default OFF, J2 ON, 5 V/3.3 V/3.0 V rails, J3 isolation and no backfeed. Fit U3 only after polarity and rails pass. Then prove boot, shutdown, UART loopback, USB host/programming, HDMI, Ethernet, CSI/DSI, fan and LEDs. Test sensor power-off isolation with the main on and the companion off. Use a dummy load to verify FIRE/PERMIT truth table; do not connect kicker energy hardware during logic acceptance. Record all measurements separately for both robots.

## Primary references

- [Waveshare CM5-NANO-B](https://www.waveshare.com/product/cm5-nano-b.htm) and [manufacturer schematic](https://files.waveshare.com/wiki/CM5-NANO-B/CM5-NANO-B-Sch.pdf).
- [Raspberry Pi compute-module hardware](https://www.raspberrypi.com/documentation/computers/compute-module.html), [UART overlays](https://github.com/raspberrypi/firmware/blob/master/boot/overlays/README).
- [Pololu #5571](https://www.pololu.com/product/5571), [#2842](https://www.pololu.com/product/2842), [TPS7A20](https://www.ti.com/lit/ds/symlink/tps7a20.pdf), [TI TCA9517A](https://www.ti.com/lit/ds/symlink/tca9517a.pdf), [SN74LVC2G125](https://www.ti.com/lit/ds/symlink/sn74lvc2g125.pdf).
- [Adafruit BNO wiring (3–5 V VIN)](https://learn.adafruit.com/adafruit-bno055-absolute-orientation-sensor/arduino-code), [Bosch BNO055](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bno055-ds000.pdf), [SparkFun OTOS](https://docs.sparkfun.com/SparkFun_Optical_Tracking_Odometry_Sensor/single_page/) and [register reference](https://github.com/sparkfun/SparkFun_Qwiic_OTOS_Arduino_Library/tree/main/src/sfTk).
