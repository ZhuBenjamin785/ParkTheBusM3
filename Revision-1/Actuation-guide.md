# Kicker and dribbler — Revision 1, 16 December 2026

This release adds a low-voltage kicker power stage to the integrated main PCB and upgrades the existing Pololu #4841 dribbler circuit. There are still two custom PCBs per robot. The ring is unchanged. **Use this PCB and its matching firmware together:** U9 now uses PWM mode so the roller can coast while the wheels remain enabled. Old PH/EN roller firmware is incompatible.

The electrical files support a first article. No fabricated board, solenoid stroke, ball retention, kicking distance, or mechanism fit has been physically tested. Automatic firing remains absent from the competition firmware. Read the bench procedure before loading the separate KickerBench image.

## What the team references changed

[HIKARI's 2025 Open TDP](https://github.com/robocup-junior/rcj-soccer-tdp-2025/blob/master/md_out/HIKARI.md) describes four drive motors plus a dribbler, a smaller roller for packaging, heat-resistant ABS mechanisms, and a flat kicking plate. [TS's 2026 Vision TDP](https://github.com/robocup-junior/rcj-soccer-tdp-2026/blob/main/md_out/TS.md) describes a compliant cast-silicone cylinder that absorbs incoming-ball bounce and a catch zone that centers the ball. These are reported design choices, not independent performance tests. We use their principles of compliance, compact packaging and ball centering. Their voltages, transmission ratios and performance do not transfer to this robot.

Our starting mechanism is a plain 48 mm-long, 16 mm-OD silicone drum, about Shore A 20–30, on a bearing-supported 6 mm shaft. A 1:1 belt keeps the motor out of the ball path and avoids applying impact load directly to its gearbox. This is a dimensioned packaging study, not a production-ready bracket assembly. Actual pulleys, belt tension, brackets, shaft retention and plunger adapter need measured parts.

## Dribbler wiring and control

| Connection | Purpose |
|---|---|
| J28.1 / .2 | Independently fused motor VM positive / GND; proposed 5 A harness fuse |
| J7.1 / .2 | Motor A / B only; never connect battery here |
| J12.1 / .2 / .3 / .4 | Encoder 5 V / GND / A / B; buffered to Teensy 30 / 31 |
| J22 | Break-beam 3.3 V / signal / GND; LOW means blocked |
| Teensy 6 / 11 | U9 IN1 / IN2, both PWM-capable; both LOW gives coast |

U9.16 PMODE is now 3.3 V. Positive command uses PWM on pin 6 with pin 11 LOW; negative command uses pin 6 LOW and PWM on pin 11. STOP, startup and wake explicitly clear both pins. The other four bridges retain PH/EN mode. A redundant original PMODE ground branch and its obsolete diagonal were removed; other baseline copper and all baseline vias remain. Hardware sleep and current limiting remain in effect.

[Pololu #4841](https://www.pololu.com/product/4841) specifies 48 quadrature counts per motor revolution, counting both edges of both channels. With its nominal 4.4 ratio this is **211.2 counts per output revolution**, not 844.8. The nominal unloaded motor speed is 2200 rpm at 12 V. The firmware requests 600 rpm initially, accepts 150–1000 rpm, ramps at 1200 rpm/s and caps duty at 96/255. These conservative starting limits need ball-load tuning. Current-chop nominal values using the DRV8874's 450 microampere/A gain are 0.982 A for each wheel and 2.020 A for the roller; tolerances and thermal performance remain unmeasured.

At STOP, send `roller sign D E`, where D and E are each `1` or `-1`, after proving which motor direction draws the ball back/down and which encoder sign is positive in that direction. Send `roller rpm 600` and `roller` for diagnostics. Roller signs are deliberately volatile and must be commissioned each boot. The supplied MainControl HEX still locks MATCH; lifted `jog 5` is the bounded open-loop sign check, not a closed-loop retention test. A reviewed THEBUS_VALIDATED_DRIVE build is needed for field testing after the acceptance record is complete.

The controller latches a fault for opposite encoder motion, implausible speed, invalid battery voltage, updates older than 50 ms, or speed remaining below half the ramped target for 400 ms after ramp exceeds 100 rpm. Check encoder disconnect and partial-jam cases with a current-limited fixture. Inspect and power-cycle after a fault. The beam is a possession input; a stuck beam must not cause an automatic kick. Optical aiming and capture performance remain installation tasks.

## Onboard kicker connections

The provisional actuator is [Adafruit #413](https://www.adafruit.com/product/413), a nominal 12 V large push-pull solenoid with a published 9–12 V operating range, approximately 12 ohm coil and 10 mm stroke. It was selected because the team has no solenoid. Its listed 6 N force at 12 V does not establish force at this board's voltage, dynamic impact, or kicking distance. This is a low-energy prototype, not a claimed long-range competition kicker.

| Port, square end first | Wiring |
|---|---|
| J48.1 / .2 | KS_PACK / GND: separate **2 A fused**, protected, master-switched 3S branch and paired return |
| J49.1 / .2 | Coil A / B: solenoid only; diode fixes polarity, do not reverse or feed battery |
| J50.1 / .2 | 3.3 V / ARM input: separate maintained dry-contact switch, initially open |
| J51.1 / .2 / .3 / .4 | GND / current-proportional voltage / READY / active-low FAULT; high-impedance probes only |

Feed J48 downstream of the specified pack fuse, Pololu #5386 reverse protector and DC master switch. Never use J18 as a power source. Use short paired feed/return and coil leads, strain relief and insulated joints. J50 carries logic, not coil current; use contacts suitable for low current. Opening ARM disables the buck and driver sleep independently of the I2C latch. D14 indicates voltage remaining on the kicker rail; it is not a READY indicator or a safe-to-touch proof.

J35 and J45–J47 remain the legacy **external-driver** interface. Do not attach external driver hardware or supply J45 while commissioning the onboard driver: GP0/GP1 requests are shared. The old U16 is a retriggerable pulse shaper; its external FIRE path does not inherit the onboard non-retriggerable timing/current limit. Any future external energy board requires separate qualification. GP2 remains its READY input. GP3/GP4 are now reserved for onboard READY/FAULT, GP5/GP6 remain spare, GP7 is radio STATE. Do not drive GP3/GP4 through J36.

## Electrical limits and independent checks

U25 TPS54202 steps 3S down to nominal **9.52 V**, with R49=107k and R50=7k15. Using 0.581–0.611 V feedback-reference limits and both 1% resistor corners gives approximately **9.104–9.939 V**, above the selected solenoid's 9 V lower limit and below D11's 10 V stand-off. The original 100k top resistor was rejected because its minimum fell below 9 V. The rail name KS_9V is retained. Input dropout at a low/depleted battery is not covered by the set-point calculation; KickerBench requires pack >=10.65 V and monitors actual READY.

U33's 187k/10k sense divider gives a nominal approximately 7.98 V READY threshold. Its worst high threshold, allowing the specified sense reference and 1% resistors, remains below the minimum regulated rail. This reports rail presence and ARM permission, not capacitor energy, coil stroke or ball presence. CT is open for the default approximately 20 ms reset-release delay. Scope startup and ripple before connecting the solenoid.

U26 is a sixth DRV8874PWPR, dedicated to the coil. PH=3.3 V, PMODE=GND; OUT1 sources Coil A and OUT2 sinks Coil B. D12 SS24 cathode is at Coil A and anode at Coil B. D13 SMBJ13A clamps the input; D11 SMBJ10A clamps the output; both stripes face their positive rails. Coil flyback, braking and input lead overshoot require scope measurements; TVS pulse ratings are not continuous dissipation ratings.

The 2k49 IPROPI resistor with nominal 1.1 V VREF sets about **0.982 A** hardware current chop. J51.2 nominal scale is **1.1205 V/A**; no Teensy ADC is assigned to it. Include VREF, resistor and current-mirror tolerances when accepting measurements. At 9.52 V and 12 ohm, a simple DC coil estimate is 0.793 A; inductance, temperature, the plunger and driver decay mode change the waveform. Do not substitute a lower-resistance coil without redesign/requalification.

U27/U28 are **LTC6993-1 rising-edge, non-retriggerable** timers; do not substitute the retriggerable -2. Nominal windows are 49.480 ms (604k, divider 4096) and 1.00139 s (191k, divider 262144), with 0.1% SET resistors. A D flip-flop samples NOT_BUSY on the raw FIRE edge. Its asynchronous clear is held until ARM, charge-enable, drive-permission and rail READY agree. Series logic requires ACCEPT, short pulse and BUSY. Held-high FIRE at startup or ARM does not create a new edge. Requests during BUSY cannot extend a normal pulse; they can truncate it. Normal hardware timing is about 49.5 ms per >=1 s interval; allow approximately ±3.1% for conservative timing screening and measure both boards.

R51=2k2 discharges the output rail. Nominal 144 microfarads stores about **6.5 mJ** at 9.52 V; capacitor tolerance, ceramic DC bias, wire capacitance and diode behavior affect the real discharge. With +20% capacitance and +1% bleeder resistance, the simple RC estimate is under 0.9 s to 1 V. Check with a meter after opening ARM and removing pack; wait for <1 V before handling coil connections. The indicator is supplementary.

These interlocks do not establish single-fault safety. A failed power transistor, shorted gate, changed timing component, wrong assembly or regenerative source can defeat assumptions. There is no qualified coil thermal cutoff fitted. Keep master disconnect accessible, use a restrained test fixture and do not leave an armed coil unattended. Coil temperature and repeated-pulse current must be measured before unrestricted use. The buck inductor is Bourns SRP7050TA-220M (22 microhenries); its 2.5 A RMS / 5.5 A saturation ratings exceed the nominal low-duty coil load, but buck current-limit corners, ripple and thermal margin still require measurement.

## Staged kicker bench procedure

1. Finish the logic, current-reference and five original motor-stage acceptance in Build-and-test.md. Disconnect **all five motor A/B pairs**, including J7; leave all five separately fused VM inputs powered when the shared sleep line is tested. Leave legacy J45–J47 external hardware disconnected. ARM and local RUN start open. Restrain the solenoid and keep hands away from its plunger and plate.
2. With pack removed, inspect U25 DDC land pattern, U26 exposed pad, U27/U28 exact suffix, U29 pin 1, diode/can polarity and all new bypass joints. Input/output isolation, ARM pulldown, GP1 pulldown and discharge resistance must agree with the netlist. Use a current-limited bench source and dummy load for initial regulator checks; do not connect the real coil first.
3. Load **firmware/KickerBench/KickerBench.hex on main Teensy only**. Line firmware is irrelevant to this fixture image. USB commands are `status`, `test`, `off`; newline at 115200. It never commands motor PWM. `test` is accepted only during STOP, creates a five-second request window and permits at most one rising FIRE edge. Use STOP between tests; software enforces ten seconds between starts. firmware/MainControl/MainControl.hex has no firing command and always clears GP0/GP1.
4. Scope KS_PACK, output rail, J51 READY/current/fault, KS_PWM and coil differential voltage. Request `test`, then close physical ARM and assert PLAY within five seconds. There is a 3 ms motor-gate wake, rail/READY wait, one 3 ms request, and shutdown approximately 80 ms later. No READY within 500 ms, health/I2C/fault/STOP/deadline failure must abort. Observe one approximately 49.5 ms coil pulse. Perform these tests with the dummy load before the solenoid.
5. Prove ARM-off, referee STOP, local STOP, master-off, lost heartbeat, interrupted I2C and held-high/rapid FIRE behavior using an instrumented logic fixture. Do not short outputs or inject battery into logic. Repeated raw triggers must not extend a normal pulse; verify the >=~0.97 s BUSY window. Software test interval remains ten seconds. No surprise pulse may occur on any power-up/down order or permit transition.
6. Remove power, measure rail <1 V, fit the actual restrained solenoid, repeat one pulse and record current, stroke, decay, input overshoot and temperature. Abort on unexpected current, heat, current chopping inconsistent with the reference, input approaching 22 V, or output above its calculated limit. Adjusting pulse width or replacing a solenoid requires review and new evidence.
7. Mechanically prove return/reset, no ball trapping, and separation from roller, belt, floor, wiring and electronics. Only then test a ball in an enclosed low-speed fixture. Use the official draft inspection procedure for vertical kick height and repeat with both robots and the event ball. Do not infer compliance or useful scoring distance from the voltage alone.

## Mechanical study and remaining acceptance

`cad/ball-actuation-study.step` contains simplified roller, shaft, bearings, motor, pulleys, solenoid and fully extended flat plate. `cad/drive-layout-study.step` adds these to the PCB/drive studies. `cad/roller-core-study.step` is a 10 mm round core with a 6.15 mm round bore; shaft flats/retention, mold and supports still need machining design. All coordinates use body +X forward, +Y left, Z from the floor. The ring-to-carrier support becomes **48 mm** (2 mm taller than the former stack); use the new front-relieved carrier, not the old carrier.

The starting roller center is X=73.2 mm, Z=34 mm. A 42.7 mm study ball at X=99.2 mm gives approximately 0.4 mm nominal compliant interference. The 16T/16T GT2 120 mm belt uses a 44 mm center distance; motor axis is parallel to the roller. Require flange OD <=13 mm and verify actual hub width/bore, motor shaft engagement and bearing bracket thickness before purchase. The solenoid study box is 39.5 x 25 x 29 mm with a 10 mm plate stroke. **This first box placement intersects a drive-motor envelope (CAD separation 0 mm) and is rejected for installation.** Use the solenoid as a restrained bench actuator only until mount/linkage or drive packaging is redesigned. Attachment and return-spring behavior are not qualified.

The extended plate front is X=87.2 mm, width 30 mm; its corner radius is approximately 88.5 mm. This is close to the 90 mm inspection radius and requires actual tolerance review. The simplified nominal ball capture calculation is 9.35 mm; the official straightedge/convex-hull method must use **all actual robot parts**, both extended and retracted. A CAD number alone is not a capture test. Use a 177 mm design target where possible to preserve the draft's suggested margin.

Before a future autonomous kick, coast the roller to release the ball, verify possession/aiming and restart only after a tested delay or ball departure. This sequencing is not implemented as automatic firing in MainControl. Field work includes retention during turns/reversals, receiving bounce, sideways escape, release consistency, loaded RPM/current, mechanical jam recovery, roller wear, carpet/beam alignment and camera occlusion. Record every acceptance separately for both robots.

Sources: [DRV8874](https://www.ti.com/lit/ds/symlink/drv8874.pdf), [TPS54202](https://www.ti.com/lit/ds/symlink/tps54202.pdf), [TPS3808](https://www.ti.com/lit/ds/symlink/tps3808.pdf), [LTC6993 variants](https://www.analog.com/media/en/technical-documentation/data-sheets/ltc6993-6993-1-6993-2-6993-3-6993-4.pdf), [Bourns inductor](https://www.bourns.com/docs/Product-Datasheets/SRP7050TA.pdf), [PJRC PWM](https://www.pjrc.com/teensy/td_pulse.html), and [official December 2, 2026 draft](https://robocup-junior.github.io/soccer-rules/2027-soccer-draft-rules/rules.html), checked December 16. Rules remain draft: confirm event-specific requirements.
