"""Makes reEye's own art: the emblem, the home screen tile and the README's pictures.
  art-src/emblem.svg        the emblem alone (a gold ring around an iris), the source of the others
  package/sce_sys/icon0.png the tile, 512x512
  docs/media/banner.jpg     the README's banner, 2000x560
  docs/media/social.jpg     GitHub's social preview, 1280x640 (Settings > General > Social preview)
With --background, a screenshot of your own (ideally one captured on the PS5 at 3840x2160) shows behind the banner's
right side and the social preview, darkened, as in reKing's and reSplit2's. Without it the background is drawn.
Needs rsvg-convert (librsvg2-bin), Pillow and numpy, and the Inter font (fonts-inter) for the lettering.
usage: python3 tools/mkbanner.py [--background screenshot.png] [--crop x0,y0,x1,y1]"""
import argparse, math, os, subprocess, tempfile
import numpy as np
from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GOLD = ('#fbe7a6', '#e4b54a', '#a8761f')   # light, mid, dark
INK, STEEL = '#06080d', '#1b222c'


def iris(cx, cy, r_out, r_in, blades=7, turn=-18.0):
    """An iris diaphragm: each blade is the wedge between two neighbouring sides of the aperture polygon, carried
    out to the ring."""
    a0 = math.radians(turn)
    v = [(cx + r_in * math.cos(a0 + 2 * math.pi * i / blades), cy + r_in * math.sin(a0 + 2 * math.pi * i / blades))
         for i in range(blades)]

    def out(p, q):  # where the ray p -> q meets the ring
        dx, dy = q[0] - p[0], q[1] - p[1]
        fx, fy = p[0] - cx, p[1] - cy
        a, b, c = dx * dx + dy * dy, 2 * (fx * dx + fy * dy), fx * fx + fy * fy - r_out * r_out
        t = (-b + math.sqrt(b * b - 4 * a * c)) / (2 * a)
        return p[0] + t * dx, p[1] + t * dy

    ends = [out(v[i], v[(i + 1) % blades]) for i in range(blades)]
    paths = []
    for i in range(blades):
        vi, vn, pi, pp = v[i], v[(i + 1) % blades], ends[i], ends[i - 1]
        paths.append(f'M{vi[0]:.1f},{vi[1]:.1f} L{vn[0]:.1f},{vn[1]:.1f} L{pi[0]:.1f},{pi[1]:.1f} '
                     f'A{r_out},{r_out} 0 0 0 {pp[0]:.1f},{pp[1]:.1f} Z')
    return paths


def emblem(size=512, cx=256, cy=256, scale=1.0, uid='e'):
    """The emblem's SVG elements (defs and drawing) for a 512-unit square, scaled and placed at (cx, cy)."""
    s = scale
    defs = f'''
    <linearGradient id="{uid}gold" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0" stop-color="{GOLD[0]}"/><stop offset="0.45" stop-color="{GOLD[1]}"/>
      <stop offset="1" stop-color="{GOLD[2]}"/>
    </linearGradient>
    <radialGradient id="{uid}blade" cx="50%" cy="50%" r="50%">
      <stop offset="0.3" stop-color="#3a4452"/><stop offset="1" stop-color="#161b23"/>
    </radialGradient>
    <radialGradient id="{uid}pupil" cx="50%" cy="50%" r="50%">
      <stop offset="0" stop-color="#fff4cf" stop-opacity="0.95"/>
      <stop offset="0.25" stop-color="#f0c45c" stop-opacity="0.55"/>
      <stop offset="1" stop-color="#7a4f0c" stop-opacity="0"/>
    </radialGradient>
    <filter id="{uid}glow" x="-40%" y="-40%" width="180%" height="180%">
      <feGaussianBlur stdDeviation="{7 * s:.1f}" result="b"/>
      <feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge>
    </filter>
    <clipPath id="{uid}clip"><circle cx="0" cy="0" r="150"/></clipPath>'''
    blades = ''.join(
        f'<path d="{d}" fill="url(#{uid}blade)" stroke="{GOLD[1]}" stroke-opacity="0.55" stroke-width="2.2" '
        f'stroke-linejoin="round" opacity="{0.92 if i % 2 else 1.0}"/>'
        for i, d in enumerate(iris(0, 0, 152, 54)))
    ticks = ''.join(
        f'<line x1="0" y1="-206" x2="0" y2="-232" transform="rotate({a})"/>' for a in (0, 90, 180, 270))
    small = ''.join(
        f'<line x1="0" y1="-208" x2="0" y2="-218" transform="rotate({a})"/>' for a in range(0, 360, 15) if a % 90)
    body = f'''
    <g transform="translate({cx},{cy}) scale({s})">
      <circle r="204" fill="none" stroke="{GOLD[1]}" stroke-opacity="0.22" stroke-width="2"/>
      <g stroke="{GOLD[1]}" stroke-width="7" stroke-linecap="round">{ticks}</g>
      <g stroke="{GOLD[1]}" stroke-opacity="0.45" stroke-width="3" stroke-linecap="round">{small}</g>
      <circle r="164" fill="{INK}"/>
      <g clip-path="url(#{uid}clip)">{blades}</g>
      <circle r="60" fill="url(#{uid}pupil)"/>
      <circle r="12" fill="#fff6dc" filter="url(#{uid}glow)"/>
      <circle r="172" fill="none" stroke="url(#{uid}gold)" stroke-width="26" filter="url(#{uid}glow)"/>
      <circle r="183" fill="none" stroke="#fff3c4" stroke-opacity="0.35" stroke-width="2"/>
      <circle r="160" fill="none" stroke="{INK}" stroke-opacity="0.8" stroke-width="3"/>
    </g>'''
    return defs, body


