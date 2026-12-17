# Revision 1 assembly and first power
Use the Revision 1 board pair, wiring map, source and HEX files together. Read Order-guide.md before assembly. All numbered connections below refer to the main board unless explicitly called ring.

## Assemble and inspect

1. Inspect the board against its BOM, placement file and schematic PDF. Check polarized cans, TVS stripes, driver pin 1, bottom-side parts and all six capped thermal vias per bridge. Keep ring optics clean.
2. Install independently supported bare Teensy modules using insulated wire links. Main underside gap is 10.4 mm above PCB top. Ring underside gap is 2.54 mm, with the module centered as shown in the STEP. Its links have lateral offsets. Main USB points toward the low-numbered pad ends near Y=70 mm. Ring USB points toward the left ends. Check actual underside parts, USB/card access and strain relief.
3. Main mounts now have 3.2 mm clearance holes. Ring screws need heads <=5.5 mm diameter, <=1.3 mm high underneath and no bottom washer. Check floor clearance on the actual carpet at tilt.
4. Check every wire and rail for sustained shorts. Each VM positive must remain isolated from the other four with the harness removed. Verify all pad identities with connections.csv and Wiring.html. No socket/header hardware is fitted to the direct wire rows.

## Power harness

Follow Protection.html. Pack positive passes through the pack-side 15 A fuse and Pololu #5386 VIN. All loads come from its VOUT. Split a separate unswitched 1 A referee branch from this protected output. The DC master switch feeds five separate fused VM branches and the regulated logic branch. Proposed branch ratings are 3 A per wheel, 5 A roller and 2 A regulator input. Validate these against the installed wire, inrush, source and fuse curves. Supply/return pairs run together.

J24–J28 accept the five fused VM positives on square pad 1 and returns on round pad 2. J3–J7 are motor A/B only. Fit one KEMET C315C104K5R5TA 100 nF/50 V ceramic directly across each motor terminal pair with short insulated leads. Twist each A/B pair and route it away from sensor wiring. These are external motor parts, not PCB placements. Never connect battery to a motor output, encoder or signal pad. J18 pin 1 measures switched fused supply, pin 2 ground. It is a sense connection, not the charger supply.

J13 pin 1 takes regulated 5 V, pin 2 ground. Main J16 to ring J1 uses 1=5 V, 2=GND, 5=ring TX to main RX34, 6=main TX35 to ring RX0. Leave 3/4 empty. Each Teensy supplies its own 3.3 V rail. Do not parallel them. Isolate VIN/VUSB according to PJRC instructions before mixing USB and external power. Fit or remove modules with power off.

Each N6 camera uses its own regulated 5 V VIN branch with common ground. Mirror camera P4/TX goes to J14.3, P5/RX to J14.2, ground J14.1. Front camera P4/TX goes to ring J6.4, P5/RX to ring J6.3, ground ring J6.2. Leave ring J6.1 disconnected for the N6. Do not power a camera through the ring supply trace.

## New ports and limits

