"""Small static-mesh toolkit for the desert salvage set. Work in east, south, height."""
from functools import lru_cache
from pathlib import Path
import io
import json
import struct
import zlib

import numpy as np
from PIL import Image
from scipy.spatial import ConvexHull
from scipy.spatial.transform import Rotation


def rgb(code):
    if isinstance(code, str):
        return np.array(list(bytes.fromhex(code)), float)
    return np.asarray(code, float)


def rot(yaw=0, pitch=0, roll=0):
    return Rotation.from_euler("ZYX", [yaw, pitch, roll], degrees=True).as_matrix()


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-10)


def transform(node):
    if 'matrix' in node:
        return np.array(node['matrix']).reshape(4, 4).T
    m = np.eye(4)
    if 'rotation' in node:
        m[:3, :3] = Rotation.from_quat(node['rotation']).as_matrix()
    m[:3, :3] *= node.get('scale', [1]*3)
    m[:3, 3] = node.get('translation', [0]*3)
    return m


@lru_cache(None)
def parts(root, key):
    """Read the OpenD2K model pack. Flatten its node transforms once, retain part names."""
    choices = [root / pack / 'models' / kind / (key+ext+'.glb')
               for pack in ('models-reimagined', 'opend2k-redesign')
               for kind in ('building', 'unit') for ext in ('_lod1', '')]
    path = next((p for p in choices if p.exists()), None)
    if path is None:
        raise FileNotFoundError(f'Missing OpenD2K model for {key} under {root}')
    data = path.read_bytes()
    size, = struct.unpack_from('<I', data, 12)
    j = json.loads(data[20:20+size])
    b = memoryview(data)[28+size:]

    def view(i):
        d = j['bufferViews'][i]
        return b[d.get('byteOffset', 0):][:d['byteLength']]

    def acc(i):
        a = j['accessors'][i]
        tp = {5121:'u1', 5123:'<u2', 5125:'<u4', 5126:'<f4'}[a['componentType']]
        n = {'SCALAR':1, 'VEC2':2, 'VEC3':3, 'VEC4':4}[a['type']]
        stride = j['bufferViews'][a['bufferView']].get('byteStride', n*np.dtype(tp).itemsize)
        v = np.ndarray((a['count'], n), tp, view(a['bufferView']), a.get('byteOffset', 0),
                       (stride, np.dtype(tp).itemsize))
        if a.get('normalized'):
            v = v / np.iinfo(v.dtype).max
        return v

    @lru_cache(None)
    def tex(i):
        image = j['images'][j['textures'][i]['source']]
        raw = view(image['bufferView'])
        if not len(raw) and path.stem.endswith('_lod1'):
            # LODs in the pack deliberately borrow the near model's embedded atlas.
            near = path.with_name(key+'.glb').read_bytes()
            n, = struct.unpack_from('<I', near, 12)
            master = json.loads(near[20:20+n])
            tex_id = master['textures'][i]['source']
            info = master['bufferViews'][master['images'][tex_id]['bufferView']]
            offset = 28+n+info.get('byteOffset', 0)
            raw = near[offset:offset+info['byteLength']]
        return np.asarray(Image.open(io.BytesIO(raw)).convert('RGB'))

    out = []
    def visit(i, parent):
        node = j['nodes'][i]
        m = parent @ transform(node)
        for k in node.get('children', []):
            visit(k, m)
        name = node.get('name', '')
        if 'mesh' not in node or name.startswith(('fx_', 'flag_', 'eye_', 'fill', 'visor')):
            return
        for p in j['meshes'][node['mesh']]['primitives']:
            a = p['attributes']
            v = acc(a['POSITION']) @ m[:3, :3].T + m[:3, 3]
            ix = (acc(p['indices']).ravel() if 'indices' in p else np.arange(len(v))).reshape(-1, 3)
            mat = j['materials'][p.get('material', 0)].get('pbrMetallicRoughness', {})
            c = np.ones((len(v), 3))*mat.get('baseColorFactor', [1]*4)[:3]
            if 'baseColorTexture' in mat and 'TEXCOORD_0' in a:
                img = tex(mat['baseColorTexture']['index'])
                h, w = img.shape[:2]
                uv = ((acc(a['TEXCOORD_0']) % 1)*[w, h]).astype(int)
                c *= (img[uv[:, 1], uv[:, 0]]/255)**2.2
            if 'COLOR_0' in a:
                c *= acc(a['COLOR_0'])[:, :3]
            out.append((name, v[:, [0, 2, 1]][ix[:, ::-1]], (255*c**(1/2.2))[ix[:, ::-1]]))
    for node in j['scenes'][j.get('scene', 0)]['nodes']:
        visit(node, np.eye(4))
    return out


