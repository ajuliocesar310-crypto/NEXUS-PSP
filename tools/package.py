#!/usr/bin/env python3
"""Create and verify an installation ZIP from a successfully built EBOOT."""
import sys
import zipfile
from pathlib import Path

eboot = Path(sys.argv[1] if len(sys.argv) > 1 else 'EBOOT.PBP')
archive = Path(sys.argv[2] if len(sys.argv) > 2 else 'NexusPSP.zip')
files = {'NEXUSPSP/EBOOT.PBP': eboot.read_bytes(),
         'NEXUSPSP/ca-bundle.pem': Path('assets/ca-bundle.pem').read_bytes()}
if files['NEXUSPSP/EBOOT.PBP'][:4] != b'\0PBP':
    raise SystemExit('EBOOT.PBP is not a PBP file')
if b'-----BEGIN CERTIFICATE-----' not in files['NEXUSPSP/ca-bundle.pem']:
    raise SystemExit('Missing CA certificates')
with zipfile.ZipFile(archive, 'w', compression=zipfile.ZIP_DEFLATED) as z:
    for name, data in files.items():
        z.writestr(name, data)
with zipfile.ZipFile(archive) as z:
    if set(z.namelist()) != set(files) or z.testzip() or any(z.read(name) != data for name, data in files.items()):
        raise SystemExit('Invalid installation archive')
print(f'{archive}: EBOOT.PBP and CA bundle verified')
