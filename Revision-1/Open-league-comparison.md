# Open/Vision robot comparison
Checked December 8, 2026. These are public team descriptions, not independent performance measurements or templates to copy without attribution. Hardware count does not establish reliability or rules compliance.

| Published example | Documented approach | Implication for TheBus Revision 1 |
|---|---|---|
| [Team Gloves 2025 software](https://github.com/mango-milkshake/RCJ-Soccer-Open-2025) | Two OpenMV H7 cameras, LiDAR/IMU localization, distributed controllers and DRV8245 motor control. Their planned six ToF sensors were not ultimately used because of accuracy and implementation time. | Revision 1 has simultaneous mirror/front UART paths and optional range interfaces. Front strategy fusion and localization remain work; adding sensors alone does not solve either. |
| [Raffles Singapore 2024 robot](https://github.com/chamburr/soccer) | Four ToF units, magnetometer IMU, OpenMV camera, four motors and light sensors. Dedicated sensor-fusion controller. Team explicitly reports no kicker or dribbler. | Revision 1 already includes a dribbler, 64 line channels and accessible magnetometer. Its main competitive gap is validated fusion/localization and field behavior, not a compulsory kicker. |
| [LNX Team 1 history](https://lnxrobots.github.io/team/team-1/) | Their documented 2023 build used Pi 4 plus Teensy 4.1, forward camera, BNO055, VNH5019 and discrete line optics; later builds retain multiprocessing vision/control. | Revision 1 deliberately uses N6 processing. The integrated main now mounts a CM5-NANO-B and adds optional BNO055 NDOF/gyro correction. Installed magnetic calibration and fusion acceptance remain. |

No required interface is inferred solely from a competitor. The supplied hardware capability table distinguishes available ports from implemented algorithms. A powered kicker is optional and requires separate current/energy hardware; main J46 provides fused 3S/control to an external driver, with no coil/energy circuitry. Installed compass calibration/fusion acceptance, floor localization, field-tested boundary recovery, complete mechanical inspection and endurance are the largest remaining development tasks.

Current rules are linked in Rules-check.md. Published 2023–2025 robots are historical engineering examples; their older compliance assumptions must not replace the event's 2027 rules.

## Dribbling and kicking references checked December 16

| Team primary source | Reported design | Revision 1 decision / limit |
|---|---|---|
| [HIKARI 2025 Open](https://github.com/robocup-junior/rcj-soccer-tdp-2025/blob/master/md_out/HIKARI.md) | Four drive motors plus dribbler; compact roller, heat-resistant ABS mechanisms, flat kick plate | Retain fifth motor; compliant compact intake and flat plate study. Their geometry/performance is not transferred. |
| [TS 2026 Vision](https://github.com/robocup-junior/rcj-soccer-tdp-2026/blob/main/md_out/TS.md) | Compliant cast-silicone cylinder to absorb bounce; centering catch zone; separate dribbler transmission | Bearing-supported silicone drum and belt, encoder speed regulation and independent coast. Our 1:1 ratio differs; test ball retention. Their overdriven solenoid circuit is not reproduced. |

See Actuation-guide.md for exact hardware, sources, candidate geometry and remaining physical tests. These TDPs are team reports, not a measured benchmark of our robot.
