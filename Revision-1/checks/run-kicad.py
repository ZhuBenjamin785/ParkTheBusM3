"""Read-only KiCad CLI checks; requires KiCad 10 on PATH or KICAD_CLI.

Reports are written to a temporary directory. Delivered CAD is never saved or
refilled by this checker. Open the board and explicitly refill after edits.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import os
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
cli = os.environ.get('KICAD_CLI') or shutil.which('kicad-cli')
if not cli:
    candidate = Path('/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli')
    cli = str(candidate) if candidate.exists() else None
if not cli:
    raise SystemExit('Set KICAD_CLI to the KiCad 10 CLI executable.')
with TemporaryDirectory() as temp:
    for name in ['main-control', 'line-ring', 'compute-expansion']:
        for kind, check, extension, extra in [
            ('pcb', 'drc', 'kicad_pcb', ['--schematic-parity']),
            ('sch', 'erc', 'kicad_sch', []),
        ]:
            out = Path(temp) / f'{name}-{check}.json'
            subprocess.run([cli, kind, check, *extra, '--format', 'json',
                            '-o', str(out), str(root / 'pcbs' / name / f'{name}.{extension}')], check=True)
            data = json.loads(out.read_text())
            issues = data.get('violations', []) + data.get('unconnected_items', []) + data.get('schematic_parity', [])
            issues += [v for sheet in data.get('sheets', []) for v in sheet['violations']]
            if issues:
                raise SystemExit(f'{name} {check}: {len(issues)} issues')
            print(f'{name} {check}: passed configured checks')
