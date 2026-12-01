"""mkicons.py: the B-Spec themes' line icons (homebrew/common/bspec_icons.h), 20x20 4-bit masks drawn here at 8x and
downsampled. Original line art in the style of the B-Spec e-reader UI. Order = home slots (screens.c home_labels)."""
import os
from PIL import Image, ImageDraw
N, S = 20, 8
OUT = os.path.join(os.path.dirname(__file__), '..', 'homebrew', 'common', 'bspec_icons.h')

def make(kind, N=N):
    im = Image.new('L', (N * S, N * S), 0); d = ImageDraw.Draw(im)
    k = S * N / 22.0; P = lambda a, b: (a * k, b * k); w = int(1.9 * k); c = 255
    if kind == 'focus':
        d.ellipse([P(3, 4), P(19, 20)], outline=c, width=w); d.line([P(11, 7.5), P(11, 12), P(14.5, 12)], fill=c, width=w)
        d.line([P(8.5, 1.8), P(13.5, 1.8)], fill=c, width=w)
    elif kind == 'audiobook':
        d.arc([P(3, 3), P(19, 19)], 180, 360, fill=c, width=w)
        d.rounded_rectangle([P(2, 11), P(6.5, 19)], radius=2 * k, fill=c); d.rounded_rectangle([P(15.5, 11), P(20, 19)], radius=2 * k, fill=c)
    elif kind == 'podcast':
        d.rounded_rectangle([P(8, 1.5), P(14, 13)], radius=3 * k, outline=c, width=w); d.arc([P(4.5, 5.5), P(17.5, 16.5)], 0, 180, fill=c, width=w)
        d.line([P(11, 16.5), P(11, 20)], fill=c, width=w); d.line([P(7, 20.3), P(15, 20.3)], fill=c, width=w)
    elif kind == 'playing':
        d.ellipse([P(2, 2), P(20, 20)], outline=c, width=w); d.polygon([P(8.5, 6.5), P(16, 11), P(8.5, 15.5)], fill=c)
    elif kind == 'music':
        d.line([P(8, 17), P(8, 4), P(19, 2), P(19, 15)], fill=c, width=w); d.line([P(8, 6), P(19, 4)], fill=c, width=w * 2)
        for cx, cy in ((5.3, 17.3), (16.3, 15.3)): d.ellipse([P(cx - 3.2, cy - 2.6), P(cx + 3.2, cy + 2.6)], fill=c)
    elif kind == 'games':  # 10 % larger than the other icons (2026-11-18), scaled about its centre
        P = lambda a, b: ((11 + (a - 11) * 1.1) * k, (11.5 + (b - 11.5) * 1.1) * k)
        d.rounded_rectangle([P(1.5, 6), P(20.5, 17)], radius=5.5 * 1.1 * k, outline=c, width=w)
        d.line([P(5.5, 11.5), P(10, 11.5)], fill=c, width=w); d.line([P(7.75, 9.25), P(7.75, 13.75)], fill=c, width=w)
        d.ellipse([P(13.3, 8.8), P(15.7, 11.2)], fill=c); d.ellipse([P(15.8, 11.8), P(18.2, 14.2)], fill=c)
    elif kind == 'bt':
        d.line([P(6, 7), P(16, 15), P(11, 19.5), P(11, 2.5), P(16, 7), P(6, 15)], fill=c, width=w, joint='curve')
    elif kind == 'power':
        d.arc([P(3.5, 4), P(18.5, 19)], 300, 240, fill=c, width=w); d.line([P(11, 1.5), P(11, 10.5)], fill=c, width=w)
    elif kind == 'settings':
        for yy, kx in ((5, 14), (11, 7), (17, 12)):
            d.line([P(2, yy), P(20, yy)], fill=c, width=w); d.ellipse([P(kx - 2.5, yy - 2.5), P(kx + 2.5, yy + 2.5)], fill=c)
    elif kind == 'books':  # an open book: two pages curving up from the spine, a few lines of text on each
        for sx in (-1, 1):
            X = lambda v: 11 + sx * v
            d.line([P(11, 6.2), P(X(3.5), 4.4), P(X(9.5), 4.6), P(X(9.5), 17.6), P(X(3.5), 17.4), P(11, 19.2)], fill=c, width=w, joint='curve')
            for yy in (8.4, 11.2, 14.0): d.line([P(X(2.6), yy), P(X(7.4), yy - 0.15)], fill=c, width=int(1.25 * k))
        d.line([P(11, 6.2), P(11, 19.2)], fill=c, width=w)
    elif kind == 'tools':  # a classic open-end wrench: diagonal handle, round head with a slot opening to the top right
        import math
        d.line([P(4.2, 17.8), P(13, 9)], fill=c, width=int(3.4 * k))
        d.ellipse([P(2.4, 16), P(6, 19.6)], fill=c)                      # rounded end of the handle
        cx, cy, r = 15.2, 6.8, 5.0
        d.ellipse([P(cx - r, cy - r), P(cx + r, cy + r)], fill=c)        # the head
        ux, uy, px, py, hw = 1 / math.sqrt(2), -1 / math.sqrt(2), 1 / math.sqrt(2), 1 / math.sqrt(2), 1.7
        slot = [(cx + ux * a2 + px * s2, cy + uy * a2 + py * s2) for a2, s2 in ((0.4, -hw), (7, -hw), (7, hw), (0.4, hw))]
        d.polygon([P(*q) for q in slot], fill=0)                          # the jaw opening
        d.ellipse([P(cx - hw, cy - hw), P(cx + hw, cy + hw)], fill=0)    # its rounded bottom
    elif kind == 'alarm':  # a twin-bell alarm clock
        d.ellipse([P(3.5, 5), P(18.5, 20)], outline=c, width=w); d.line([P(11, 8.5), P(11, 12.5), P(14, 14.5)], fill=c, width=w)
        d.pieslice([P(0.8, 1), P(8.8, 9)], 180, 270, fill=c); d.pieslice([P(13.2, 1), P(21.2, 9)], 270, 360, fill=c)
        d.line([P(6.3, 18.3), P(4.5, 21)], fill=c, width=w); d.line([P(15.7, 18.3), P(17.5, 21)], fill=c, width=w)
    elif kind == 'calc':  # a pocket calculator: display and six keys
        d.rounded_rectangle([P(4, 1.5), P(18, 20.5)], radius=2 * k, outline=c, width=w); d.rectangle([P(7, 4.5), P(15, 8.2)], fill=c)
        for cx in (7.6, 11, 14.4):
            for cy in (12.3, 16.8): d.ellipse([P(cx - 1.25, cy - 1.25), P(cx + 1.25, cy + 1.25)], fill=c)
    elif kind == 'listdown':  # three list lines and a small arrow pointing down: "there is a list below"
        for yy in (5, 10, 15): d.line([P(2, yy), P(12, yy)], fill=c, width=w)
        d.line([P(17, 3), P(17, 15)], fill=c, width=w); d.line([P(13.5, 12), P(17, 16), P(20.5, 12)], fill=c, width=w, joint='curve')
    elif kind == 'order':  # in order: an arrow to the right
        d.line([P(2, 11), P(19, 11)], fill=c, width=w); d.line([P(13, 5.5), P(19, 11), P(13, 16.5)], fill=c, width=w, joint='curve')
    elif kind == 'shuffle':  # two crossing arrows
        d.line([P(2, 6), P(7, 6), P(14, 16), P(19, 16)], fill=c, width=w, joint='curve')
        d.line([P(2, 16), P(7, 16), P(14, 6), P(19, 6)], fill=c, width=w, joint='curve')
        for yy in (6, 16): d.line([P(16, yy - 3), P(19.5, yy), P(16, yy + 3)], fill=c, width=w)
    elif kind in ('repeat', 'repeat1'):  # a loop of two arrows
        d.line([P(4, 12), P(4, 6), P(18, 6)], fill=c, width=w, joint='curve'); d.line([P(15, 3), P(18.5, 6), P(15, 9)], fill=c, width=w)
        d.line([P(18, 10), P(18, 16), P(4, 16)], fill=c, width=w, joint='curve'); d.line([P(7, 13), P(3.5, 16), P(7, 19)], fill=c, width=w)
        if kind == 'repeat1': d.line([P(10, 9), P(11.5, 8), P(11.5, 13.5)], fill=c, width=int(1.6 * k))
    return [v >> 4 for v in im.resize((N, N), Image.LANCZOS).tobytes()]
