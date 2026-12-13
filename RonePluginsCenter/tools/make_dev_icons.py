"""Center card icons for the DEV-channel tools that had none (13.12.2026).

The family construction (graphite squircle, neon ring in the tool's accent, a dark face, one glyph; the same as
RoneWide/RoneStage/RonePanorama tools/make_icon.py), each with a mark of its own:

  RoneControl     #52FF45  the open skeleton hand over its glowing plate (the mark it already had, now in the frame)
  RoneStemSorter  #9FE84A  a heap of loose stems -> a chevron -> neat tracks, each with its colour tab
  RoneChannels    #9DB2FF  three channel strips, the middle one lit, a channel dropping into it
  ZafrirGuitar    #D8A953  the eight-point oriental star, a guitar soundhole with its strings inside
  ZafrirVoices    #F2A33A  a ring of sun rays and a call that travels across it

The DEV tools that already had a family icon in their own Resources/AppIcon.png (RoneEQ, RoneTonic, RonePanorama,
RoneReel, RoneStage, Kalifonic) get it copied to their card at 256.

    python RonePluginsCenter/tools/make_dev_icons.py   -> RonePluginsCenter/Resources/<id>_icon.png (256)

Mockup (Liran approved it 13.12.2026): docs/mockups/center-dev-icons/ (not in git).
"""
import math, pathlib
from PIL import Image, ImageDraw, ImageFilter

HERE = pathlib.Path(__file__).resolve().parent
OUT = HERE.parent / "Resources"
REPO = HERE.parent.parent
FROM_APPICON = ["RoneEQ", "RoneTonic", "RonePanorama", "RoneReel", "RoneStage", "Kalifonic"]
S = 4
WHITE = (238, 241, 245)


def hexrgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def glow(im, layer, blur, amount):
    n = im.size[0]
    im.alpha_composite(Image.blend(Image.new("RGBA", (n, n), (0, 0, 0, 0)), layer.filter(ImageFilter.GaussianBlur(blur)), amount))
    im.alpha_composite(layer)


def frame(n, neon):
    im = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    r = int(n * 0.22)
    pad = int(n * 0.04)
    d.rounded_rectangle([pad, pad, n - pad, n - pad], radius=r, fill=(20, 22, 26, 255))
    ring = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    ImageDraw.Draw(ring).rounded_rectangle([pad + n * 0.02, pad + n * 0.02, n - pad - n * 0.02, n - pad - n * 0.02],
                                           radius=int(r * 0.9), outline=neon + (255,), width=int(n * 0.022))
    glow(im, ring, n * 0.02, 0.55)
    d = ImageDraw.Draw(im)
    fpad = pad + int(n * 0.075)
    d.rounded_rectangle([fpad, fpad, n - fpad, n - fpad], radius=int(r * 0.7), fill=(11, 13, 16, 255))
    return im


def layer(n):
    L = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    return L, ImageDraw.Draw(L)


def dot(d, x, y, r, fill):
    d.ellipse([x - r, y - r, x + r, y + r], fill=fill)


# ---------------------------------------------------------------- RONE Control
HAND = [(0, 0), (-.30, -.18), (-.55, -.42), (-.74, -.64), (-.90, -.84), (-.30, -.95), (-.36, -1.38), (-.40, -1.66),
        (-.43, -1.90), (-.04, -1.00), (-.05, -1.48), (-.06, -1.78), (-.07, -2.02), (.20, -.93), (.24, -1.37), (.27, -1.63),
        (.29, -1.85), (.40, -.80), (.50, -1.12), (.56, -1.33), (.61, -1.52)]
BONES = [(0, 1), (1, 2), (2, 3), (3, 4), (0, 5), (5, 6), (6, 7), (7, 8), (5, 9), (9, 10), (10, 11), (11, 12), (9, 13), (13, 14),
         (14, 15), (15, 16), (13, 17), (0, 17), (17, 18), (18, 19), (19, 20)]


def control(im, n, neon):
    cx, cy = n * 0.535, n * 0.69
    # the plate and its light
    halo, hd = layer(n)
    hd.ellipse([n * 0.28, n * 0.72, n * 0.72, n * 0.80], fill=neon + (150,))
    im.alpha_composite(halo.filter(ImageFilter.GaussianBlur(n * 0.03)))
    d = ImageDraw.Draw(im)
    d.ellipse([n * 0.32, n * 0.745, n * 0.68, n * 0.778], outline=neon + (255,), width=int(n * 0.011))
    u = n * 0.215
    pts = [(cx + x * u, cy + y * u) for x, y in HAND]
    mark, md = layer(n)
    for a, b in BONES:
        md.line([pts[a], pts[b]], fill=neon + (255,), width=int(n * 0.024))
    for i, (x, y) in enumerate(pts):
        tip = i in (4, 8, 12, 16, 20)
        dot(md, x, y, n * (0.024 if tip else 0.017), neon + (255,) if tip else WHITE + (255,))
    glow(im, mark, n * 0.02, 0.7)


