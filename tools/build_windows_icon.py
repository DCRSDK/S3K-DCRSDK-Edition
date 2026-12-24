"""Regenerate the Windows ICO from the supplied pixel artwork without smoothing."""
from pathlib import Path
from io import BytesIO
import struct
from PIL import Image

folder = Path(__file__).resolve().parents[1] / 'platform/win32'
source = Image.open(folder / 'dcrsdk-icon.png').convert('RGBA')
sizes = (16, 24, 32, 48, 64, 128, 256)
payloads = []
for size in sizes:
    stream = BytesIO()
    source.resize((size, size), Image.Resampling.NEAREST).save(stream, format='PNG')
    payloads.append(stream.getvalue())
offset = 6 + 16 * len(sizes)
data = bytearray(struct.pack('<HHH', 0, 1, len(sizes)))
for size, payload in zip(sizes, payloads):
    data.extend(struct.pack('<BBBBHHII', size % 256, size % 256, 0, 0, 1, 32,
                            len(payload), offset))
    offset += len(payload)
for payload in payloads:
    data.extend(payload)
(folder / 'dcrsdk.ico').write_bytes(data)
print('Generated Windows icon: 16, 24, 32, 48, 64, 128 and 256 pixels')
