#!/usr/bin/env python3
# Recorta la plantilla de botones táctiles (plantilla.jpg) y monta assets/touch.png (1024x1024, con alfa).
# Atlas: cruceta 512x512 en (0,0); Saltar (512,0), Pegarse (768,0), Deslizarse (512,256), Pesado (768,256),
# Pausa (0,512), Menú (256,512); cada botón 256x256.
import sys, os
import numpy as np, cv2
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
src = np.array(Image.open(os.path.join(HERE, "plantilla.jpg")).convert("RGB"))
L = src.max(axis=2).astype(np.int32)

# (x0, y0, x1, y1) en la plantilla
BOXES = {
    "dpad":  (105, 185, 1165, 1255),
    "jump":  (1420, 305, 1925, 865),
    "stick": (1995, 305, 2490, 865),
    "slide": (1420, 870, 1925, 1375),
    "heavy": (1995, 870, 2490, 1375),
    "pause": (985, 35, 1260, 340),
    "menu":  (1325, 35, 1600, 330),
}
PLACE = {"dpad": (0, 0, 512), "jump": (512, 0, 256), "stick": (768, 0, 256), "slide": (512, 256, 256),
         "heavy": (768, 256, 256), "pause": (0, 512, 256), "menu": (256, 512, 256)}

def fill_holes(m):
    h, w = m.shape
    inv = (1 - m).astype(np.uint8) * 255
    mask = np.zeros((h + 2, w + 2), np.uint8)
    pad = np.pad(inv, 1, constant_values=255)
    cv2.floodFill(pad, None, (0, 0), 128)
    outside = pad[1:-1, 1:-1] == 128
    return (~outside).astype(np.uint8)

def cut(name):
    x0, y0, x1, y1 = BOXES[name]
    rgb = src[y0:y1, x0:x1].copy()
    lum = L[y0:y1, x0:x1].copy()
    if name == "dpad":
        lum[: 340 - y0, 990 - x0:] = 0          # la burbuja de pausa asoma por arriba a la derecha
    fg = (lum >= 16).astype(np.uint8)
    # cierra las rendijas del contorno y rellena el interior negro
    k = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (9, 9))
    fg = cv2.morphologyEx(fg, cv2.MORPH_CLOSE, k)
    fg = fill_holes(fg)
    k = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (5, 5))
    fg = cv2.morphologyEx(fg, cv2.MORPH_OPEN, k)
    n, lab, stats, _ = cv2.connectedComponentsWithStats(fg, 8)
    keep = np.zeros_like(fg)
    if n > 1:
        big = 1 + np.argmax(stats[1:, cv2.CC_STAT_AREA])
        for i in range(1, n):
            if i == big or stats[i, cv2.CC_STAT_AREA] > 1200:
                keep[lab == i] = 1
    fg = keep
    a = cv2.GaussianBlur(fg.astype(np.float32), (0, 0), 1.0)
    a = np.clip((a - 0.2) / 0.6, 0, 1)
    ys, xs = np.nonzero(fg)
    bx0, bx1, by0, by1 = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
    rgba = np.dstack([rgb, (a * 255).astype(np.uint8)])[by0:by1, bx0:bx1]
    return Image.fromarray(rgba, "RGBA")

atlas = Image.new("RGBA", (1024, 1024), (0, 0, 0, 0))
for name in BOXES:
    im = cut(name)
    x, y, size = PLACE[name]
    pad = 4
    sc = (size - 2 * pad) / max(im.size)
    im = im.resize((max(1, round(im.size[0] * sc)), max(1, round(im.size[1] * sc))), Image.LANCZOS)
    atlas.alpha_composite(im, (x + (size - im.size[0]) // 2, y + (size - im.size[1]) // 2))
out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "..", "..", "assets", "touch.png")
atlas.save(out, optimize=True)
print("ok", out)
