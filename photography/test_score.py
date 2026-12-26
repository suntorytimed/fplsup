"""Check the score reader with the resident diagnostic snapshot layout."""
from pathlib import Path
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from usb import modules

class Snapshot:
    def __init__(self, value, tag=b'PFS1'):
        self.data = bytearray(680)
        self.data[:4] = b'ULG1'
        self.data[528:532] = b'FHMD'
        struct.pack_into('<4sI', self.data, 600, tag, (13 << 16) | value)

    def exchange(self, command, payload=b''):
        base = 0x50000000
        if command == modules.CMD_SNAPSHOT:
            return struct.pack('<4sII', b'DIA1', 4, 1) + struct.pack('<II', base, 680)*4
        assert command == modules.CMD_READ_WINDOW
        addr, n = struct.unpack('<II', payload)
        return payload + self.data[addr-base:addr-base+n]

assert modules.still_score_report(Snapshot(2048)) == {
    'sequence_mod_65536': 13, 'center_sharpness': .5}
assert modules.still_score_report(Snapshot(65535))['center_sharpness'] is None
try:
    modules.still_score_report(Snapshot(0, b'NONE'))
except RuntimeError:
    pass
else:
    raise AssertionError('stock diagnostic accepted')
print('PASS: still USB score, missing score and stock module')