class Mesh:
    def __init__(self, root, name):
        self.root, self.name = Path(root), name
        self.rng = np.random.default_rng(zlib.crc32(name.encode()))
        self.u = self.rng.uniform
        self.tri = []
        self.col = []

    def add(self, faces, color, variation=.055):
        t = np.asarray(faces, float).reshape(-1, 3, 3)
        c = rgb(color)
        if c.ndim == 2:
            c = c[:, None, :]
        self.tri.append(t)
        self.col.append(np.broadcast_to(c, t.shape)*self.u(1-variation, 1+variation, (len(t), 1, 1)))

    def hull(self, pts, c):
        v = np.asarray(pts)
        hull = ConvexHull(v)
        tri = v[hull.simplices]
        flip = (np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0])*hull.equations[:, :3]).sum(1) < 0
        tri[flip] = tri[flip, ::-1]
        self.add(tri, c)

    def box(self, p, size, c, angles=(), bevel=.09):
        x, y, z = np.array(size)*.5
        a = min(x, y)*bevel
        b = min(a, z*.55)
        pts = [(s*(x-i), t*(y-j), k) for s in (-1, 1) for t in (-1, 1)
               for k, d in ((-z, 0), (z-b, 0), (z, b))
               for i, j in ((a+d, d), (d, a+d))]
        self.hull(np.array(pts) @ rot(*angles).T+p, c)

    def lump(self, p, size, c, n=14, angles=()):
        pts = unit(self.rng.normal(size=(n, 3)))*self.u(.8, 1.15, (n, 1))*size
        self.hull(pts @ rot(*angles).T+p, c)

    def pipe(self, path, r, c, sides=7, flat=1.0, caps=True):
        """Transport the cross section along the curve without twisting."""
        path = np.asarray(path, float)
        axis = unit(np.gradient(path, axis=0))
        v = np.eye(3)[np.argmin(abs(axis[0]))]
        u = []
        for a in axis:
            v = v-np.dot(v, a)*a
            v = v/max(np.linalg.norm(v), 1e-10)
            u.append(v)
        u = np.asarray(u)
        t = np.arange(sides)*2*np.pi/sides
        ring = u[:, None]*np.cos(t)[None, :, None] + np.cross(axis, u)[:, None]*np.sin(t)[None, :, None]*flat
        v = path[:, None] + ring*np.broadcast_to(r, len(path))[:, None, None]
        w = np.roll(v, -1, axis=1)
        faces = [np.stack((v[:-1], w[:-1], w[1:]), 2), np.stack((v[:-1], w[1:], v[1:]), 2)]
        if caps:
            faces += [np.stack((np.tile(path[k], (sides, 1)), v[k], w[k]), 1)[::, ::s]
                      for k, s in ((0, -1), (-1, 1))]
        self.add(np.concatenate([f.reshape(-1, 3, 3) for f in faces]), c)

    def salvage(self, key, center, span, angles, tint='ae8261', cut=None, move=None, soak=.55):
        """Pivot about the original bounds, then sink the assembly. Damage is in local space."""
        nodes = parts(self.root, key)
        allv = np.concatenate([t for _, t, _ in nodes]).reshape(-1, 3)
        lo, hi = allv.min(0), allv.max(0)
        scale = np.broadcast_to(span, 3)/max((hi-lo)[:2])
        for name, t, c in nodes:
            v = (t-(lo+hi)*.5)*scale
            if cut:
                keep = cut(name, *v.mean(1).T)
                if np.ndim(keep) == 0:
                    if not keep:
                        continue
                else:
                    v, c = v[keep], c[keep]
            if not len(v):
                continue
            if move:
                move(name, v)
            v = v @ rot(*angles).T+center
            value = c @ [.25, .6, .15]
            faded = c*.22 + value[..., None]*.78
            c = faded*(1-soak) + rgb(tint)*(.32+value[..., None]/190)*soak
            self.add(v, c, .036)

    def finish(self):
        v, c = np.concatenate(self.tri), np.concatenate(self.col)
        # Discard buried surfaces and trim the bottom before projection. Keep the waterline ragged.
        keep = (v[:, :, 2].max(1) > .003)
        v, c = v[keep], c[keep]
        v[:, :, 2] = np.maximum(-.014, v[:, :, 2])
        x, y, z = v.transpose(2, 0, 1)
        # Warm dust collects on low edges, exposed ridges bleach in the sun.
        grain = np.sin(25*x+9*y+17*z)*np.cos(21*y-22*z)+.58*np.sin(58*x-46*y+63*z)
        grit = np.clip(.33-z*2.9+.09*grain, 0, .48)[..., None]
        c = c*(1-grit)+grit*[182, 128, 79]
        c = c*(1+.064*grain[..., None])
        return clean(v, np.clip(c, 9, 248))


