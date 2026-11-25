#!/usr/bin/env python3
# Genera las viñetas de historia y la pantalla final traducidas a partir de los TGA originales.
# Uso: python3 tools/story/make_story.py datapacks/original/texture
# Crea story1_es.png ... story8_it.png y congrats_es.png ... en esa carpeta.
# Con --overlay CARPETA crea en su lugar solo capas RGBA con el texto traducido
# (transparentes fuera de la franja del texto) para la versión launcher: el motor
# las pinta encima de las imágenes originales de cada jugador (assets/storyfix/).
import sys, os
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont, ImageFilter
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from texts import STORY, CONGRATS
FONT = os.path.join(HERE, "SpecialElite.ttf")

def text_mask(rgb, y0, y1, x0=0, x1=None, thr=150):
    h, w, _ = rgb.shape
    x1 = x1 or w
    hsv = cv2.cvtColor(rgb, cv2.COLOR_RGB2HSV)
    v = hsv[:, :, 2].astype(int); s = hsv[:, :, 1].astype(int)
    m = np.zeros((h, w), np.uint8)
    sub = (v[y0:y1, x0:x1] > thr) & (s[y0:y1, x0:x1] < 90)
    m[y0:y1, x0:x1][sub] = 255
    return m

def clean(rgb, mask, grow=4):
    k = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (2*grow+1, 2*grow+1))
    big = cv2.dilate(mask, k)
    bgr = cv2.cvtColor(rgb, cv2.COLOR_RGB2BGR)
    out = cv2.inpaint(bgr, big, 6, cv2.INPAINT_TELEA)
    return cv2.cvtColor(out, cv2.COLOR_BGR2RGB), big

def fit_font(lines, size, maxw):
    while size > 12:
        f = ImageFont.truetype(FONT, size)
        if max((f.getlength(l) for l in lines if l), default=0) <= maxw:
            return f
        size -= 1
    return ImageFont.truetype(FONT, size)

def draw_block(img, lines, cx, cy, font, lh, fill=(238, 236, 226), shadow_box=True):
    img = img.convert("RGBA")
    n = len(lines)
    top = cy - lh * n / 2
    widths = [font.getlength(l) for l in lines]
    if shadow_box:
        sh = Image.new("RGBA", img.size, (0, 0, 0, 0))
        d = ImageDraw.Draw(sh)
        for i, l in enumerate(lines):
            if not l: continue
            y = top + i * lh
            d.rounded_rectangle([cx - widths[i]/2 - 14, y - 2, cx + widths[i]/2 + 14, y + lh + 2], 10, fill=(8, 7, 6, 150))
        sh = sh.filter(ImageFilter.GaussianBlur(7))
        img = Image.alpha_composite(img, sh)
    layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    for i, l in enumerate(lines):
        if not l: continue
        x = cx - widths[i] / 2; y = top + i * lh + (lh - font.size) / 2 - 2
        d.text((x + 2, y + 2), l, font=font, fill=(0, 0, 0, 200), stroke_width=3, stroke_fill=(0, 0, 0, 200))
    layer = layer.filter(ImageFilter.GaussianBlur(1.2))
    d = ImageDraw.Draw(layer)
    for i, l in enumerate(lines):
        if not l: continue
        x = cx - widths[i] / 2; y = top + i * lh + (lh - font.size) / 2 - 2
        d.text((x, y), l, font=font, fill=fill + (255,), stroke_width=1, stroke_fill=fill + (255,))
    img = Image.alpha_composite(img, layer)
    return img.convert("RGB")

OVERLAY = None   # carpeta de salida en modo --overlay
ORIG = {}        # nombre base -> RGB original (para calcular la capa)

def save_overlay(img, path):
    key = os.path.basename(path).rsplit("_", 1)[0]
    orig = ORIG[key]
    new = np.array(img.convert("RGB"))
    diff = np.any(new != orig, axis=2)
    rgba = np.zeros(new.shape[:2] + (4,), np.uint8)
    rgba[:, :, :3] = new
    rgba[:, :, 3] = np.where(diff, 255, 0).astype(np.uint8)
    rgba[~diff, :3] = 0
    out = os.path.join(OVERLAY, os.path.basename(path))
    Image.fromarray(rgba, "RGBA").save(out, optimize=True)

def save(img, path):
    if OVERLAY:
        return save_overlay(img, path)
    # paleta de 256 colores: ocupa ~1/3 y el cargador de PNG del port la admite
    img.quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG).save(path, optimize=True)

def do_story(tdir, n):
    src = os.path.join(tdir, "story%d.tga" % n)
    rgb = np.array(Image.open(src).convert("RGB"))
    ORIG["story%d" % n] = rgb
    m = text_mask(rgb, 395, 600)
    ys, xs = np.nonzero(m)
    y0, y1, x0, x1 = ys.min(), ys.max(), xs.min(), xs.max()
    cleaned, _ = clean(rgb, m)
    base = Image.fromarray(cleaned)
    nlines_en = {1: 3, 2: 2, 3: 2, 4: 1, 5: 1, 6: 1, 7: 3, 8: 6}[n]
    lh = max(22, min(30, (y1 - y0 + 6) / nlines_en))
    cx = (x0 + x1) / 2; cy = (y0 + y1) / 2 + 2
    for lang, lines in STORY[n].items():
        font = fit_font([l for l in lines], int(lh * 0.95), 740)
        out = draw_block(base, lines, cx, cy, font, lh)
        save(out, os.path.join(tdir, "story%d_%s.png" % (n, lang)))
    return (x0, y0, x1, y1, lh)

def do_congrats(tdir):
    rgb = np.array(Image.open(os.path.join(tdir, "congrats.tga")).convert("RGB"))
    ORIG["congrats"] = rgb
    m1 = text_mask(rgb, 20, 95, thr=140)
    m2 = text_mask(rgb, 515, 580, thr=120)
    cleaned, _ = clean(rgb, m1 | m2, grow=5)
    base = Image.fromarray(cleaned)
    for lang, (big, small) in CONGRATS.items():
        f1 = fit_font([big], 44, 560)
        img = draw_block(base, [big], 400, 58, f1, 52, fill=(205, 205, 200), shadow_box=False)
        f2 = fit_font([small], 30, 520)
        img = draw_block(img, [small], 400, 548, f2, 34, fill=(200, 196, 186), shadow_box=False)
        save(img, os.path.join(tdir, "congrats_%s.png" % lang))

if __name__ == "__main__":
    args = sys.argv[1:]
    if "--overlay" in args:
        i = args.index("--overlay")
        OVERLAY = args[i + 1]
        os.makedirs(OVERLAY, exist_ok=True)
        del args[i:i + 2]
    tdir = args[0]
    for n in range(1, 9):
        print(n, do_story(tdir, n))
    do_congrats(tdir)
