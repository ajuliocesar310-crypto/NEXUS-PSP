#!/usr/bin/env python3
"""Create and verify an installation ZIP from a successfully built EBOOT."""
import sys
import zipfile
from pathlib import Path

eboot = Path(sys.argv[1] if len(sys.argv) > 1 else 'EBOOT.PBP')
archive = Path(sys.argv[2] if len(sys.argv) > 2 else 'NexusPSP.zip')
data = eboot.read_bytes()
if data[:4] != b'\0PBP':
    raise SystemExit('EBOOT.PBP is not a PBP file')
with zipfile.ZipFile(archive, 'w', compression=zipfile.ZIP_DEFLATED) as z:
    z.writestr('NEXUSPSP/EBOOT.PBP', data)
with zipfile.ZipFile(archive) as z:
    if z.namelist() != ['NEXUSPSP/EBOOT.PBP'] or z.testzip() or z.read(z.namelist()[0]) != data:
        raise SystemExit('Invalid installation archive')
print(f'{archive}: NEXUSPSP/EBOOT.PBP verified ({len(data)} bytes)')