def svg(w, h, defs, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">'
            f'<defs>{defs}</defs>{body}</svg>')


def render(src, w, h):
    with tempfile.TemporaryDirectory() as d:
        s, p = os.path.join(d, 'a.svg'), os.path.join(d, 'a.png')
        open(s, 'w').write(src)
        subprocess.run(['rsvg-convert', '-w', str(w), '-h', str(h), '-o', p, s], check=True)
        return Image.open(p).convert('RGBA')


def backdrop(w, h, shot, crop, focus):
    """The dark background: a screenshot of yours (darkened and fading into ink at the left), or a drawn one."""
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    ink = np.array([6, 8, 13], np.float32)
    if shot:
        im = Image.open(shot).convert('RGB')
        if crop:
            im = im.crop(crop)
        r = max(w / im.width, h / im.height)
        im = im.resize((math.ceil(im.width * r), math.ceil(im.height * r)), Image.LANCZOS)
        x0 = int((im.width - w) * focus)
        im = np.asarray(im.crop((x0, (im.height - h) // 2, x0 + w, (im.height - h) // 2 + h)), np.float32)
        fade = np.clip((xx / w - 0.28) / 0.42, 0, 1)[..., None]                # ink on the left, picture on the right
        pic = im * 0.55
        base = ink + (pic - ink) * fade
    else:
        d = np.hypot((xx - w * 0.78) / w, (yy - h * 0.45) / h * (h / w) * 1.6)
        glow = np.clip(1 - d / 0.55, 0, 1) ** 2
        base = ink + glow[..., None] * np.array([26, 30, 40], np.float32)
        # faint scan lines and a film grain, so the dark isn't flat
        base += ((yy % 4) < 1)[..., None] * 2.0
        base += np.random.default_rng(7).normal(0, 1.6, (h, w, 1))
    vignette = 1 - 0.35 * np.clip(np.hypot(xx / w - 0.5, yy / h - 0.5) * 1.6 - 0.25, 0, 1)
    return Image.fromarray(np.clip(base * vignette[..., None], 0, 255).astype(np.uint8)).convert('RGBA')


def lettering(w, h, x, y, size, sub_size, uid='t'):
    defs = f'''
    <linearGradient id="{uid}g" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#fff3c8"/><stop offset="0.55" stop-color="{GOLD[1]}"/>
      <stop offset="1" stop-color="{GOLD[2]}"/>
    </linearGradient>
    <linearGradient id="{uid}w" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#ffffff"/><stop offset="1" stop-color="#c9d1dc"/>
    </linearGradient>
    <filter id="{uid}s" x="-10%" y="-30%" width="120%" height="160%">
      <feDropShadow dx="0" dy="{size * 0.04:.1f}" stdDeviation="{size * 0.05:.1f}" flood-color="#000" flood-opacity="0.7"/>
    </filter>'''
    font = "font-family=\"Inter Display, Inter, DejaVu Sans, sans-serif\""
    body = f'''
    <text x="{x}" y="{y}" {font} font-weight="800" font-size="{size}" letter-spacing="{-size * 0.02:.1f}"
          filter="url(#{uid}s)"><tspan fill="url(#{uid}w)">re</tspan><tspan fill="url(#{uid}g)">Eye</tspan></text>
    <text x="{x + size * 0.04:.0f}" y="{y + sub_size * 2.2:.0f}" {font} font-weight="500" font-size="{sub_size}"
          fill="#d9dee6" filter="url(#{uid}s)"><tspan fill="{GOLD[1]}" font-weight="700">GoldenEye 007</tspan
          ><tspan dx="{sub_size * 0.6:.0f}" fill="#7d8796">·</tspan><tspan dx="{sub_size * 0.6:.0f}">Xbox 360</tspan
          ><tspan dx="{sub_size * 0.6:.0f}" fill="#7d8796">·</tspan><tspan dx="{sub_size * 0.6:.0f}">native on PS5</tspan></text>'''
    return defs, body


def bar(img, h=8):  # the gold line along the bottom, as on the other ports' banners
    w = img.width
    t = np.linspace(0, 1, w)[None, :, None]
    a, b = np.array([168, 118, 31]), np.array([251, 231, 166])
    line = (a + (b - a) * (0.5 - 0.5 * np.cos(t * 2 * math.pi))).repeat(h, 0)
    img.paste(Image.fromarray(line.astype(np.uint8)), (0, img.height - h))
    return img


def picture(w, h, shot, crop, focus, em_x, em_y, em_scale, tx, ty, size, sub):
    img = backdrop(w, h, shot, crop, focus)
    # a soft dark halo behind the emblem and the lettering keeps them readable over any picture
    halo = Image.new('L', (w, h), 0)
    hp = np.zeros((h, w), np.float32)
    yy, xx = np.mgrid[0:h, 0:w]
    hp += np.clip(1 - np.hypot(xx - em_x, yy - em_y) / (em_scale * 330), 0, 1)
    halo = Image.fromarray((hp * 150).astype(np.uint8)).filter(ImageFilter.GaussianBlur(30))
    img.paste(Image.new('RGBA', (w, h), (0, 0, 0, 255)), (0, 0), halo)
    ed, eb = emblem(cx=em_x, cy=em_y, scale=em_scale)
    if not shot:  # the drawn background: a faint scope reticle off to the right
        rx, ry, rr = w * 0.86, h * 0.5, h * 0.62
        ticks = ''.join(f'<line x1="{rx + math.cos(math.radians(a)) * rr * 0.93:.1f}" '
                        f'y1="{ry + math.sin(math.radians(a)) * rr * 0.93:.1f}" '
                        f'x2="{rx + math.cos(math.radians(a)) * rr * (0.86 if a % 90 else 0.7):.1f}" '
                        f'y2="{ry + math.sin(math.radians(a)) * rr * (0.86 if a % 90 else 0.7):.1f}"/>'
                        for a in range(0, 360, 10))
        eb = (f'<g fill="none" stroke="{GOLD[1]}" stroke-opacity="0.10" stroke-width="2">'
              f'<circle cx="{rx:.0f}" cy="{ry:.0f}" r="{rr:.0f}"/><circle cx="{rx:.0f}" cy="{ry:.0f}" r="{rr * 0.93:.0f}"/>'
              f'<circle cx="{rx:.0f}" cy="{ry:.0f}" r="{rr * 0.45:.0f}"/>{ticks}'
              f'<line x1="{rx - rr * 1.6:.0f}" y1="{ry:.0f}" x2="{rx - rr * 0.5:.0f}" y2="{ry:.0f}"/>'
              f'<line x1="{rx:.0f}" y1="{ry - rr * 1.3:.0f}" x2="{rx:.0f}" y2="{ry - rr * 0.5:.0f}"/>'
              f'<line x1="{rx:.0f}" y1="{ry + rr * 0.5:.0f}" x2="{rx:.0f}" y2="{ry + rr * 1.3:.0f}"/></g>') + eb
    ld, lb = lettering(w, h, tx, ty, size, sub)
    img.alpha_composite(render(svg(w, h, ed + ld, eb + lb), w, h))
    return bar(img.convert('RGB'))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--background')
    ap.add_argument('--crop', help='x0,y0,x1,y1 of the screenshot to use')
    ap.add_argument('--focus', type=float, default=0.6, help='0 = the screenshot\'s left edge, 1 = its right edge')
    a = ap.parse_args()
    crop = tuple(int(v) for v in a.crop.split(',')) if a.crop else None

    os.makedirs(os.path.join(ROOT, 'art-src'), exist_ok=True)
    os.makedirs(os.path.join(ROOT, 'docs', 'media'), exist_ok=True)
    d, b = emblem()
    open(os.path.join(ROOT, 'art-src', 'emblem.svg'), 'w').write(svg(512, 512, d, b) + '\n')

    # the tile: the emblem over ink, the name under it
    td = d + f'''<radialGradient id="tbg" cx="50%" cy="42%" r="70%">
      <stop offset="0" stop-color="#1d2531"/><stop offset="0.65" stop-color="#0a0e15"/><stop offset="1" stop-color="{INK}"/>
    </radialGradient>'''
    ld, lb = lettering(512, 512, 0, 0, 1, 1)  # only for its gradients
    tb = (f'<rect width="512" height="512" fill="url(#tbg)"/>' + emblem(cx=256, cy=222, scale=0.82, uid='i')[1] +
          '<text x="256" y="474" text-anchor="middle" font-family="Inter Display, Inter, DejaVu Sans, sans-serif" '
          'font-weight="800" font-size="72" letter-spacing="-1"><tspan fill="url(#tw)">re</tspan>'
          '<tspan fill="url(#tg)">Eye</tspan></text>')
    tile = render(svg(512, 512, td + emblem(uid='i')[0] + ld, tb), 512, 512).convert('RGB')
    tile.save(os.path.join(ROOT, 'package', 'sce_sys', 'icon0.png'), optimize=True)

    banner = picture(2000, 560, a.background, crop, a.focus, 290, 272, 0.6, 500, 300, 190, 46)
    banner.save(os.path.join(ROOT, 'docs', 'media', 'banner.jpg'), quality=90, optimize=True, progressive=True)
    social = picture(1280, 640, a.background, crop, a.focus, 210, 312, 0.5, 375, 335, 148, 33)
    social.save(os.path.join(ROOT, 'docs', 'media', 'social.jpg'), quality=90, optimize=True, progressive=True)
    print('wrote art-src/emblem.svg, package/sce_sys/icon0.png, docs/media/banner.jpg, docs/media/social.jpg')


if __name__ == '__main__':
    main()
