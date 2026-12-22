# Dessine l'icône (512x512) et le fond (1920x1080) de l'appli « Disc2Play » : un disque noir aux reflets irisés,
# sans logo de marque. Utilisation : python3 dessiner-icone.py <dossier sce_sys>
import math, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

def disque(taille, angle=0.6):
    im = Image.new("RGBA", (taille, taille), (0, 0, 0, 0))
    px = im.load(); r = taille / 2 - 2; c = taille / 2
    for y in range(taille):
        for x in range(taille):
            dx, dy = x - c, y - c; d = math.hypot(dx, dy)
            if d > r or d < r * 0.15: continue
            if d < r * 0.32: px[x, y] = (78, 82, 96, 255); continue
            a = math.atan2(dy, dx) + angle
            reflet = abs(math.cos(a)) ** 10
            t = (d / r) ** 2 * 6 + angle
            px[x, y] = (int(16 + reflet * (90 + 70 * math.sin(t))), int(16 + reflet * (90 + 70 * math.sin(t + 2.1))),
                        int(24 + reflet * (110 + 70 * math.sin(t + 4.2))), 255)
    return im

def fond(w, h):
    im = Image.new("RGB", (w, h)); d = ImageDraw.Draw(im)
    for y in range(h):
        k = y / h
        d.line([(0, y), (w, y)], fill=(int(14 - 10 * k), int(16 - 12 * k), int(40 - 30 * k)))
    return im

def police(t):
    for p in ("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf"):
        try: return ImageFont.truetype(p, t)
        except OSError: pass
    return ImageFont.load_default()

out = sys.argv[1]
ic = fond(512, 512).convert("RGBA")
dq = disque(360)
ombre = Image.new("RGBA", (512, 512), (0, 0, 0, 0)); ombre.paste((0, 0, 0, 160), (80, 46, 440, 406), dq)
ic.alpha_composite(ombre.filter(ImageFilter.GaussianBlur(10)))
ic.alpha_composite(dq, (76, 30))
d = ImageDraw.Draw(ic); f = police(72)
txt = "DISC2PLAY"; w = d.textlength(txt, font=f)
d.text(((512 - w) / 2, 404), txt, font=f, fill=(240, 244, 255))
ic.convert("RGB").save(f"{out}/icon0.png")

bg = fond(1920, 1080).convert("RGBA")
grand = disque(900, 1.1)
bg.alpha_composite(grand, (1100, 90))
voile = Image.new("RGBA", (1920, 1080), (8, 8, 20, 120)); bg.alpha_composite(voile)
bg.convert("RGB").save(f"{out}/pic1.png")
print("icone et fond dessines")
