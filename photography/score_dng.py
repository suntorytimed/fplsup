"""Run the STILL metric on a local DNG center proxy without changing the file."""
import argparse
import ctypes
import json
from pathlib import Path
import subprocess
import tempfile

import numpy as np
import rawpy


def measure(path, score):
    with rawpy.imread(str(path)) as raw:
        image = raw.raw_image_visible
        h, w = image.shape
        if (h,w) != (6344,9536):
            raise ValueError('Expected full fp L sensor grid')
        center = image[h//2-64:h//2+64, w//2-64:w//2+64].astype(float)
        levels = np.asarray(raw.black_level_per_channel)
        colors = raw.raw_colors_visible[h//2-64:h//2+64, w//2-64:w//2+64]
        linear = np.maximum(0, center-levels[colors])
        patch = linear.reshape(32,4,32,4).mean(axis=(1,3)).round()
    grid = np.zeros((1584,2384), dtype=np.uint16)
    grid[776:808,1176:1208] = patch
    q = score(grid.ctypes.data)
    expected = 65535
    if patch.mean():
        power = sum((np.diff(patch,axis=i)**2).mean() for i in (0,1))/2
        expected = min(65534, int(4096*np.sqrt(power)/patch.mean()+0.5))
    if q != expected:
        raise ValueError('C and NumPy scores differ')
    return dict(filename=path.name, center_proxy=None if q==65535 else q/4096)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('files', nargs='+', type=Path)
    with tempfile.TemporaryDirectory() as work:
        lib = Path(work)/'still.dylib'
        subprocess.run(['clang','-O2','-dynamiclib',Path(__file__).with_name('still.c'),
                        '-o',lib],check=True)
        score = ctypes.CDLL(str(lib)).fpl_still_score
        score.argtypes = [ctypes.c_void_p]
        score.restype = ctypes.c_uint32
        for path in parser.parse_args().files:
            print(json.dumps(measure(path,score)))