# ---------------------------------------------------------------- RONE Stem Sorter
def stemsorter(im, n, neon):
    mark, md = layer(n)
    h = n * 0.04
    # the heap: loose stems at odd offsets and lengths, dim
    heap = [(0.20, 0.30, 0.15), (0.25, 0.375, 0.12), (0.19, 0.45, 0.17), (0.23, 0.525, 0.10), (0.20, 0.60, 0.14), (0.26, 0.675, 0.09)]
    for x, y, w in heap:
        md.rounded_rectangle([n * x, n * y, n * (x + w), n * y + h], radius=int(h * 0.45), fill=WHITE + (110,))
    # the chevron that sorts them
    w = int(n * 0.028)
    md.line([(n * 0.455, n * 0.385), (n * 0.525, n * 0.50), (n * 0.455, n * 0.615)], fill=neon + (255,), width=w, joint="curve")
    for p in ((n * 0.455, n * 0.385), (n * 0.455, n * 0.615)):
        dot(md, p[0], p[1], w / 2, neon + (255,))
    # the tracks: aligned, each with a colour tab, grouped (2 neon + 2 white with a gap)
    ys = (0.31, 0.39, 0.53, 0.61)
    for k, y in enumerate(ys):
        tab = neon if k < 2 else WHITE
        md.rounded_rectangle([n * 0.585, n * y, n * 0.62, n * y + h * 1.25], radius=int(h * 0.3), fill=tab + (255,))
        md.rounded_rectangle([n * 0.635, n * y, n * 0.80, n * y + h * 1.25], radius=int(h * 0.3), fill=WHITE + (235 if k < 2 else 150,))
    glow(im, mark, n * 0.016, 0.55)


# ---------------------------------------------------------------- RONE Channels
def channels(im, n, neon):
    halo, hd = layer(n)
    hd.ellipse([n * 0.38, n * 0.36, n * 0.62, n * 0.80], fill=neon + (90,))
    im.alpha_composite(halo.filter(ImageFilter.GaussianBlur(n * 0.06)))
    mark, md = layer(n)
    xs = (0.32, 0.5, 0.68)
    caps = (0.62, 0.52, 0.68)
    top, bot = 0.40, 0.79
    for k, (x, c) in enumerate(zip(xs, caps)):
        lit = k == 1
        col = neon if lit else WHITE
        md.rounded_rectangle([n * (x - 0.011), n * top, n * (x + 0.011), n * bot], radius=int(n * 0.011),
                             fill=col + (255 if lit else 90,))
        md.rounded_rectangle([n * (x - 0.06), n * (c - 0.028), n * (x + 0.06), n * (c + 0.028)], radius=int(n * 0.014),
                             fill=(WHITE if lit else (180, 186, 196)) + (255,))
        md.line([(n * (x - 0.04), n * c), (n * (x + 0.04), n * c)], fill=(neon if lit else (90, 96, 106)) + (255,), width=int(n * 0.008))
    # a channel dropping into the lit strip
    w = int(n * 0.026)
    md.line([(n * 0.5, n * 0.19), (n * 0.5, n * 0.33)], fill=neon + (255,), width=w)
    md.polygon([(n * 0.445, n * 0.29), (n * 0.555, n * 0.29), (n * 0.5, n * 0.355)], fill=neon + (255,))
    dot(md, n * 0.5, n * 0.19, w / 2, neon + (255,))
    glow(im, mark, n * 0.018, 0.6)


# ---------------------------------------------------------------- ZAFRIR Oriental Guitar
def star_pts(cx, cy, R, rot):
    return [(cx + R * math.cos(rot + k * math.pi / 2), cy + R * math.sin(rot + k * math.pi / 2)) for k in range(4)]


