# numbered markers on main.png and toolbar.png of one language
import json, sys
from PIL import Image, ImageDraw, ImageFont
L = sys.argv[1]; D = f'/home/claude/helpshots/out/{L}'
F = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 15)
RED = (214, 40, 40)
def badge(d, x, y, n):
    r = 12
    d.ellipse([x - r, y - r, x + r, y + r], fill=RED, outline=(255, 255, 255), width=2)
    t = str(n); w = d.textlength(t, font=F)
    d.text((x - w / 2, y - 9), t, fill=(255, 255, 255), font=F)
def frame(d, r, w=2):
    d.rounded_rectangle([r[0] - 2, r[1] - 2, r[0] + r[2] + 1, r[1] + r[3] + 1], radius=4, outline=RED, width=w)
R = {k: [int(v) for v in s.split()] for k, s in json.load(open(f'{D}/main.json')).items()}
im = Image.open(f'{D}/main.png').convert('RGB'); d = ImageDraw.Draw(im)
tb = R['toolbar']
marks = [  # number, part, where the badge goes
    (1, 'menubar', 'right'), (2, 'toolbar', 'groups'), (3, 'waveform', 'topleft'), (4, 'mouth', 'topleft'),
    (5, 'mouthset', 'left'), (6, 'voicename', 'rightin'), (7, 'overview', 'topleft'), (8, 'text', 'topleft'),
    (9, 'language', 'left'), (10, 'export', 'left'), (11, 'voices', 'rightin'), (12, 'fps', 'rightin')]
