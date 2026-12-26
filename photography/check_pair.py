"""Read fp L JPEG metadata and check the companion DNG and HDR image (Pillow)."""
import argparse
import json
from io import BytesIO
from pathlib import Path
from PIL import Image


def inspect(path):
    dng = next((p for p in (path.with_suffix('.DNG'), path.with_suffix('.dng'))
                if p.is_file()), None)
    with Image.open(path) as im:
        color = im.getexif().get_ifd(0x8769).get(0xa001)
        result = dict(filename=path.name, size=im.size, color_space=color,
                      dng_bytes=dng.stat().st_size if dng else 0,
                      iso_hdr=False, gain_map_size=None)
        result['iso_hdr'] = any(marker == 'APP2' and data.startswith(b'urn:iso:std:iso:ts:21496:-1\0')
                                for marker, data in im.applist)
        if result['iso_hdr'] and getattr(im, 'n_frames', 1) > 1:
            im.seek(1)
            im.load()
            result['gain_map_size'] = im.size
        elif result['iso_hdr'] and 'mpoffset' in im.info:
            # Pillow can present Ultra HDR as a single JPEG despite its MP index.
            mp = im._getmp()
            if mp and mp[0xB001] == 2:
                entry = mp[0xB002][1]
                offset = im.info['mpoffset'] + entry['DataOffset']
                size = entry['Size']
                if not (0 < size <= path.stat().st_size - offset):
                    raise ValueError('Invalid secondary image bounds')
                with path.open('rb') as src:
                    src.seek(offset)
                    with Image.open(BytesIO(src.read(size)), formats=['JPEG']) as gain:
                        gain.load()
                        result['gain_map_size'] = gain.size
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dcim', type=Path)
    args = parser.parse_args()
    files = sorted((p for p in args.dcim.rglob('*') if p.suffix.lower()=='.jpg'
                    and not p.name.startswith('.')), key=lambda p:p.stat().st_mtime_ns)
    if not files:
        parser.error('No JPEG files found')
    for photo in files[-2:]:
        print(json.dumps(inspect(photo)))
