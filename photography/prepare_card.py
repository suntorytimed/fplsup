"""Generate a local STILL diagnostic candidate for the verified Preview 12 HDR card."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from usb.modules import validate_fpm

CARD = 'fbfbac504385b9d929e5a22e0fa9f5a53f14ab3b7b2020b70476e4671faf22de'
ORIGINAL = '7f0d3eabf7a3e707c1269de97935faae58eb8b02e9f2d08b9ad52ab2106a51dc'
SCORE = 'e3ba28d9ae1b9d56e7283657b90226704d45524dfbc22d7e30957fca432220ff'


def prepare(card, original, score):
    for data, digest in ((card,CARD), (original,ORIGINAL), (score,SCORE)):
        if sha256(data).hexdigest() != digest:
            raise ValueError('Unrecognized build or card. No output generated.')
    if card.count(original) != 1:
        raise ValueError('Expected exactly one original capture module')
    offset = card.index(original)
    version, length, count = validate_fpm(score)
    pad = len(original)-len(score)
    if version != 1 or pad < 0 or pad%4:
        raise ValueError('Module does not fit')
    # The resident binds the full byte extent. Extend the image with zero
    # bytes after all sections, preserving the original relocation records.
    module = bytearray(score[:32+length] + bytes(pad) + score[32+length:])
    struct.pack_into('<I', module, 12, length+pad)
    if validate_fpm(module) != (1,length+pad,count):
        raise ValueError('Invalid packaged module')
    diag = 32 + struct.unpack_from('<I',module,24)[0]
    if module[diag+120:diag+124]!=b'FZM6' or module[diag+128:diag+136]!=b'GEO1\x04\0\0\0':
        raise ValueError('Incompatible report layout')
    return card[:offset]+module+card[offset+len(original):]


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('card','original','score','output'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    candidate = prepare(args.card.read_bytes(), args.original.read_bytes(), args.score.read_bytes())
    with args.output.open('xb') as f:
        f.write(candidate)
    print(sha256(candidate).hexdigest())