def clean(v, c):
    keep = np.linalg.norm(np.cross(v[:, 1]-v[:, 0], v[:, 2]-v[:, 0]), axis=1)>1.e-7
    return v[keep], c[keep]


def far(v, c, step):
    # Cluster to average positions rather than snapping vertices onto a visible grid.
    points = v.reshape(-1, 3)
    cells = np.rint(points/step).astype(np.int32)
    _, group = np.unique(cells[:, 0]*1000000+cells[:, 1]*1000+cells[:, 2], return_inverse=True)
    p = np.stack([np.bincount(group, weights=q) for q in points.T], 1)/np.bincount(group)[:, None]
    abc = group.reshape(-1, 3)
    _, ix = np.unique(np.sort(abc, axis=1), return_index=True, axis=0)
    return clean(p[abc[ix]], c[ix])


def save_glb(path, vertices, colors):
    v = vertices[:, ::-1, :][:, :, [0, 2, 1]]
    n = unit(np.cross(v[:, 1]-v[:, 0], v[:, 2]-v[:, 0]))
    p = v.reshape(-1, 3).astype('<f4')
    n = np.repeat(n, 3, axis=0).astype('<f4')
    linear = np.clip(colors[:, ::-1].reshape(-1, 3)/255, 0, 1)**2.2
    rgba = (np.column_stack((linear, np.ones(len(p))))*65535+.5).astype('<u2')
    buf = bytearray()
    acc, views = [], []
    def put(a, code, kind, **kw):
        views.append(dict(buffer=0, byteOffset=len(buf), byteLength=a.nbytes))
        acc.append(dict(bufferView=len(views)-1, componentType=code, count=len(a), type=kind, **kw))
        buf.extend(a.tobytes())
        buf.extend(b'\0'*(-len(buf) % 4))
    put(p, 5126, 'VEC3', min=p.min(0).tolist(), max=p.max(0).tolist())
    put(n, 5126, 'VEC3')
    put(rgba, 5123, 'VEC4', normalized=True)
    put(np.arange(len(p), dtype='<u4'), 5125, 'SCALAR')
    mat = dict(name='Desert debris', doubleSided=True,
               pbrMetallicRoughness=dict(metallicFactor=.12, roughnessFactor=.87))
    prim = dict(attributes=dict(POSITION=0, NORMAL=1, COLOR_0=2), indices=3, material=0)
    j = dict(asset=dict(version='2.0', generator='OpenD2K desert props'),
             scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name='main', mesh=0)],
             meshes=[dict(primitives=[prim])], materials=[mat], buffers=[dict(byteLength=len(buf))],
             accessors=acc, bufferViews=views)
    raw = json.dumps(j, separators=(',', ':')).encode()
    raw += b' '*(-len(raw) % 4)
    path.write_bytes(struct.pack('<4sIIII', b'glTF', 2, 28+len(raw)+len(buf), len(raw), 0x4e4f534a)
                     +raw+struct.pack('<I4s', len(buf), b'BIN\0')+buf)
