# Rules check — December 17, 2026

The [official Soccer draft](https://robocup-junior.github.io/soccer-rules/2027-soccer-draft-rules/rules.html), dated December 2, remains a **2027 draft**. Confirm local event variations. The [2027 General Rules](https://junior.robocup.org/robocupjunior-general-rules/) also apply.

| Inspection item | Revision 1 acceptance |
|---|---|
| Vision cylinder and height: 180 mm each | Integrated main outline radius 78 mm; simplified electronics top approximately 164.15 mm. Modeled moving mechanisms and new coil/motor cable lanes are checked digitally; whole robot, optics, ports, battery and all installed cables still need physical measurement. |
| Capture depth <=15 mm; ball accessible | Plain backspin drum allowed by draft exception; the exported full-extension envelope calculation in checks/Mechanical-checks.json is not a physical inspection. Verify all actual parts by straightedge/convex hull, extended and retracted. |
| Handle: 50 mm clear hand space | Handle needs mechanical design/measurement; exceeding height cannot support electronics. |
| Visible white top marker >=40 mm diameter | Add and inspect marker above the final assembly. |
| Referee module at international events | Main start/stop interface retained. Fit module with >=10 mm inset/protection and prove STOP. |
| Autonomous control | Commissioning HEX locks MATCH; finish field qualification before competition. |
| Kicker inspection | Low-voltage onboard driver now supplied. Qualify actual maximum kick against the draft 100 cm vertical-ball test; no physical result yet. |

Compass and OTOS improve capability; neither is a compulsory sensor. Bench success does not establish competition compliance.

The draft permits a backspin drum exception to the static ball-access test, while maintaining the 15 mm capture rule. Inspect full mechanism extension within the 180 mm cylinder and height; target 177 mm diameter where possible for margin. The kicker measurement appendix is marked a trial draft method. Event interpretation may change.

Engineering assistance includes OpenAI Codex for design/review/code and public team TDP references credited in Actuation-guide.md. Students must review, understand and be able to explain the submitted design and disclose assistance as the draft requires. No document has been submitted externally.

Current mechanical authority: [Mechanism-guide.md](Mechanism-guide.md). Stack: ring48 / carrier2 / upper42 mm; main underside Z96.55 mm; tray underside Z123.15 mm. All physical acceptance remains unperformed.