- J35 from square end has 1=3.3 V, 2=GND, 3=KICK_FIRE, 4=DRIVE_ENABLE permit, 5=CHARGE_ENABLE, 6=IO_INT expander output. Pins 3–6 are logic outputs. This is not a power or solenoid connector. Do not inject 5 V or charger voltage. Keep leads short. An external driver needs its own power fuse, energy control, fault handling and discharge path.
- J36 is a two-row direct wire grid. Columns run 1/2, 3/4, 5/6, 7/8, 9/10. Pins 1=3.3 V, 2=GND, 3–8=MCP GPIO2–7, 9=SDA, 10=SCL. Spares default to inputs. Use external buffered drivers for loads. An external kicker-ready signal could use GPIO2, with appropriate 3.3 V levels.
- J37 is 3.3 V, GND, SDA, SCL. It shares J15/J34's 100 kHz bus. Onboard addresses are GPIO 0x20 and temperature 0x48–0x4C. MinIMU uses 0x6A/6B and 0x1C/1E. Optional range mux uses 0x70. Keep the main 3.3 V external load within 100 mA total and each logic output load within 4 mA. Use an independently regulated auxiliary rail for larger sensor arrays, leaving the port power pin disconnected and sharing ground/data only. Do not parallel regulator outputs.
- If using multiple VL53L1X devices, isolate their duplicate 0x29 addresses with a mux, or assign addresses using individual shutdown controls. Do not also place a BNO055 at 0x29 on the same active bus.
- J38 uses standard four-wire fan order, GND, 5 V, tach, PWM. Use a 5 V fan <=100 mA such as NF-A4x10 5V PWM. Never use 12 V. Pin 13 drives an open collector and pin 36 receives tach through a resistor. J23 now restores STATE at pin 5 to GP7.
- J29/J30/J31 are meter connections for 5 V, main 3.3 V and switched sense input. J32 is auxiliary 5 V/GND. J33 is GND, VREF, actual enable, fault_n, battery ADC, heartbeat. Use high-impedance probes. Cover these points in the finished robot.

## Load matching firmware

Load firmware/MainControl/MainControl.hex on Teensy 4.1 and firmware/LineNode/LineNode.hex on Teensy 4.0. Both now use protocol version 5 with 68-byte frames. Mixing H and Revision 1 firmware prevents healthy communication. Mirror N6 uses OpenMV/main.py. An optional front N6 uses front.py copied onto that camera as main.py. Tune its example FRONT_ROI to include only the field. Its forwarded observations are available for diagnostics, but front-camera fusion into autonomous strategy is not implemented.

The supplied main HEX rejects MATCH. It permits commissioning jogs only. Kicker request and charger enable stay low. No USB command fires the kicker. A separate KickerBench image now tests one physically armed onboard pulse; use Actuation-guide.md. Any future autonomous firing must clear pending requests at every STOP and before enabling, verify readiness, coast the roller and enforce its own energy and pulse limits. The hardware one-shot prevents a sustained request from producing continuous FIRE, but its actual pulse width and behavior at permit transitions must be measured before connecting a driver.

## Logic-only checks

Use a current-limited source with the pack removed and motor leads disconnected. Check J29 near 5 V, J30 near 3.3 V, J33.2 near 1.10 V and J33.3 low in STOP. At 12 V on J18 expect J33.5 near 1.565 V. Stop on heat, unexpected current or rail sag.

Send check and temps on main USB at 115200 with newline. All five board sensors must be present and plausible. They are configured for 65 C low and 70 C high limits. They measure PCB temperature, not bridge junction temperature. Software checks identity, limits, freshness and GPIO direction. A bus or expander reset can require a power cycle and inspection. Do not bypass missing sensors.

With local RUN open, fan 40 through fan 100 selects fan duty. Unhealthy or >=55 C readings command full fan speed in software. Reset also leaves the fan control open for full speed. The Teensy's pin-13 LED now follows the fan signal and is not a mode indicator.

Wire referee OUT1 through the isolated second master pole to J17.2, ground J17.1. Wire local RUN across J20. Opening either permission path must inhibit the drive. J21 open selects primary, grounded selects support. Break-beam J22 is 3.3 V, output, GND and should read low when blocked.

## Calibration

