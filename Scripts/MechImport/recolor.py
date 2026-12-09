"""Deterministic palette remaps for TITAN-06 (it read as Mazinger).
Hue-class based: pixels are classified by hue/saturation/value and re-tinted while the source
value (shading, edge wear, AO baked into the albedo) is kept. Runs inside Blender, on the
base-colour image extracted from the GLB, before it is written to PNG. Meshes/bones/anims untouched."""
import numpy as np

# solid-colour materials (name -> new base colour / emissive colour), linear RGB as in glTF
SPEC_OVERRIDES = {
    'Titan06': {
        'TITAN_aged_gold_trim': {'color': [0.045, 0.048, 0.055], 'metallic': 0.9, 'roughness': 0.45},   # dark steel horns/trim
        'TITAN_reactor_emission': {'emissive_color': [1.0, 0.22, 0.01]},   # hazard orange
        'TITAN_chest_lens_emission': {'emissive_color': [1.0, 0.22, 0.01]},
    },
}


def _hsv(rgb):
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    mx, mn = rgb.max(-1), rgb.min(-1)
    d = mx - mn
    s = np.where(mx > 1e-6, d / np.maximum(mx, 1e-6), 0.0)
    dd = np.maximum(d, 1e-6)
    h = np.where(mx == r, ((g - b) / dd) % 6, np.where(mx == g, (b - r) / dd + 2, (r - g) / dd + 4)) / 6.0
    return np.where(d < 1e-6, 0.0, h), s, mx


def _rgb(h, s, v):
    h6 = (h % 1.0) * 6.0
    i = np.floor(h6)
    f = h6 - i
    p, q, t = v * (1 - s), v * (1 - s * f), v * (1 - s * (1 - f))
    i = i.astype(int) % 6
    r = np.choose(i, [v, q, p, p, t, v])
    g = np.choose(i, [t, v, v, q, p, p])
    b = np.choose(i, [p, p, t, v, v, q])
    return np.stack([r, g, b], -1)


def _sstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def _classes(h, s, v):
    blue = (h > 0.52) & (h < 0.72) & (s > 0.30)
    red = ((h < 0.045) | (h > 0.94)) & (s > 0.45) & (v > 0.15)
    yellow = (h >= 0.08) & (h < 0.19) & (s > 0.28) & (v > 0.25)
    white = (s < 0.16) & (v > 0.55)
    return blue, red, yellow, white


def titan(h, s, v):
    blue, red, yellow, _ = _classes(h, s, v)
    h2, s2, v2 = h.copy(), s.copy(), v.copy()
    # royal blue lacquer -> gunmetal (cool, slightly blue-grey, darker)
    h2[blue], s2[blue], v2[blue] = 0.58, 0.10, v[blue] * 0.62
    # crimson chest -> hazard orange
    h2[red], s2[red], v2[red] = 0.075, 0.96, np.minimum(1.0, v[red] * 1.25)
    # gold trim/horns -> dark steel
    h2[yellow], s2[yellow], v2[yellow] = 0.60, 0.06, v[yellow] * 0.38
    return h2, s2, v2


RECIPES = {'Titan06': titan}


def recolor_image(Id, im):
    """recolour a Blender image in place (base colour only)."""
    px = np.empty(len(im.pixels), dtype=np.float32)
    im.pixels.foreach_get(px)
    px = px.reshape(-1, 4)
    h, s, v = _hsv(px[:, :3])
    h2, s2, v2 = RECIPES[Id](h, s, v)
    px[:, :3] = _rgb(h2, np.clip(s2, 0, 1), np.clip(v2, 0, 1))
    im.pixels.foreach_set(px.ravel())
    im.update()
