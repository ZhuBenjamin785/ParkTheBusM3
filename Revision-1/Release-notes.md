# Revision 1 — companion restoration, December 9, 2026

Revision 1 remains the sole current release. The approved compute-expansion companion restores the legacy compute ports and controls through a factory CM5-NANO-B, dedicated power regulators and switch, powered daughterboard port, radio STATE and independent UART. BNO055 and OTOS hardware and optional acquisition/calibration firmware are added. OTOS has a separate 3.0 V LDO and isolated I2C branch.

Main and line PCB source files are byte-identical to the prior Revision 1. Motor/encoder pin assignments, five bridges, 64 ring sensors, camera UARTs, line protocol and calibration signature are retained. Optional navigation defaults off; supplied commissioning firmware keeps MATCH and kicker firing locked.

Manufacturing files, installed-envelope study, BOM/workbook and guides include all three boards. Review.md records digital checks, substitutions, limitations and first-article acceptance. No physical test, purchase or order was performed. Earlier revisions remain in Git history and the external archive; original 2026 references are unchanged.

The final U5 UART-buffer correction supersedes intermediate commit fb588b6. Inputs are pins 2/5 and corresponding outputs 6/3. Only use the complete corrected package with this note and its matching SHA256SUMS.
