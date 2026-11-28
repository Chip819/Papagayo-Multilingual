# Builds rsrc/help/<lang>/tutorial.html (+ images) for every language.
#   content_<lang>.py defines TITLE and CHAPTERS = [(id, title, body), ...]
#   In a body:  [[English UI text]]  -> that text as shown in this language's interface
#               {img:name|caption}   -> a screenshot of this language
import importlib, os, re, shutil, sys
from PIL import Image
sys.path.insert(0, '/home/claude/tr'); sys.path.insert(0, '/home/claude/helpshots')
from table import ROWS, SAME
LANGS = ['en', 'fr', 'es', 'it', 'de', 'uk', 'pt_BR', 'nl']
SHOTS = '/home/claude/helpshots/out'
DEST = '/home/claude/src/Papagayo-master/rsrc/help'
UI = {r[0]: r[1:] for r in ROWS}

def ui(lang, text):
    if lang == 'en':
        t = text
    else:
        if text not in UI:
            raise SystemExit(f'no interface text: {text!r}')
        t = UI[text][LANGS.index(lang) - 1]
        if t == SAME:
            t = text
    t = t.replace('&', '').rstrip(' :\u00a0')  # (a label: "Spoken text:" -> "Spoken text")
    return '<b>' + t + '</b>'

CSS = """
body { font-family: 'Segoe UI', sans-serif; font-size: 10.5pt; color: #222; }
h1 { color: #2a4f86; font-size: 20pt; }
h2 { color: #2a4f86; font-size: 15pt; margin-top: 26px; border-bottom: 1px solid #4a78b5; }
h3 { color: #2a4f86; font-size: 11.5pt; margin-top: 14px; }
p.caption { color: #555; font-style: italic; font-size: 9.5pt; margin-top: 2px; }
td.key { background: #eef2f8; padding: 3px 8px; font-weight: bold; white-space: nowrap; }
td.what { padding: 3px 8px; }
p.tip { background: #fff4e5; border-left: 4px solid #f3851e; padding: 6px; }
"""

def build(lang):
    c = importlib.import_module('content_' + lang)
    out = os.path.join(DEST, lang)
    if os.path.isdir(out):
        shutil.rmtree(out)
    os.makedirs(out)
    used = set()

    def img(m):
        name, _, caption = m.group(1).partition('|')
        used.add(name)
        h = f'<p align="center"><img src="{name}.png"></p>'
        if caption:
            h += f'<p class="caption" align="center">{caption}</p>'
        return h

    parts = [f'<html><head><meta charset="utf-8"><title>{c.TITLE}</title><style>{CSS}</style></head><body>',
             f'<h1>{c.TITLE}</h1>', '<p>' + c.INTRO + '</p>', '<ul>']
    for cid, title, _ in c.CHAPTERS:
        parts.append(f'<li><a href="#{cid}">{title}</a></li>')
    parts.append('</ul>')
    for cid, title, body in c.CHAPTERS:
        body = re.sub(r'\[\[(.+?)\]\]', lambda m: ui(lang, m.group(1)), body)
        body = re.sub(r'\{img:([^}]+)\}', img, body)
        parts.append(f'<h2 id="{cid}">{title}</h2>{body}')
    parts.append('</body></html>')
    open(os.path.join(out, 'tutorial.html'), 'w', encoding='utf-8').write('\n'.join(parts))
    # the screenshots used, reduced to 256 colours (much smaller, same look)
    for name in sorted(used):
        src = os.path.join(SHOTS, lang, name + '.png')
        im = Image.open(src).convert('RGB')
        if im.width > 760:  # fits the help page
            im = im.resize((760, round(im.height * 760 / im.width)), Image.LANCZOS)
        im.quantize(colors=256, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE).save(os.path.join(out, name + '.png'), optimize=True)
    return len(used)

if __name__ == '__main__':
    for lang in (sys.argv[1:] or LANGS):
        print(lang, build(lang), 'images')
