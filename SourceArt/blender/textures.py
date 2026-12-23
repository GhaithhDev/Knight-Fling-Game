"""Paints the tiling pattern sheets and the sky, as PNGs.

T_DetailA / T_DetailB hold eight grey patterns, one per channel, in the order of kit.DETAILS. Mid grey (0.5)
leaves a surface's colour alone; darker draws an ink seam, lighter a highlight. T_Clouds holds the sky:
red = cloud cover, green = the lit top of each cloud, blue = paper grain.
"""
import bpy
import numpy as np

SIZE = 1024


def _noise(size, cells, seed, cells_y=None):
    """Tiling smooth value noise, 0 to 1."""
    cells_y = cells_y or cells
    rng = np.random.default_rng(seed)
    grid = rng.random((cells_y, cells))
    u = np.linspace(0, cells, size, endpoint=False)
    v = np.linspace(0, cells_y, size, endpoint=False)
    x0, y0 = u.astype(int), v.astype(int)
    fx, fy = u - x0, v - y0
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    x1, y1 = (x0 + 1) % cells, (y0 + 1) % cells_y
    top = grid[np.ix_(y0, x0)] * (1 - fx) + grid[np.ix_(y0, x1)] * fx
    low = grid[np.ix_(y1, x0)] * (1 - fx) + grid[np.ix_(y1, x1)] * fx
    return top * (1 - fy)[:, None] + low * fy[:, None]


def _fbm(size, cells, seed, octaves=5, cells_y=None, gain=0.5):
    cells_y = cells_y or cells
    total, weight, amount = 0, 0, 1.0
    for o in range(octaves):
        total = total + _noise(size, cells * 2 ** o, seed + o, cells_y * 2 ** o) * amount
        weight += amount
        amount *= gain
    return total / weight


def _step(value, low, high):
    t = np.clip((value - low) / (high - low), 0, 1)
    return t * t * (3 - 2 * t)


def _bricks(rows, columns, seed, seam, wobble):
    """Offset courses of stone: a tone per stone and a thin, broken, wavering seam."""
    rng = np.random.default_rng(seed)
    n = SIZE
    yy, xx = np.mgrid[0:n, 0:n] / n
    xx = xx + (_noise(n, 12, seed + 1) - 0.5) * wobble
    yy = yy + (_noise(n, 12, seed + 2) - 0.5) * wobble
    row = np.floor(yy * rows).astype(int) % rows
    fy = (yy * rows) % 1.0
    tone = np.zeros((n, n))
    edge = np.minimum(fy, 1 - fy) / rows
    for r in range(rows):
        cuts = (np.arange(columns) + rng.uniform(-0.28, 0.28, columns) + (0.5 if r % 2 else 0.0)) / columns
        cuts = np.sort(cuts % 1.0)
        tones = rng.uniform(-1, 1, columns)
        x = xx % 1.0
        index = np.searchsorted(cuts, x) % columns
        before = cuts[(index - 1) % columns]
        gap = np.minimum((x - before) % 1.0, (cuts[index] - x) % 1.0)
        mask = row == r
        tone[mask] = tones[index][mask]
        edge[mask] = np.minimum(edge, gap)[mask]
    line = 1 - _step(edge, seam * 0.45, seam)
    broken = _step(_fbm(n, 6, seed + 5, 3), 0.30, 0.44)
    return tone, line * broken


def _detail_channels():
    n = SIZE
    yy, xx = np.mgrid[0:n, 0:n] / n
    wash = _fbm(n, 4, 90)
    soft = 0.5 + (_step(wash, 0.42, 0.6) - 0.5) * 0.10

    grain = _fbm(n, 2, 11, 5, cells_y=24)
    rings = np.abs(((grain * 9) % 1.0) - 0.5) * 2
    wood = 0.52 + (_step(_fbm(n, 2, 31, 3, cells_y=10), 0.44, 0.56) - 0.5) * 0.10 - (1 - _step(rings, 0.02, 0.12)) * 0.13

    tone, seams = _bricks(4, 3, 7, 0.0045, 0.012)
    flag = 0.5 + tone * 0.035 + (soft - 0.5) * 0.7 - seams * 0.20
    tone, seams = _bricks(6, 4, 19, 0.0045, 0.010)
    sparse = _step(_noise(n, 5, 77), 0.35, 0.55)
    blocks = 0.5 + tone * 0.03 + (soft - 0.5) * 0.7 - seams * 0.17 * (0.35 + 0.65 * sparse)

    patches = _step(_fbm(n, 5, 41, 5), 0.47, 0.53)
    blades = _step(_fbm(n, 60, 52, 2, cells_y=26), 0.70, 0.76)
    grass = 0.5 + (patches - 0.5) * 0.09 - blades * 0.07

    straw = _fbm(n, 6, 61, 4, cells_y=44)
    hay = 0.5 + (_step(straw, 0.40, 0.60) - 0.5) * 0.16 - _step(straw, 0.66, 0.70) * 0.12

    cloth = 0.5 + (_step(_fbm(n, 3, 72, 3), 0.44, 0.58) - 0.5) * 0.08
    twist = np.abs((((xx + yy) * 4) % 1.0) - 0.5) * 2
    rope = 0.52 - (1 - _step(twist, 0.03, 0.16)) * 0.18
    return [wood, flag, blocks, grass, hay, soft, cloth, rope]


def _clouds():
    """Bands of flat-toned cumulus, stretched sideways, with a lit top edge and a scalloped base."""
    n = SIZE
    body = _fbm(n, 4, 101, 6, cells_y=5, gain=0.52)
    lifted = np.roll(body, int(n * 0.022), axis=0)
    cover = _step(body, 0.485, 0.515)
    lit = _step(body - lifted, -0.012, 0.006) * cover
    paper = _fbm(n, 64, 131, 4, gain=0.8)
    paper = np.clip(0.5 + (paper - paper.mean()) * 1.5, 0, 1)
    return cover, lit, paper


def _save(name, channels, folder):
    n = channels[0].shape[0]
    pixels = np.ones((n, n, 4), dtype=np.float32)
    for index, channel in enumerate(channels):
        pixels[..., index] = np.clip(channel, 0, 1)
    image = bpy.data.images.new(name, n, n, alpha=True)
    image.alpha_mode = "CHANNEL_PACKED"
    image.colorspace_settings.name = "Non-Color"
    image.pixels.foreach_set(pixels.ravel())
    image.filepath_raw = f"{folder}/{name}.png"
    image.file_format = "PNG"
    image.save()


def build(folder):
    detail = _detail_channels()
    _save("T_DetailA", detail[:4], folder)
    _save("T_DetailB", detail[4:], folder)
    _save("T_Clouds", _clouds(), folder)
