# The toolbar icons of Papagayo: flat, colored rounded tiles with a white symbol
# (transport, zoom, selection) and flat objects for the files. 32 x 32 SVG sources,
# rendered to PNG at 32 and 64 px (the @2x file is used on high-resolution screens).
import os, subprocess
OUT = os.path.dirname(os.path.abspath(__file__))
W = 'fill="#ffffff"'
def tile(color, body, dark=None):
    dark = dark or color
    return (f'<rect x="1.5" y="1.5" width="29" height="29" rx="6" fill="{color}"/>'
            f'<rect x="1.5" y="1.5" width="29" height="29" rx="6" fill="none" stroke="{dark}" stroke-opacity=".55"/>'
            + body)
TEAL, GREEN, AMBER, RED, BLUE, VIOLET, SLATE = '#2a9d97', '#43a447', '#ef9d2b', '#de4c48', '#3f78d0', '#7b64cf', '#4f739e'
def mag(sym):  # a magnifier with a symbol
    return (f'<circle cx="13.5" cy="13.5" r="7" fill="none" stroke="#fff" stroke-width="2.6"/>'
            f'<path d="M18.6 18.6 L24.5 24.5" stroke="#fff" stroke-width="3.4" stroke-linecap="round"/>' + sym)
ICONS = {
 'open': '<path d="M3 9.5a2 2 0 0 1 2-2h7l2.5 2.5H26a2 2 0 0 1 2 2V25a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z" fill="#2e8b3e"/>'
         '<path d="M5.5 14a2 2 0 0 1 1.9-1.4H29a1.4 1.4 0 0 1 1.3 1.9L27 25.6A2 2 0 0 1 25.1 27H4.6a1.3 1.3 0 0 1-1.2-1.8z" fill="#5cc165"/>',
 'save': '<rect x="3.5" y="3.5" width="25" height="25" rx="3.5" fill="#2f6fc9"/>'
         '<path d="M8 3.5h14v8.5a1.5 1.5 0 0 1-1.5 1.5h-11A1.5 1.5 0 0 1 8 12z" fill="#e8f0fb"/><rect x="17.5" y="5.5" width="3" height="5.5" rx=".8" fill="#2f6fc9"/>'
         '<rect x="7.5" y="17" width="17" height="11.5" rx="1.5" fill="#ffffff"/><path d="M10.5 21h11M10.5 24.5h11" stroke="#9db8e3" stroke-width="1.4"/>',
 'open_folder': '<path d="M3 9.5a2 2 0 0 1 2-2h7l2.5 2.5H26a2 2 0 0 1 2 2V25a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z" fill="#d9771e"/>'
         '<path d="M5.5 14a2 2 0 0 1 1.9-1.4H29a1.4 1.4 0 0 1 1.3 1.9L27 25.6A2 2 0 0 1 25.1 27H4.6a1.3 1.3 0 0 1-1.2-1.8z" fill="#f3a24a"/>'
         '<path d="M15 23l8-8M17.5 15H23v5.5" fill="none" stroke="#fff" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/>',
 'start': tile(TEAL, f'<rect x="8" y="9" width="3" height="14" rx="1" {W}/><path d="M24 9.6v12.8a.9.9 0 0 1-1.4.8L12.6 16.8a1 1 0 0 1 0-1.6l10-6.4a.9.9 0 0 1 1.4.8z" {W}/>'),
 'end':   tile(TEAL, f'<rect x="21" y="9" width="3" height="14" rx="1" {W}/><path d="M8 9.6v12.8a.9.9 0 0 0 1.4.8l10-6.4a1 1 0 0 0 0-1.6l-10-6.4A.9.9 0 0 0 8 9.6z" {W}/>'),
 'play':  tile(GREEN, f'<path d="M11.5 8.6v14.8a1 1 0 0 0 1.5.9l11.6-7.4a1 1 0 0 0 0-1.7L13 7.7a1 1 0 0 0-1.5.9z" {W}/>'),
 'pause': tile(AMBER, f'<rect x="9.5" y="8.5" width="4.6" height="15" rx="1.2" {W}/><rect x="17.9" y="8.5" width="4.6" height="15" rx="1.2" {W}/>'),
 'stop':  tile(RED, f'<rect x="9.5" y="9.5" width="13" height="13" rx="2" {W}/>'),
 'loop':  tile(BLUE, '<path d="M23.2 12.5A8 8 0 1 0 24 16" fill="none" stroke="#fff" stroke-width="2.8" stroke-linecap="round"/><path d="M25.8 7.2v7h-7z" fill="#fff"/>'),
 'loop_on': tile(GREEN, '<path d="M23.2 12.5A8 8 0 1 0 24 16" fill="none" stroke="#fff" stroke-width="2.8" stroke-linecap="round"/><path d="M25.8 7.2v7h-7z" fill="#fff"/>'),
 'zoom_in':  tile(VIOLET, mag('<path d="M10.2 13.5h6.6M13.5 10.2v6.6" stroke="#fff" stroke-width="2.2" stroke-linecap="round"/>')),
 'zoom_out': tile(VIOLET, mag('<path d="M10.2 13.5h6.6" stroke="#fff" stroke-width="2.2" stroke-linecap="round"/>')),
 'zoom_1':   tile(VIOLET, mag('<text x="13.5" y="17.2" font-family="DejaVu Sans, Arial" font-weight="bold" font-size="10" fill="#fff" text-anchor="middle">1</text>')),
 'zoom_fit': tile(VIOLET, '<path d="M6.5 9v14M25.5 9v14" stroke="#fff" stroke-width="2.6" stroke-linecap="round"/>'
                  '<path d="M10 16h12" stroke="#fff" stroke-width="2.4" stroke-linecap="round"/><path d="M9 16l4.2-3.6v7.2zM23 16l-4.2-3.6v7.2z" fill="#fff"/>'),
 'goto_in':  tile(SLATE, '<path d="M8.5 7.5v17" stroke="#fff" stroke-width="2.6" stroke-linecap="round"/><path d="M9.8 8h7.5l-2 2.8 2 2.8H9.8z" fill="#8fd3ff"/>'
                  '<path d="M24 20H13.5" stroke="#fff" stroke-width="2.4" stroke-linecap="round"/><path d="M12 20l4.2-3.6v7.2z" fill="#fff"/>'),
 'goto_out': tile(SLATE, '<path d="M23.5 7.5v17" stroke="#fff" stroke-width="2.6" stroke-linecap="round"/><path d="M22.2 8h-7.5l2 2.8-2 2.8h7.5z" fill="#8fd3ff"/>'
                  '<path d="M8 20h10.5" stroke="#fff" stroke-width="2.4" stroke-linecap="round"/><path d="M20 20l-4.2-3.6v7.2z" fill="#fff"/>'),
 'zoom_sel': tile(SLATE, '<path d="M7.5 7.5v17M24.5 7.5v17" stroke="#fff" stroke-width="2.6" stroke-linecap="round"/>'
                  '<rect x="10.5" y="10" width="11" height="12" rx="1.5" fill="#8fd3ff"/><path d="M13 16h6M13.5 16l2-1.8v3.6zM18.5 16l-2-1.8v3.6z" stroke="#2c4f78" stroke-width="1.4" fill="#2c4f78" stroke-linejoin="round"/>'),
 'magnet':    tile(BLUE, '<path d="M9.5 8v8.5a6.5 6.5 0 0 0 13 0V8" fill="none" stroke="#fff" stroke-width="4.6"/>'
                  '<rect x="7.2" y="6.5" width="4.6" height="4.2" fill="#ffd2d0"/><rect x="20.2" y="6.5" width="4.6" height="4.2" fill="#ffd2d0"/>'),
 'magnet_on': tile(GREEN, '<path d="M9.5 8v8.5a6.5 6.5 0 0 0 13 0V8" fill="none" stroke="#fff" stroke-width="4.6"/>'
                  '<rect x="7.2" y="6.5" width="4.6" height="4.2" fill="#ffd2d0"/><rect x="20.2" y="6.5" width="4.6" height="4.2" fill="#ffd2d0"/>'),
}
os.makedirs(os.path.join(OUT, 'svg'), exist_ok=True)
for name, body in ICONS.items():
    svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 32 32">{body}</svg>\n'
    p = os.path.join(OUT, 'svg', name + '.svg')
    open(p, 'w').write(svg)
    for size, suffix in ((32, ''), (64, '@2x')):
        subprocess.run(['rsvg-convert', '-w', str(size), '-h', str(size), p, '-o',
                        os.path.join(OUT, 'png', name + suffix + '.png')], check=True)
print(len(ICONS), 'icons')