- Keep the gyro stationary during its initial 128-sample bias estimate. Use imu and yaw. The optional BNO055 driver and opt-in compass fusion are implemented; follow Integration-guide.md for installed calibration and interference acceptance.
- At actual floor height, send line green, then line white, then line save from main USB. Confirm acknowledgments and healthy masks. Ring USB g/w/s/?/r/h provides local calibration, raw readings and hit/stuck masks. Bit 0 is Q1 and bit 63 Q64.
- Tune camera thresholds and mask in the field lighting. Send center X Y, put the ball ahead and send front, then put it to the right and send right. The separate diagnostic command is frontcam. Inspect vision for mirror camera data.
- Determine four wheel signs using sign N D E, with N=1..4 and D/E each +1 or -1. Save only after four signs and optics calibration. H main settings do not load in Revision 1. Recalibrate both robots separately.
- Wheel channels M1–4 correspond to shaft azimuths -135, -45, +45, +135 degrees from body +X. Their positive rolling tangents are -45, +45, +135, -135 degrees. Revision 1 assumes nominal 38 mm wheels and 500 counts per gearbox output turn. Measure loaded circumference and verify 0.238761 mm/count.
- The roller's positive direction must draw the ball back/down. Use jog 5 to prove motor and encoder signs, then roller sign D E and roller rpm N at STOP. Signs are volatile each boot. Follow Actuation-guide.md for closed-loop acceptance, coasting and capture geometry.

## Lifted motor checks

Power all five separately fused VM branches when enabling the common sleep signal. Leave all motor outputs disconnected except the one under test. Powering only one VM branch can produce an undervoltage fault from another bridge when the common enable wakes them.

With RUN open, send jog N. Within five seconds, PLAY requests one 28/255 duty pulse. The controller first holds all PWM low through a 3 ms wake interval, then checks fault_n before applying PWM. The actual motor pulse lasts at most 100 ms plus loop latency. Starts must be at least ten seconds apart. Open RUN after each pulse. bench cancels a pending jog and inhibits motion. Current/stall trips remain latched until inspection and power cycle on the supplied image.

Use an absorbing source for braking tests. An ordinary supply can rise when back-driven. Scope each VM, actual enable and heartbeat. Investigate a VM peak reaching 22 V. The five TVS clamps have pulse ratings and cannot absorb continuous regeneration. Check repeated-start temperature, ripple, currents, actual current limiting and fuse behavior. Verify the shared fault line, local STOP, referee STOP, master switch and heartbeat loss. Do not deliberately short outputs or reverse live power.

Only after measured acceptance should the team review a rebuild with THEBUS_VALIDATED_DRIVE=1 and test the retained match logic. Verify gyro drift, optics, ball search/scoring, line recovery, stopping distance, radio behavior and full-field rules separately. A PCB fabrication release does not establish those results.

The SN74LVC1G123 is retriggerable: repeated triggers can extend FIRE. It is a pulse shaper, not an independent maximum-energy safeguard. An external kicker driver must enforce energy/pulse limits and safe discharge itself.


## Integrated compute acceptance

Integration-guide.md covers the added main circuitry and supersedes the former companion wiring. Start with main/ring commissioning, then U17/U18 rails with J41 open, module supports and U19, power-off isolation/UART enable, compute ports, sensors and dummy-load daughterboard controls. Existing main ports remain; J23 adds STATE at pin 5. J36 GP2/GP3/GP4/GP7 are reserved; only GP5/GP6 remain spare. Main R19 has moved for encoder solder access. Line calibration/protocol remains unchanged; main firmware now requires roller sign commissioning.

## Onboard kicker and closed-loop roller

Follow [Actuation-guide.md](Actuation-guide.md) and the added Bench-record fields. J48 takes a separate 2 A fused protected switched 3S feed; J49 is coil output, J50 independent ARM, J51 scope probes. GP3/GP4 are no longer spare. MainControl.hex never fires; KickerBench.hex is a separate fixture image requiring all five motor output pairs disconnected. Do not use old firmware on U9 PWM-mode hardware. The nominal current-mirror gain is 450 microampere/A, with nominal wheel/kicker chopping 0.982 A and roller 2.020 A. Re-measure limits on each real board.

## Finished mechanism acceptance

Follow [Mechanism-guide.md](Mechanism-guide.md) for the new carrier,48 mm lower and42 mm upper supports, roller/guide/linkage manufacture and cable lanes. Complete manual free-motion/return checks before fitting coil power. Mechanical-checks.json and Tension-checks.json record digital sampling only. Both robot bench records remain blank.
