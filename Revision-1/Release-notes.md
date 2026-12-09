# Revision 1 — integrated compute update, December 9, 2026

The compute support circuitry is merged into a 156 mm main-control PCB; the standalone companion PCB is removed. The factory CM5-NANO-B, CM5 and regulators mount on independent insulating supports above main. The ring remains unchanged. The package has two custom PCBs, with 128/193 fitted parts per robot.

Original main motor/encoder/control assignments and routes remain except the local reset pull-up repair: R19 moves away from the roller encoder solder row and two obsolete IO_RESET tail segments are replaced. Ground planes extend to the enlarged outline. J23 adds pin 5 STATE. Main-to-companion jumpers become copper.

The corrected TI UART pinout is retained. Q3/R46/R47 additionally disable UART outputs with REG_5V off during USB service, and R48 limits output current. Local inactive control bias and 3.0 V OTOS supply remain. Firmware/HEX, protocol and calibration formats are unchanged from 30b5e76.

Use this complete integrated package and its SHA256SUMS; do not mix earlier main fabrication files or companion guides. Earlier versions and original references are preserved in history/archive. Digital checks do not establish physical operation or full legacy equivalence. Supplied MATCH and kicker firing remain locked.
