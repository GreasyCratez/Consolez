"""Consolez: flat print for the 3D pedal's top face (modeled on the classic warm chocolate-brown console organ pedal).

    python tools/face_paint.py -> tools/chassis/face.png

White powder-coat outer margin around a rich dark chocolate-walnut faceplate with warm cream-tan border and rules,
diagonal tan/cream hairline engraving of a vintage mahogany console organ + spinning vinyl disc on its music desk
(our GreasyCratez spin), tall white-outlined arched C-emblem + 9, orange-red LED to the right of the 9, our
consolez / organ machine wordmark, the ruled 1..9 voice list, and the Greasy.wtf mark (tools/gc_mark.py).
"""
import math
import os

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

import face_geom as G
import gc_mark

HERE = os.path.dirname(os.path.abspath(__file__))
FONT_GEO = os.path.join(HERE, "fonts", "Montserrat-VF.ttf")
FONT_JURA = os.path.join(HERE, "fonts", "Jura-VF.ttf")
OUT = os.path.join(HERE, "chassis")

PS = 5
FACE_BG = (72, 34, 18)           # rich roasted chocolate-walnut brown (distinct from Organz's black!)
FACE_BG_DK = (54, 24, 12)
WHITE = (248, 243, 232)
CREAM = (228, 198, 152)
CREAM_DIM = (182, 146, 102)
ENGRAVE = (206, 166, 118)
ENGRAVE_SOFT = (158, 118, 76)

LIST_TEXT = ["TONE WHEEL", "PROG", "COMPACT", "SHIMMER", "HEAVY ROCK", "TAPE FLUTES", "DEEP SWELL", "SOUL PERC", "SPACE REED"]


def vfont(path, size, wght=None):
    f = ImageFont.truetype(path, int(round(size)))
    if wght is not None:
        f.set_variation_by_axes([wght])
    return f


def rgba(rgb, a=255):
    return tuple(rgb) + (a,)