for n, key, where in marks:
    x, y, w, h = R[key]
    if key == 'toolbar':
        continue
    frame(d, R[key])
    if where == 'topleft': badge(d, x + 14, y + 14, n)
    elif where == 'left': badge(d, x - 14 if x > 20 else x + 14, y + h // 2, n)
    elif where == 'right': badge(d, x + 330, y + h // 2, n)
    elif where == 'rightout': badge(d, x + w + 16, y + h // 2, n)
    elif where == 'rightin': badge(d, x + w - 16, y + (h // 2 if h < 60 else 16), n)
# the toolbar: one frame per group of buttons, numbered 2
for i in range(10):
    k = f'group{i}'
    if k not in R: break
    gx, gy, gw, gh = R[k]
    frame(d, [tb[0] + gx, tb[1] + gy, gw, gh])
badge(d, tb[0] + R['group0'][0] + R['group0'][2] + 14 if False else tb[0] + 8, tb[1] + tb[3] - 6, 2)
im.save(f'{D}/main_numbered.png')
# toolbar with letters A..D for the groups
t = Image.open(f'{D}/toolbar.png').convert('RGB')
pad = 26
T = Image.new('RGB', (t.width, t.height + pad), (255, 255, 255)); T.paste(t, (0, pad)); d = ImageDraw.Draw(T)
end = max(R[f'group{i}'][0] + R[f'group{i}'][2] for i in range(10) if f'group{i}' in R)
for i in range(10):
    k = f'group{i}'
    if k not in R: break
    gx, gy, gw, gh = R[k]
    frame(d, [gx, gy + pad, gw, gh])
    letter = 'ABCDE'[i]; w = d.textlength(letter, font=F)
    d.ellipse([gx + gw / 2 - 11, 2, gx + gw / 2 + 11, 24], fill=RED)
    d.text((gx + gw / 2 - w / 2, 4), letter, fill=(255, 255, 255), font=F)
T.crop((0, 0, min(T.width, end + 14), T.height)).save(f'{D}/toolbar_groups.png')
print('ok', L)

# the same markers on the drawings (SVG), for the PDF guide
import os, re
RED_S = '#d62828'
def inner(path):
    s = open(path, encoding='utf-8').read()
    s = re.sub(r'<\?xml[^>]*\?>', '', s)
    # the size of the drawing in pixels (Qt writes it in mm), so that it is not enlarged inside the other one
    m = re.search(r'viewBox="0 0 ([0-9.]+) ([0-9.]+)"', s)
    s = re.sub(r'(<svg[^>]*?)\swidth="[^"]*"\s+height="[^"]*"', lambda x: f'{x.group(1)} width="{m.group(1)}" height="{m.group(2)}"', s, count=1)
    return s
def sv_badge(x, y, n):
    return (f'<circle cx="{x}" cy="{y}" r="12" fill="{RED_S}" stroke="#fff" stroke-width="2"/>'
            f'<text x="{x}" y="{y + 5.5}" font-family="DejaVu Sans, Arial, sans-serif" font-weight="bold" font-size="15" fill="#fff" text-anchor="middle">{n}</text>')
def sv_frame(r):
    return f'<rect x="{r[0] - 2}" y="{r[1] - 2}" width="{r[2] + 3}" height="{r[3] + 3}" rx="4" fill="none" stroke="{RED_S}" stroke-width="2"/>'
# Qt writes each clip in the coordinates of the painter, but puts it on a group outside the
# moved one: the clip goes onto the moved group, where those coordinates apply
import glob
for f in glob.glob(f'{D}/*.svg'):
    if f.endswith(('_numbered.svg', '_groups.svg')):
        continue
    s0 = open(f, encoding='utf-8').read()
    s1 = re.sub(r'<g clip-path="(url\(#[^)]+\))"><g ', r'<g><g clip-path="\1" ', s0)
    if s1 != s0:
        open(f, 'w', encoding='utf-8').write(s1)
if os.path.exists(f'{D}/main.svg'):
    W0, H0 = Image.open(f'{D}/main.png').size
    over = []
    for n, key, where in marks:
        x, y, w, h = R[key]
        if key == 'toolbar':
            continue
        over.append(sv_frame(R[key]))
        if where == 'topleft': over.append(sv_badge(x + 14, y + 14, n))
        elif where == 'left': over.append(sv_badge(x - 14 if x > 20 else x + 14, y + h // 2, n))
        elif where == 'right': over.append(sv_badge(x + 330, y + h // 2, n))
        elif where == 'rightout': over.append(sv_badge(x + w + 16, y + h // 2, n))
        elif where == 'rightin': over.append(sv_badge(x + w - 16, y + (h // 2 if h < 60 else 16), n))
    for i in range(10):
        k = f'group{i}'
        if k not in R: break
        gx, gy, gw, gh = R[k]
        over.append(sv_frame([tb[0] + gx, tb[1] + gy, gw, gh]))
    over.append(sv_badge(tb[0] + 8, tb[1] + tb[3] - 6, 2))
    open(f'{D}/main_numbered.svg', 'w', encoding='utf-8').write(
        f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="{W0}" height="{H0}" viewBox="0 0 {W0} {H0}">'
        + inner(f'{D}/main.svg') + ''.join(over) + '</svg>')
if os.path.exists(f'{D}/toolbar.svg'):
    tw, th = t.size
    cw = min(tw, end + 14)
    over = []
    for i in range(10):
        k = f'group{i}'
        if k not in R: break
        gx, gy, gw, gh = R[k]
        over.append(sv_frame([gx, gy + pad, gw, gh]))
        letter = 'ABCDE'[i]
        over.append(f'<circle cx="{gx + gw / 2}" cy="13" r="11" fill="{RED_S}"/>'
                    f'<text x="{gx + gw / 2}" y="18.5" font-family="DejaVu Sans, Arial, sans-serif" font-weight="bold" font-size="15" fill="#fff" text-anchor="middle">{letter}</text>')
    open(f'{D}/toolbar_groups.svg', 'w', encoding='utf-8').write(
        f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="{cw}" height="{th + pad}" viewBox="0 0 {cw} {th + pad}">'
        f'<rect width="{cw}" height="{th + pad}" fill="#fff"/><g transform="translate(0 {pad})">' + inner(f'{D}/toolbar.svg') + '</g>' + ''.join(over) + '</svg>')
print('svg ok', L)
