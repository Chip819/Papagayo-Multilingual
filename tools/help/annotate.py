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
