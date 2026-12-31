"""Sanity-check a staged prop set, including the actual GLB streams and sprite footprints."""
import argparse
import json
import struct
from pathlib import Path

import numpy as np
from PIL import Image

from build import SET


def read_mesh(path, width, height):
    data = path.read_bytes()
    magic, version, length, size, kind = struct.unpack_from('<4sIIII', data)
    assert (magic, version, length, kind) == (b'glTF', 2, len(data), 0x4e4f534a), path
    j = json.loads(data[20:20+size])
    length, kind = struct.unpack_from('<I4s', data, 20+size)
    buf = memoryview(data)[28+size:]
    assert kind == b'BIN\0' and length == len(buf) == j['buffers'][0]['byteLength'], path
    assert not j.get('images') and not j.get('textures'), path
    assert len(j['nodes']) == 1 and j['nodes'][0]['name'] == 'main', path
    streams = []
    for a in j['accessors']:
        view = j['bufferViews'][a['bufferView']]
        off, size = view['byteOffset'], view['byteLength']
        assert off % 4 == 0 and off+size <= length, path
        dtype = {5126: '<f4', 5123: '<u2', 5125: '<u4'}[a['componentType']]
        value = np.frombuffer(buf[off:off+size], dtype=dtype).reshape(a['count'], -1)
        assert np.isfinite(value).all(), path
        streams.append(value)
    p, normal, rgba, ix = streams
    assert p.shape == normal.shape and len(p) == len(rgba) == len(ix) and len(ix) % 3 == 0, path
    assert ix.max() < len(p) and (rgba[:, 3] == 65535).all(), path
    assert np.allclose(np.linalg.norm(normal, axis=1), 1., atol=1e-4), path
    assert np.all(abs(p[:, [0, 2]]) <= np.array([width, height])*.5+.0001), path
    assert p[:, 1].min() < .08 and p[:, 1].max() > .015, path
    return len(ix)//3


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    folder = parser.parse_args().folder
    totals = np.zeros(2, dtype=int)
    for name, ((w, h), _) in SET.items():
        near, far = [read_mesh(folder / (name+suffix), w, h) for suffix in ('.glb', '_lod1.glb')]
        assert 0 < far < near, name
        totals += [near, far]
        with Image.open(folder / (name+'.png')) as im:
            assert im.mode == 'RGBA' and im.size == (64*(w+1), 64*(h+1)), name
            assert im.getchannel('A').getextrema() == (0, 255), name
            assert np.count_nonzero(np.array(im)[:, :, 3] > 220) > 80, name
    print(f'{len(SET)} props passed. Triangles per set: {totals[0]} near, {totals[1]} far.')


if __name__ == '__main__':
    main()
