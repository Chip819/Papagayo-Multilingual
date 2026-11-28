import sys, re, xml.etree.ElementTree as ET
sys.path.insert(0, '/home/claude/tr')
from table import ROWS, SAME, CONTEXT_ROWS
LANGS = ['fr', 'es', 'it', 'de', 'uk', 'pt_BR', 'nl']
table = {}
for r in ROWS:
    assert len(r) == 8, r[0]
    assert r[0] not in table, "double: " + r[0]
    table[r[0]] = r[1:]
problems = 0
for li, lang in enumerate(LANGS):
    path = f'translations/papagayo_{lang}.ts'
    tree = ET.parse(path)
    root = tree.getroot()
    root.set('language', lang)
    for ctx in root.findall('context'):
        for m in ctx.findall('message'):
            src = m.find('source').text or ''
            tr = m.find('translation')
            ctxname = ctx.find('name').text
            if (ctxname, src) in CONTEXT_ROWS:
                tr.text = CONTEXT_ROWS[(ctxname, src)][li]
                if 'type' in tr.attrib: del tr.attrib['type']
                continue
            if src not in table:
                print('MISSING', lang, repr(src)); problems += 1; continue
            text = table[src][li]
            if text == SAME:
                text = src
            # same placeholders, same line count is not required, but %n must match
            if sorted(re.findall(r'%\d', text)) != sorted(re.findall(r'%\d', src)):
                print('PLACEHOLDER', lang, repr(src), repr(text)); problems += 1
            if src.count('BIGPLACEHOLDERWORD') != text.count('BIGPLACEHOLDERWORD'):
                print('PLACEHOLDER', lang, repr(src)); problems += 1
            tr.text = text
            if 'type' in tr.attrib:
                del tr.attrib['type']
    tree.write(path, encoding='utf-8', xml_declaration=True)
unused = set(table) - {m.find('source').text for ctx in ET.parse('translations/papagayo_fr.ts').getroot().findall('context') for m in ctx.findall('message')}
if unused: print('UNUSED', unused)
print('problems:', problems)
