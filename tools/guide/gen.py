# Builds the designed user guide PDF (A4) for one or more languages.
#   python3 gen.py fr uk ...      -> out/Papagayo-guide-<lang>.pdf
# Text: guide_<lang>.py (PAGES, STRINGS). Screenshots: rsrc/help/<lang>/*.png
# [[English UI text]] in a text is replaced by that text as the interface shows it.
import importlib, os, re, subprocess, sys, html as H
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, '/home/claude/tr')
from table import ROWS, SAME
LANGS = ['en', 'fr', 'es', 'it', 'de', 'uk', 'pt_BR', 'nl']
UI = {r[0]: r[1:] for r in ROWS}
HELP = os.environ.get('PAPAGAYO_HELP', '/home/claude/src/Papagayo-master/rsrc/help')
OUT = os.environ.get('PAPAGAYO_GUIDE_OUT', '/home/claude/src/Papagayo-master/rsrc/guide')
CHROME = os.environ.get('CHROME', 'google-chrome')
SVGDIR = os.environ.get('PAPAGAYO_SVG', '/home/claude/helpshots/out')   # the SVG made by tools/help/shots


def ui(lang, text):
    t = text
    if lang != 'en':
        if text not in UI:
            raise SystemExit(f'no interface text: {text!r}')
        t = UI[text][LANGS.index(lang) - 1]
        if t == SAME:
            t = text
    return t.replace('&', '').rstrip(' :\u00a0')


# ---------------------------------------------------------------- blocks
# Each block is a tuple; the first item says what it is.
def P(t): return ('p', t)
def H3(t): return ('h3', t)
def Steps(*items): return ('steps', items)
def Bullets(*items): return ('bullets', items)
def Tip(title, t): return ('call', 'tip', title, t)
def Warn(title, t): return ('call', 'warn', title, t)
def Fig(img, cap='', width=100): return ('fig', img, cap, width)
def Figs(*figs): return ('figs', figs)                      # figs: (img, caption, flex)
def Side(blocks, fig, ratio=58): return ('side', blocks, fig, ratio)
def Legend(*items): return ('legend', items)                # (title, text)
def Cards(*items): return ('cards', items)                  # (title, text)
def Keys(rows, head=None, col=30): return ('keys', rows, head, col)
def Keys2(rows, head=None, col=30): return ('keys2', rows, head, col)  # in two columns
def Sub(num, title): return ('sub', num, title)
def Hover(*rows): return ('hover', rows)                    # (img, title, text)
def Defs(*rows): return ('defs', rows)                      # (term, text)


# small screenshots shown larger
ZOOM = {'menu_ruler': 1.7, 'menu_zoomsel': 1.7, 'voice_languages': 1.5, 'mouth_shapes': 0.8, 'menu_view': 0.78}

CSS = open(os.path.join(HERE, 'guide.css'), encoding='utf-8').read()


