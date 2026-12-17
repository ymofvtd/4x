# /// script
# requires-python = ">=3.11"
# dependencies = ["numpy>=2.1,<3", "embreex==4.4.0.post1", "scipy>=1.15,<2"]
# ///
"""Compare the original exchange buffers to a non-destructive rebake."""
import io
from pathlib import Path
import struct
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'Sites'))
import activity
import workers
from mesh import Mesh


def audit(name, build, write=None):
    path = workers.OUT / (name + '.bin')
    original = path.read_bytes() if path.is_file() else None
    rebaked = io.BytesIO()
    near = 0
    for fine in (True, False):
        m = Mesh(fine)
        build(m)
        offset = rebaked.tell()
        if write:
            write(rebaked, m)
        else:
            workers.bake.write_mesh(rebaked, m, 'Worker')
        data = rebaked.getvalue()[offset:]
        n, = struct.unpack_from('<i', data)
        pts = np.frombuffer(data, dtype=workers.bake.POINT, count=n, offset=4)
        assert np.isfinite(pts['p']).all() and np.isfinite(pts['n']).all()
        assert np.allclose(np.linalg.norm(pts['n'], axis=1), 1)
        motion = pts['uv'].reshape(-1, 3, 2)
        assert np.all(motion == motion[:, :1, :])
        assert set(motion[:, 0, 0]) == set(range(1, 9))
        for joint in (3, 4, 5, 8):
            assert set(motion[motion[:, 0, 0] == joint, 0, 1]) == {-1, 1}
        count = n // 3
        if fine:
            near = count
            assert 1000 <= count <= 4000
        else:
            assert count < near
        print(name, 'near' if fine else 'far', count, 'triangles,',
              np.sum(motion[:, 0, 0] < 6), 'visible at rest,', n, 'vertex records')
    if original is not None:
        assert original == rebaked.getvalue(), f'{name} differs from exchange file'
        print('Matched', path.name, 'byte for byte')
    else:
        # A clean checkout does not include Saved/Exchange/Sites.
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_bytes(rebaked.getvalue())
        print('Created missing', path.name)


if __name__ == '__main__':
    for index in range(len(workers.DYES)):
        audit(f'Worker{index}', lambda m: workers.resident(m, index))
    for loaded in (False, True):
        mesh = Mesh()
        activity.villager(mesh, 0, 0, 0, load=loaded)
        print('Embedded villager', 'with bale' if loaded else 'walking', len(mesh.triangles), 'triangles')
    if '--originals' not in sys.argv:
        from resident import resident, write
        for index in range(len(workers.DYES)):
            audit(f'Resident{index}', lambda m: resident(m, index), write)
