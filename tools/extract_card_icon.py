"""Generate the save icon initializers from the verified local executable."""
from hashlib import sha256
from pathlib import Path
import struct
import sys


def extract(image):
    expected = Path('docs/rev1_build_inputs.sha256').read_text().split()[0]
    if sha256(image).hexdigest() != expected:
        raise ValueError('expected SCUS_942.49 from US Rev 1')
    palette = struct.unpack_from('<16H', image, 0x70494)
    frames = image[0x704B4:0x70634]
    lines = ['const u16 saveCardPalette[16] = {' + ', '.join(map(str, palette)) + '};',
             'const u8 saveCardFrames[3][16][8] = {']
    for offset in range(0, len(frames), 128):
        lines.append('    {')
        for row in range(offset, offset + 128, 8):
            lines.append('        {' + ', '.join(map(str, frames[row:row+8])) + '},')
        lines.append('    },')
    return '\n'.join(lines) + '\n};\n'


if __name__ == '__main__':
    Path(sys.argv[2]).write_text(extract(Path(sys.argv[1]).read_bytes()))