def build_html(lang):
    g = importlib.import_module('guide_' + lang)
    S = g.STRINGS
    imgdir = os.path.join(HELP, lang)

    def tx(t):
        t = re.sub(r'\[\[(.+?)\]\]', lambda m: H.escape(ui(lang, m.group(1))), t)
        return t

    def imgfile(name):
        p = os.path.join(imgdir, name + '.png')
        return p if os.path.exists(p) else os.path.join(HERE, name + '.png')   # (pictures without text)

    def img(name):
        # the drawing (SVG) made with the screenshots when there is one: sharp at any zoom
        svg = os.path.join(SVGDIR, lang, name + '.svg')
        if os.path.exists(svg):
            return 'file://' + svg
        p = imgfile(name)
        if not os.path.exists(p):
            raise SystemExit(f'{lang}: missing image {p}')
        return 'file://' + p

    def fig(name, cap, width=100, cls=''):
        from PIL import Image
        c = f'<figcaption>{tx(cap)}</figcaption>' if cap else ''
        w = Image.open(imgfile(name)).size[0] * 25.4 / 108 * ZOOM.get(name, 1)   # about 108 dpi
        return (f'<figure class="{cls}"><div class="frame">'
                f'<img src="{img(name)}" style="width:calc({w:.1f}mm * var(--s))"></div>{c}</figure>')

    def block(b):
        k = b[0]
        if k == 'p':
            return f'<p>{tx(b[1])}</p>'
        if k == 'h3':
            return f'<h3>{tx(b[1])}</h3>'
        if k == 'steps':
            return '<ol class="steps">' + ''.join(
                f'<li><span class="n">{i}</span><div>{tx(t)}</div></li>' for i, t in enumerate(b[1], 1)) + '</ol>'
        if k == 'bullets':
            return '<ul class="bul">' + ''.join(f'<li>{tx(t)}</li>' for t in b[1]) + '</ul>'
        if k == 'call':
            return f'<div class="call {b[1]}"><div class="ct">{tx(b[2])}</div><div>{tx(b[3])}</div></div>'
        if k == 'fig':
            return fig(b[1], b[2], b[3])
        if k == 'figs':
            return '<div class="figs">' + ''.join(
                f'<div style="flex:{f[2] if len(f) > 2 else 1}">{fig(f[0], f[1])}</div>' for f in b[1]) + '</div>'
        if k == 'side':
            left = ''.join(block(x) for x in b[1])
            return (f'<div class="side"><div class="sl" style="flex:{b[3]}">{left}</div>'
                    f'<div class="sr" style="flex:{100 - b[3]}">{block(b[2])}</div></div>')
        if k == 'legend':
            return '<div class="legend">' + ''.join(
                f'<div class="li"><span class="n">{i}</span><div><b>{tx(a)}</b><br>{tx(t)}</div></div>'
                for i, (a, t) in enumerate(b[1], 1)) + '</div>'
        if k == 'cards':
            return '<div class="cards">' + ''.join(
                f'<div class="card"><b>{tx(a)}</b><div>{tx(t)}</div></div>' for a, t in b[1]) + '</div>'
        if k == 'keys':
            rows, head, col = b[1], b[2], b[3]
            h = f'<tr class="head"><th>{tx(head[0])}</th><th>{tx(head[1])}</th></tr>' if head else ''
            return (f'<table class="keys"><colgroup><col style="width:{col}%"><col></colgroup>{h}' + ''.join(
                f'<tr><td class="k">{tx(a)}</td><td>{tx(t)}</td></tr>' for a, t in rows) + '</table>')
        if k == 'keys2':
            h = (len(b[1]) + 1) // 2
            return ('<div class="figs">' + ''.join(f'<div style="flex:1">{block(("keys", part, b[2], b[3]))}</div>'
                    for part in (b[1][:h], b[1][h:])) + '</div>')
        if k == 'sub':
            return f'<div class="chap sub"><span class="badge">{b[1]}</span><h2>{tx(b[2])}</h2></div>'
        if k == 'hover':
            return '<div class="hover">' + ''.join(
                f'<div class="hr">{fig(i, "", 100)}<div class="ht"><b>{tx(a)}</b><br>{tx(t)}</div></div>'
                for i, a, t in b[1]) + '</div>'
        if k == 'defs':
            return '<dl class="defs">' + ''.join(f'<dt>{tx(a)}</dt><dd>{tx(t)}</dd>' for a, t in b[1]) + '</dl>'
        raise SystemExit('unknown block ' + k)

    pages = g.PAGES
    total = len(pages) + 2
    tocpage = {}
    for i, pg in enumerate(pages, 3):
        for num in [pg[0]] + [b[1] for b in pg[3] if b[0] == 'sub']:
            tocpage.setdefault(num, i)

    def head():
        return (f'<div class="topbar"></div><div class="runhead"><span class="brand">PAPAGAYO</span>'
                f'<span>{S["guide"].upper()}</span></div>')

    def foot(n):
        return (f'<div class="foot"><span>Papagayo&nbsp;&nbsp;/&nbsp;&nbsp;{S["language"]}</span>'
                f'<a href="#toc">{S["contents"] if n > 2 else ""}</a>'
                f'<span class="pn">{n:02d}&nbsp;&nbsp;/&nbsp;&nbsp;{total}</span></div>')

    out = []
    # cover
    bars = ''
    import math
    for i in range(78):
        h = 14 + 46 * abs(math.sin(i * 0.61) * math.cos(i * 0.23)) + 10 * abs(math.sin(i * 1.7))
        bars += f'<rect x="{i * 10}" y="{40 - h / 2:.1f}" width="2.2" height="{h:.1f}" rx="1.1"/>'
    out.append(f'''<section class="page cover">
<div class="cv-top"><div class="cv-rule"></div><div class="cv-brand">PAPAGAYO</div>
<h1>{tx(S["cover_title"])}</h1><div class="cv-sub">{tx(S["cover_sub"])}</div>
<svg class="wave" viewBox="0 0 780 80" preserveAspectRatio="none">{bars}</svg></div>
<div class="cv-shot"><img src="{img("main_numbered")}"></div>
<p class="cv-text">{tx(S["cover_text"])}</p>
<div class="cv-foot"><span class="lang">{S["language"]}</span><span>{S["practical"]}</span></div>
</section>''')
    # contents
    toc = ''.join(f'<a class="tr" href="#ch{n}"><span class="tn">{n}</span><span class="tt">{tx(t)}</span>'
                  f'<span class="tp">{tocpage[n]}</span></a>' for n, t in S['toc'])
    qs = ''.join(f'<div class="qs"><div class="qn">{i}</div><b>{tx(a)}</b><div>{tx(t)}</div></div>'
                 for i, (a, t) in enumerate(S['quick'], 1))
    out.append(f'''<section class="page" id="toc">{head()}<div class="body">
<h1 class="toch">{tx(S["contents"])}</h1><div class="subt">{tx(S["toc_sub"])}</div>
<div class="toc">{toc}</div><h3 class="qh">{tx(S["quick_title"])}</h3><div class="quick">{qs}</div>
<p>{tx(S["quick_after"])}</p></div>{foot(2)}</section>''')
    # chapters
    seen = set()
    for i, (num, title, sub, blocks) in enumerate(pages, 3):
        anchor = '' if num in seen else f' id="ch{num}"'
        seen.add(num)
        inner = ''
        for b in blocks:
            if b[0] == 'sub' and b[1] not in seen:
                seen.add(b[1])
                inner += f'<a id="ch{b[1]}"></a>'
            inner += block(b)
        out.append(f'''<section class="page"{anchor}>{head()}<div class="body">
<div class="chap"><span class="badge">{num}</span><h1>{tx(title)}</h1></div><div class="subt">{tx(sub)}</div><hr>
<div class="content">{inner}</div></div>{foot(i)}</section>''')

    fonts = ''
    for w in (400, 600, 700):
        for st in ('normal', 'italic'):
            for sub in ('latin', 'latin-ext', 'cyrillic', 'cyrillic-ext'):
                fonts += (f"@font-face{{font-family:'Noto Sans';font-style:{st};font-weight:{w};"
                          f"src:url('file://{HERE}/fonts/noto-sans-{sub}-{w}-{st}.woff2') format('woff2');}}\n")
    script = open(os.path.join(HERE, 'fit.js'), encoding='utf-8').read()
    return (f'<!DOCTYPE html><html lang="{lang.replace("_", "-")}"><head><meta charset="utf-8">'
            f'<title>Papagayo — {S["guide"]}</title><style>{fonts}{CSS}</style></head><body>'
            + '\n'.join(out) + f'<script>{script}</script></body></html>')


def build(lang):
    os.makedirs(OUT, exist_ok=True)
    html = build_html(lang)
    import tempfile
    hp = os.path.join(tempfile.gettempdir(), f'papagayo_guide_{lang}.html')
    open(hp, 'w', encoding='utf-8').write(html)
    pdf = os.path.join(OUT, f'Papagayo-guide-{lang}.pdf')
    common = [CHROME, '--headless=new', '--no-sandbox', '--disable-gpu', '--allow-file-access-from-files',
              '--virtual-time-budget=8000']
    dom = subprocess.run(common + ['--dump-dom', 'file://' + hp], capture_output=True, text=True).stdout
    m = re.search(r'data-fit="([^"]*)"', dom)
    report = H.unescape(m.group(1)) if m else '?'
    subprocess.run(common + ['--no-pdf-header-footer', '--print-to-pdf=' + pdf, 'file://' + hp],
                   capture_output=True)
    print(lang, report, pdf)


if __name__ == '__main__':
    for l in sys.argv[1:] or LANGS:
        build(l)
