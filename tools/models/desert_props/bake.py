"""Orthographic sprite bake from static prop geometry. No window, GPU or game data needed."""
import numpy as np
from numba import njit
from scipy.ndimage import gaussian_filter
from PIL import Image

from geometry import unit, rot


@njit(cache=True)
def raster(p, w, h):
    z = np.full((h, w), -100., np.float32)
    ix = np.full((h, w), -1, np.int32)
    uv = np.zeros((h, w, 2), np.float32)
    for k in range(len(p)):
        a, b, c = p[k, 0], p[k, 1], p[k, 2]
        bx, by = b[0]-a[0], b[1]-a[1]
        cx, cy = c[0]-a[0], c[1]-a[1]
        det = bx*cy-by*cx
        if abs(det) < .00001:
            continue
        for y in range(max(0, int(min(a[1], b[1], c[1]))), min(h, 1+int(max(a[1], b[1], c[1])))):
            for x in range(max(0, int(min(a[0], b[0], c[0]))), min(w, 1+int(max(a[0], b[0], c[0])))):
                i, j = x+.5-a[0], y+.5-a[1]
                u, v = (i*cy-j*cx)/det, (bx*j-by*i)/det
                if u<0 or v<0 or u+v>1:
                    continue
                f = a[2]+u*(b[2]-a[2])+v*(c[2]-a[2])
                if f > z[y, x]:
                    ix[y, x], z[y, x] = k, f
                    uv[y, x, 0], uv[y, x, 1] = u, v
    return z, ix, uv


def render(v, c, dims, ppm, tilt=0, yaw=0, center=None, shadow=True):
    """Fixed ground anchor unless centring a close-up. Tilt from vertical, yaw around vertical."""
    w, h = [round(n*ppm) for n in dims]
    r = rot(0, 0, tilt) @ rot(yaw)
    center = np.zeros(3) if center is None else np.asarray(center)
    p = (v-center) @ r.T
    p[:, :, :2] = p[:, :, :2]*ppm+[w*.5, h*.5]
    depth, idx, uv = raster(p, w, h)
    dy, dx = np.indices(idx.shape, dtype=np.float32)
    # Intersect rays with the sand plane, including in the oblique preview.
    base = ((dy+.5-h*.5)/ppm*r[1, 2]+center[2])/(-r[2, 2])
    visible = (idx>=0) & (depth>=base)
    height = np.maximum(0, depth-base)*r[2, 2]
    dz = np.maximum(depth, base)
    pos = np.stack(((dx+.5-w*.5)/ppm, (dy+.5-h*.5)/ppm, dz), 2) @ r+center
    light = np.array([-.62, -.54, 1.])
    proj = v[:, :, :2]-v[:, :, 2:]*light[:2]
    off = proj.min((0, 1))-.1
    sm = max(72, min(520, int(ppm*1.6)))
    sw, sh = ((proj.max((0, 1))-off+.1)*sm).astype(int)
    q = np.dstack(((proj-off)*sm, v[:, :, 2]))
    lz = raster(q, sw, sh)[0]
    lookup = ((pos[:, :, :2]-pos[:, :, 2:]*light[:2]-off)*sm).astype(int)
    sx, sy = lookup.transpose(2, 0, 1)
    shade = (lz[sy.clip(0, sh-1), sx.clip(0, sw-1)] > pos[:, :, 2]+2.1/sm).astype('f')
    soft = gaussian_filter(shade, max(.6, ppm*.013))
    contact = gaussian_filter(visible.astype('f'), ppm*.040)
    halo = gaussian_filter(visible.astype('f'), ppm*.098)
    shade = .6*shade+.4*soft
    ao = np.zeros_like(height)
    for radius, strength in ((.018, .25), (.069, .25), (.16, .19)):
        blur = gaussian_filter(height, max(.6, ppm*radius))
        ao += strength*np.clip((blur-height)*1.6/radius, 0, 1)
    k = idx[visible]
    tri = v
    normals = unit(np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0]))
    normal = normals[k]
    normal[(normal @ r[2])<0] *= -1
    uv2 = uv[visible]
    rgb = c[k, 0]*(1-uv2.sum(1, keepdims=True))+c[k, 1]*uv2[:, :1]+c[k, 2]*uv2[:, 1:]
    sun = (normal @ unit(light)).clip(0, 1)*(1-.79*shade[visible])
    diffuse = .54+normal[:, 2:3]*.11+sun[:, None]*[.74, .66, .55]
    spec = (normal @ unit(unit(light)+r[2])).clip(0, 1)**18*(1-shade[visible])
    rgb = (rgb*diffuse+spec[:, None]*[26, 22, 16])*(1-ao[visible, None])
    out = np.empty((h, w, 4), dtype='uint8')
    out[:, :, :3] = [41, 25, 16]
    out[:, :, 3] = (np.clip(soft*.48+contact*.53+halo*.35, 0, .86)*255 if shadow else 0)
    out[visible, :3] = np.clip(rgb, 0, 255)
    out[visible, 3] = 255
    return Image.fromarray(out)
