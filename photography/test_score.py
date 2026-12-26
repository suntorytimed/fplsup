"""Check the score reader with the resident diagnostic snapshot layout."""
from pathlib import Path
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from usb import modules

class Snapshot:
    def __init__(self, value, tag=b'PFS1', extension=192):
        self.data = bytearray(964+extension)
        self.data[:4] = b'ULG1'
        struct.pack_into('<4sIII4sIII4sI', self.data, 680, b'FHMD', 1, 0, 0,
                         b'GEO1', 4, 2, 0, tag, value)
        struct.pack_into('<I', self.data, 696+9*4, 13)
        struct.pack_into('<I', self.data, 960, 8)

    def exchange(self, command, payload=b''):
        base = 0x50000000
        if command == modules.CMD_SNAPSHOT:
            return struct.pack('<4sII', b'DIA1', 4, 1) + struct.pack('<II', base, len(self.data))*4
        assert command == modules.CMD_READ_WINDOW
        addr, n = struct.unpack('<II', payload)
        return payload + self.data[addr-base:addr-base+n]

assert modules.still_score_report(Snapshot(2048)) == {
    'filename': 'SDIM0013.JPG', 'publication': 8, 'center_sharpness': .5}
assert modules.still_score_report(Snapshot(65535, extension=0))['center_sharpness'] is None
try:
    modules.still_score_report(Snapshot(0, b'NONE'))
except RuntimeError:
    pass
else:
    raise AssertionError('stock diagnostic accepted')
print('PASS: still USB score, missing score and stock module')

alternate = Snapshot(2048)
struct.pack_into("<I", alternate.data, 696+9*4, 0x80000000 | 897)
assert modules.still_score_report(alternate)["filename"] == "_SDI0897.JPG"
combined = Snapshot(2048)
combined.data[976:980] = b'PHD1'
struct.pack_into('<I',combined.data,1012,18)
struct.pack_into('<I',combined.data,1040,0xf3460400)
assert modules.still_score_report(combined)=={'scope_calls':18,'center_sharpness':.25}
struct.pack_into('<I',combined.data,1040,0xf346ffff)
assert modules.still_score_report(combined)['center_sharpness'] is None
struct.pack_into('<I',combined.data,1040,0x53460000)
try:
    modules.still_score_report(combined)
except RuntimeError:
    pass
else:
    raise AssertionError('stock pointer accepted as score')