def draw_console_engraving(im, bx0, by0, bx1, by1):
    """Diagonal warm cream-tan hairline engraving of a classic console organ keyboard & pedalboard + vinyl emblem."""
    lay = Image.new("RGBA", im.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(lay, "RGBA")

    ux, uy = 0.80, -0.56
    vx, vy = 0.50, 0.72
    ox, oy = 38.0, 408.0

    def pt(a, b):
        return ((ox + a * ux + b * vx) * PS, (oy + a * uy + b * vy) * PS)

    # Console dual manuals + preset reverse-color keys
    for m_off, w_len, k_depth in ((0.0, 276.0, 40.0), (52.0, 276.0, 40.0)):
        quad = [pt(0, m_off), pt(w_len, m_off), pt(w_len, m_off + k_depth), pt(0, m_off + k_depth)]
        d.polygon(quad, fill=rgba(FACE_BG_DK, 85), outline=rgba(ENGRAVE, 195))
        d.line(quad + [quad[0]], fill=rgba(ENGRAVE, 210), width=int(1.6 * PS))
        step = 11.4
        nk = int(w_len / step)
        for k in range(1, nk):
            d.line([pt(k * step, m_off), pt(k * step, m_off + k_depth)], fill=rgba(ENGRAVE_SOFT, 185), width=int(1.1 * PS))
        for k in range(nk - 1):
            if k % 7 in (0, 1, 3, 4, 5):
                u0 = (k + 1) * step
                bk = [pt(u0 - 3.3, m_off), pt(u0 + 3.3, m_off), pt(u0 + 3.3, m_off + k_depth * 0.60), pt(u0 - 3.3, m_off + k_depth * 0.60)]
                d.polygon(bk, fill=rgba(ENGRAVE_SOFT, 165), outline=rgba(ENGRAVE, 200))

    # Rocker tabs & wood-panel fascia above upper manual
    rail = [pt(0, -32), pt(276, -32), pt(276, -4), pt(0, -4)]
    d.line(rail + [rail[0]], fill=rgba(ENGRAVE, 195), width=int(1.5 * PS))
    for k in range(14):
        u = 10 + k * 19
        tab = [pt(u, -26), pt(u + 12, -26), pt(u + 12, -10), pt(u, -10)]
        d.line(tab + [tab[0]], fill=rgba(ENGRAVE, 180), width=int(1.1 * PS))

    # Concentric resonance rings around LED + GreasyCratez spinning vinyl record etched on lower console cheek
    for cx, cy, rad in ((274, 264, 46), (274, 264, 33), (274, 264, 21), (316, 224, 15), (242, 220, 18)):
        d.ellipse([(cx - rad) * PS, (cy - rad) * PS, (cx + rad) * PS, (cy + rad) * PS],
                  outline=rgba(ENGRAVE, 160), width=int(1.3 * PS))
    for r in range(8, 46, 5):
        d.ellipse([(98 - r) * PS, (472 - r) * PS, (98 + r) * PS, (472 + r) * PS],
                  outline=rgba(ENGRAVE_SOFT, 155), width=int(1.1 * PS))

    clip = Image.new("L", im.size, 0)
    ImageDraw.Draw(clip).rounded_rectangle([(bx0 + 8) * PS, (by0 + 8) * PS, (bx1 - 8) * PS, (by1 - 8) * PS],
                                           radius=22 * PS, fill=255)
    lay.putalpha(ImageChops.multiply(lay.getchannel("A"), clip))
    im.alpha_composite(lay)


def outline_mask(m, outer_r=2.5, inner_r=1.3):
    """Fast, buttery anti-aliased stroke around a binary mask."""
    dil = m.filter(ImageFilter.GaussianBlur(outer_r * PS)).point(lambda v: 0 if v < 46 else (255 if v > 96 else int((v - 46) * 255 / 50)))
    ero = m.filter(ImageFilter.GaussianBlur(inner_r * PS)).point(lambda v: 0 if v < 168 else (255 if v > 218 else int((v - 168) * 255 / 50)))
    return ImageChops.subtract(dil, ero)


def draw_hero(im):
    """Bespoke outlined triple-drawbar console emblem + tall 9 (no model codes) + consolez / organ machine beneath."""
    m = Image.new("L", im.size, 0)
    dm = ImageDraw.Draw(m)
    # Bespoke vintage organ console cabinet & 3 drawbar pipes crest (54..148, 186..356) — distinct from any model code!
    dm.rounded_rectangle([54 * PS, 186 * PS, 148 * PS, 356 * PS], radius=24 * PS, fill=255)
    # Three recessed vertical drawbar slots (staggered 888 organ registration silhouette!)
    dm.rounded_rectangle([70 * PS, 206 * PS, 84 * PS, 312 * PS], radius=6 * PS, fill=0)
    dm.rounded_rectangle([94 * PS, 206 * PS, 108 * PS, 336 * PS], radius=6 * PS, fill=0)
    dm.rounded_rectangle([118 * PS, 206 * PS, 132 * PS, 294 * PS], radius=6 * PS, fill=0)

    # Tall geometric '9' (160..236, 186..356) — clean solid sweeping bottom hook
    nx0, nx1, ny0, ny1 = 160, 236, 186, 356
    dm.rounded_rectangle([nx0 * PS, ny0 * PS, nx1 * PS, 286 * PS], radius=30 * PS, fill=255)
    dm.rounded_rectangle([206 * PS, 240 * PS, nx1 * PS, ny1 * PS], radius=14 * PS, fill=255)
    dm.rounded_rectangle([nx0 * PS, 322 * PS, nx1 * PS, ny1 * PS], radius=18 * PS, fill=255)
    dm.rounded_rectangle([(nx0 + 22) * PS, (ny0 + 20) * PS, (nx1 - 22) * PS, (286 - 20) * PS], radius=12 * PS, fill=0)
    dm.rounded_rectangle([(nx0 - 4) * PS, 286 * PS, 206 * PS, 322 * PS], radius=6 * PS, fill=0)

    body = Image.new("RGBA", im.size, (58, 26, 13, 135))
    body.putalpha(ImageChops.multiply(m, Image.new("L", im.size, 135)))
    im.alpha_composite(body)

    out = Image.new("RGBA", im.size, rgba(WHITE))
    out.putalpha(outline_mask(m))
    im.alpha_composite(out)

    # Clean knocked-out "consolez / organ machine" plaque UNDERNEATH the emblem (zero overlap with voice list!)
    d = ImageDraw.Draw(im, "RGBA")
    d.rounded_rectangle([52 * PS, 368 * PS, 240 * PS, 428 * PS], radius=8 * PS, fill=(64, 30, 16, 238),
                        outline=rgba(CREAM_DIM, 165), width=int(1.3 * PS))
    d.text((146 * PS, 389 * PS), "consolez", font=vfont(FONT_JURA, 30 * PS, 700), fill=rgba(WHITE), anchor="mm")
    d.text((146 * PS, 415 * PS), "organ machine", font=vfont(FONT_JURA, 16.5 * PS, 600), fill=rgba(CREAM), anchor="mm")


def draw_text_rot90(im, xy, s, fnt, colour):
    pad = 8 * PS
    asc, desc = fnt.getmetrics()
    w = int(fnt.getlength(s)) + 2 * pad
    h = asc + desc + 2 * pad
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).text((pad, pad + asc), s, font=fnt, fill=255, anchor="ls")
    m = m.rotate(90, expand=True, resample=Image.BICUBIC)
    lay = Image.new("RGBA", m.size, rgba(colour))
    lay.putalpha(m)
    im.alpha_composite(lay, (int(xy[0] * PS - m.width // 2), int(xy[1] * PS - m.height // 2)))


def paint():
    W, H = G.FW, G.FH
    im = Image.new("RGBA", (W * PS, H * PS), G.ENAMEL + (255,))
    d = ImageDraw.Draw(im, "RGBA")

    bx0, by0, bx1, by1 = 18, 18, W - 18, H - 18
    d.rounded_rectangle([bx0 * PS, by0 * PS, bx1 * PS, by1 * PS], radius=28 * PS, fill=rgba(FACE_BG))
    draw_console_engraving(im, bx0, by0, bx1, by1)

    d = ImageDraw.Draw(im, "RGBA")
    d.rounded_rectangle([(bx0 + 6) * PS, (by0 + 6) * PS, (bx1 - 6) * PS, (by1 - 6) * PS],
                        radius=24 * PS, outline=rgba(CREAM), width=int(2.4 * PS))

    f_side = vfont(FONT_GEO, 14 * PS, 800)
    for x, y, s, col in ((bx0 + 6, 294, "DRY", CREAM), (bx0 + 6, 386, "OUTPUT", CREAM),
                         (bx0 + 6, 478, "ORGAN", CREAM), (bx1 - 6, 394, "INPUT", WHITE)):
        d.rectangle([(x - 9) * PS, (y - 34) * PS, (x + 9) * PS, (y + 34) * PS], fill=rgba(FACE_BG))
        draw_text_rot90(im, (x, y), s, f_side, col)

    py = 40
    d.text((226 * PS, py * PS), "9V", font=vfont(FONT_GEO, 15 * PS, 800), fill=rgba(WHITE), anchor="rm")
    d.ellipse([236 * PS, (py - 8) * PS, 252 * PS, (py + 8) * PS], outline=rgba(WHITE), width=int(2.0 * PS))
    d.ellipse([241 * PS, (py - 3) * PS, 247 * PS, (py + 3) * PS], fill=rgba(WHITE))
    d.line([(230 * PS, py * PS), (236 * PS, py * PS)], fill=rgba(WHITE), width=int(1.8 * PS))
    d.text((259 * PS, py * PS), "+", font=vfont(FONT_GEO, 15 * PS, 800), fill=rgba(WHITE), anchor="lm")

    draw_hero(im)

    d = ImageDraw.Draw(im, "RGBA")
    fb, fg = vfont(FONT_GEO, 17 * PS, 800), vfont(FONT_GEO, 17 * PS, 700)
    xs = [G.KNOBS[n][0] for n in ("Dry", "Organ", "Mod", "Click")]
    ly = G.NAME_V
    d.text((xs[0] * PS, ly * PS), "DRY", font=fg, fill=rgba(CREAM), anchor="mm")
    d.text((((xs[0] + xs[1]) / 2.0) * PS, ly * PS), "VOL", font=fb, fill=rgba(WHITE), anchor="mm")
    d.text((xs[1] * PS, ly * PS), "ORGAN", font=fg, fill=rgba(CREAM), anchor="mm")
    d.text((xs[2] * PS, ly * PS), "MOD", font=fb, fill=rgba(CREAM), anchor="mm")
    d.text((xs[3] * PS, ly * PS), "CLICK", font=fb, fill=rgba(CREAM), anchor="mm")

    fnum = vfont(FONT_GEO, 15.5 * PS, 800)
    for k in range(9):
        ang = math.radians(-90 - G.VOICE_SWEEP / 2 + G.VOICE_SWEEP / 8 * k)
        tx = G.VOICE_C[0] + math.cos(ang) * G.VOICE_NUM_R
        ty = G.VOICE_C[1] + math.sin(ang) * G.VOICE_NUM_R
        d.ellipse([(tx - 10) * PS, (ty - 10) * PS, (tx + 10) * PS, (ty + 10) * PS], fill=(64, 30, 16, 195))
        d.text((tx * PS, ty * PS), str(k + 1), font=fnum, fill=rgba(WHITE), anchor="mm")

    d.rounded_rectangle([(G.LIST_U - 6) * PS, (G.LIST_V - 4) * PS, (G.LIST_U + G.LIST_W + 4) * PS, (G.LIST_V + 9 * G.LIST_PITCH + 2) * PS],
                        radius=6 * PS, fill=(62, 28, 15, 224))
    flist = vfont(FONT_GEO, 14.2 * PS, 700)
    fnum_l = vfont(FONT_GEO, 14.2 * PS, 800)
    for k, name in enumerate(LIST_TEXT):
        y0 = G.LIST_V + k * G.LIST_PITCH
        yc = y0 + G.LIST_H * 0.46
        d.text(((G.LIST_U + 8) * PS, yc * PS), str(k + 1), font=fnum_l, fill=rgba(CREAM), anchor="mm")
        d.text(((G.LIST_U + 22) * PS, yc * PS), name, font=flist, fill=rgba(WHITE), anchor="lm")
        px, py_ = G.PIPS[k]
        d.ellipse([(px - 3.2) * PS, (py_ - 3.2) * PS, (px + 3.2) * PS, (py_ + 3.2) * PS], fill=rgba(CREAM_DIM, 120))
        d.line([(G.LIST_U * PS, (y0 + G.LIST_H - 1.5) * PS), ((G.LIST_U + G.LIST_W - 4) * PS, (y0 + G.LIST_H - 1.5) * PS)],
               fill=rgba(CREAM_DIM, 180), width=int(1.0 * PS))

    cx0 = W / 2.0
    m = gc_mark.mask(int(G.MARK_W * PS))
    lay = Image.new("RGBA", m.size, rgba(WHITE))
    lay.putalpha(m)
    im.alpha_composite(lay, (int((cx0 - G.MARK_W / 2.0) * PS), int(G.MARK_V * PS)))
    d = ImageDraw.Draw(im, "RGBA")
    d.text((cx0 * PS, G.TAG_V * PS), "CRATE-DUG FILTH  \u00b7  MADE FOR MPC",
           font=vfont(FONT_GEO, 11.5 * PS, 600), fill=rgba(CREAM), anchor="mm")

    return im.convert("RGB")


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    paint().save(os.path.join(OUT, "face.png"))
    print("face_paint: tools/chassis/face.png")
