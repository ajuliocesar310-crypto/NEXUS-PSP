#!/usr/bin/env python3
"""Check PBP header offsets and the embedded PSF and PSP executable signatures."""
import struct
import sys
from pathlib import Path

path = Path(sys.argv[1])
data = path.read_bytes()
if len(data) < 40 or data[:4] != b'\0PBP':
    raise SystemExit('Invalid PBP header')
version, *offsets = struct.unpack_from('<9I', data, 4)
if offsets[0] < 40 or offsets != sorted(offsets) or offsets[-1] > len(data):
    raise SystemExit('Invalid PBP offsets')
if data[offsets[0]:offsets[0] + 4] != b'\0PSF':
    raise SystemExit('Missing PARAM.SFO')
if offsets[6] >= offsets[7] or data[offsets[6]:offsets[6] + 4] not in (b'\x7fELF', b'~PSP'):
    raise SystemExit('Missing PSP executable')
print(f'PBP valid: version 0x{version:08x}, {len(data)} bytes')