NB = 40  # the home grid's icons: the same drawings at 40 px

kinds = ['focus', 'audiobook', 'podcast', 'playing', 'music', 'games', 'bt', 'power', 'settings',
         'order', 'shuffle', 'repeat', 'repeat1', 'books', 'tools', 'listdown', 'alarm', 'calc']  # 0..8 home slots, 9..12 play modes (BSPEC_ICON_MODE + mode)
with open(OUT, 'w') as o:
    o.write('/* generated by tools/mkicons.py: B-Spec line icons, %dx%d, 4 bpp (one byte per pixel, 0..15), order = home slots */\n' % (N, N))
    o.write('#define BSPEC_ICON_MODE 9\n#define BSPEC_ICON_BOOKS 13\n#define BSPEC_ICON_TOOLS 14\n#define BSPEC_ICON_LISTDOWN 15\n#define BSPEC_ICON_ALARM 16\n#define BSPEC_ICON_CALC 17\n#define BSPEC_ICON %d\nstatic const unsigned char bspec_icon[%d][%d] = {\n' % (N, len(kinds), N * N))
    for k in kinds:
        px = make(k); o.write('\t{ /* %s */\n' % k)
        for r in range(N): o.write('\t\t' + ','.join(str(v) for v in px[r * N:(r + 1) * N]) + ',\n')
        o.write('\t},\n')
    o.write('};\n')
    o.write('#define BSPEC_ICON_BIG %d\nstatic const unsigned char bspec_icon_big[%d][%d] = {\n' % (NB, len(kinds), NB * NB))
    for k in kinds:
        px = make(k, NB); o.write('\t{ /* %s */\n' % k)
        for r in range(NB): o.write('\t\t' + ','.join(str(v) for v in px[r * NB:(r + 1) * NB]) + ',\n')
        o.write('\t},\n')
    o.write('};\n')
    # the home grid's floating icons: each drawn big, turned 28 degrees about its vertical axis in perspective, at two
    # sizes (normal, selected). One coverage map per icon and size; the firmware draws it twice (the side, offset and
    # darker, then the face) for the thickness. 56 x 56, 4 bpp in bytes.
    import numpy as np, math
    B3, SS, F, DEG = 56, 8, 150.0, 28.0
    home3d = ['focus', 'audiobook', 'music', 'games', 'settings', 'books', 'tools', 'alarm', 'calc']
    def coeffs(dst, src):  # PIL PERSPECTIVE: output pixel (dst) -> input pixel (src)
        A, b = [], []
        for (x, y), (u, v) in zip(dst, src):
            A.append([x, y, 1, 0, 0, 0, -u * x, -u * y]); b.append(u)
            A.append([0, 0, 0, x, y, 1, -v * x, -v * y]); b.append(v)
        return np.linalg.solve(np.array(A, float), np.array(b, float)).tolist()
    o.write('#define BSPEC_ICON3D %d\n/* order: %s */\n' % (B3, ', '.join(home3d)))
    o.write('#define BSPEC_ICON3D_STEPS 5	/* [0] normal, [1..4] the selected icon, growing: its pulse */\n')
    o.write('static const unsigned char bspec_icon3d[%d][5][%d] = {\n' % (len(home3d), B3 * B3))
    for k in home3d:
        src = Image.frombytes('L', (NB * SS, NB * SS), bytes(v * 17 for v in make(k, NB * SS)))  # drawn at 320 px: clean edges
        o.write('\t{ /* %s */\n' % k)
        for zoom in (0.92, 1.06, 1.09, 1.12, 1.15):  # normal, then the selected one's pulse
            th = math.radians(DEG); hw = NB * zoom / 2.0; C = B3 / 2.0
            corners = []
            for (x, y) in ((-hw, -hw), (hw, -hw), (hw, hw), (-hw, hw)):
                sc = F / (F + x * math.sin(th)); corners.append(((C + x * math.cos(th) * sc) * SS, (C + y * sc) * SS))
            n = NB * SS
            im = src.transform((B3 * SS, B3 * SS), Image.PERSPECTIVE, coeffs(corners, [(0, 0), (n, 0), (n, n), (0, n)]), Image.BICUBIC)
            px = [v >> 4 for v in im.resize((B3, B3), Image.LANCZOS).tobytes()]
            o.write('\t\t{ ' + ','.join(str(v) for v in px) + ' },\n')
        o.write('\t},\n')
    o.write('};\n')
    # the cover placeholder: a smooth note, 96 px (drawn at 8x and downsampled like the small icons)
    B = 96
    im = Image.new('L', (B * 4, B * 4), 0); d = ImageDraw.Draw(im); k = B * 4 / 22.0
    P = lambda a, b: (a * k, b * k); w = int(1.9 * k)
    d.line([P(8, 17), P(8, 4), P(19, 2), P(19, 15)], fill=255, width=w); d.line([P(8, 6), P(19, 4)], fill=255, width=w * 2)
    for cx, cy in ((5.3, 17.3), (16.3, 15.3)): d.ellipse([P(cx - 3.2, cy - 2.6), P(cx + 3.2, cy + 2.6)], fill=255)
    px = [v >> 4 for v in im.resize((B, B), Image.LANCZOS).tobytes()]
    o.write('#define BSPEC_NOTE_BIG %d\nstatic const unsigned char bspec_note_big[%d] = {\n' % (B, B * B))
    for r in range(B): o.write('\t' + ','.join(str(v) for v in px[r * B:(r + 1) * B]) + ',\n')
    o.write('};\n')
print('wrote', OUT)
