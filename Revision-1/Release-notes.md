# Revision 1 — ball actuation update, December 16, 2026

Adds a protected 9.52 V low-voltage solenoid kicker power stage, non-retriggerable pulse/BUSY logic, manual ARM and diagnostic ports J48–J51. Adafruit #413 is provisional; force, stroke and kick performance require real tests. Adds independent coasting and encoder-regulated dribbler control using the existing #4841. The U9 mode connection changes; matching rebuilt firmware is mandatory. Separate KickerBench firmware never drives motors and permits one physically armed test. MainControl still locks MATCH and never fires.

Main 180 fitted parts, line 193; 746 placements for two robots. New manufacturing files, workbook, 44-page main schematic and mechanical studies are generated together. Line PCB/HEX remain unchanged. Two custom PCBs per robot, integrated CM5 factory carrier/module supports retained. Prior installed files are archived outside the sole release directory.

Use Actuation-guide.md, Order-guide.md and Review.md. Digital checks support a first article only; production, autonomous actuation, complete mechanism fit and competition acceptance remain untested.