def guitar(im, n, neon):
    cx, cy = n * 0.5, n * 0.5
    halo, hd = layer(n)
    hd.ellipse([cx - n * 0.17, cy - n * 0.17, cx + n * 0.17, cy + n * 0.17], fill=neon + (70,))
    im.alpha_composite(halo.filter(ImageFilter.GaussianBlur(n * 0.05)))
    mark, md = layer(n)
    R = n * 0.30
    w = int(n * 0.017)
    for rot in (math.pi / 4, 0):
        p = star_pts(cx, cy, R, rot)
        md.line(p + [p[0]], fill=neon + (255,), width=w, joint="curve")
    # the soundhole with a rosette ring
    rr = n * 0.115
    md.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], fill=(6, 7, 9, 255), outline=neon + (255,), width=int(n * 0.012))
    r2 = rr + n * 0.028
    for k in range(16):
        a = k * math.pi / 8
        dot(md, cx + r2 * math.cos(a), cy + r2 * math.sin(a), n * 0.0075, neon + (255,))
    # six strings, top to bottom, over the hole
    for k in range(6):
        x = cx + (k - 2.5) * n * 0.03
        md.line([(x, cy - n * 0.25), (x, cy + n * 0.25)], fill=WHITE + (235,), width=max(2, int(n * 0.0065)))
    glow(im, mark, n * 0.014, 0.55)


# ---------------------------------------------------------------- ZAFRIR African Voices
def voices(im, n, neon):
    cx, cy = n * 0.5, n * 0.5
    halo, hd = layer(n)
    hd.ellipse([cx - n * 0.2, cy - n * 0.2, cx + n * 0.2, cy + n * 0.2], fill=neon + (85,))
    im.alpha_composite(halo.filter(ImageFilter.GaussianBlur(n * 0.06)))
    mark, md = layer(n)
    # the ring of sun rays
    for k in range(28):
        a = k * 2 * math.pi / 28
        r0, r1 = n * (0.262 if k % 2 else 0.248), n * 0.305
        md.line([(cx + r0 * math.cos(a), cy + r0 * math.sin(a)), (cx + r1 * math.cos(a), cy + r1 * math.sin(a))],
                fill=neon + (255 if k % 2 == 0 else 160,), width=int(n * 0.011))
    # a singer in profile, head thrown back, mouth open (facing right, up)
    head = [(0.335, 0.47), (0.35, 0.40), (0.39, 0.345), (0.45, 0.315), (0.505, 0.315), (0.545, 0.335),
            (0.565, 0.365), (0.598, 0.385), (0.585, 0.405), (0.60, 0.43),          # brow, nose
            (0.585, 0.445), (0.615, 0.455), (0.575, 0.478),                        # lip, the open mouth
            (0.60, 0.50), (0.585, 0.525), (0.555, 0.545),                          # lower lip, chin
            (0.525, 0.575), (0.535, 0.665), (0.40, 0.665), (0.385, 0.575), (0.345, 0.53)]  # jaw, neck, nape
    tilt, px, py = math.radians(-24), 0.47, 0.70                       # the head thrown back, turning on the neck
    rot = lambda x, y: (n * (px + (x - px) * math.cos(tilt) - (y - py) * math.sin(tilt) + 0.035),
                        n * (py + (x - px) * math.sin(tilt) + (y - py) * math.cos(tilt) - 0.005))
    md.polygon([rot(x, y) for x, y in head], fill=WHITE + (255,))
    ex, ey = rot(0.535, 0.375)
    md.line([(ex - n * 0.014, ey), (ex + n * 0.008, ey + n * 0.006)], fill=(11, 13, 16, 255), width=int(n * 0.008))  # the eye, shut
    # the call, out of the mouth and up to the sky
    ox, oy = rot(0.60, 0.463)
    for k, rad in enumerate((0.055, 0.10, 0.145)):
        r = n * rad
        md.arc([ox - r, oy - r, ox + r, oy + r], -95, -15, fill=neon + (255 - k * 50,), width=int(n * 0.019))
    glow(im, mark, n * 0.016, 0.6)


ICONS = [
    ("RoneControl", "#52FF45", control),
    ("RoneStemSorter", "#9FE84A", stemsorter),
    ("RoneChannels", "#9DB2FF", channels),
    ("ZafrirGuitar", "#D8A953", guitar),
    ("ZafrirVoices", "#F2A33A", voices),
]


def draw(fn, accent, size):
    n = size * S
    neon = hexrgb(accent)
    im = frame(n, neon)
    fn(im, n, neon)
    return im.resize((size, size), Image.LANCZOS)


if __name__ == "__main__":
    for id_, acc, fn in ICONS:
        draw(fn, acc, 256).save(OUT / f"{id_}_icon.png")
    for id_ in FROM_APPICON:
        Image.open(REPO / id_ / "Resources" / "AppIcon.png").convert("RGBA").resize((256, 256), Image.LANCZOS).save(OUT / f"{id_}_icon.png")
    print("written", len(ICONS) + len(FROM_APPICON))
