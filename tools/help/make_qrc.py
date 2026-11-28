# writes rsrc/help.qrc with every file of rsrc/help/
import os
root = '/home/claude/src/Papagayo-master/rsrc'
files = []
for d, _, names in os.walk(os.path.join(root, 'help')):
    for n in sorted(names):
        files.append(os.path.relpath(os.path.join(d, n), root))
files.sort()
with open(os.path.join(root, 'help.qrc'), 'w') as f:
    f.write('<RCC>\n    <qresource prefix="/">\n')
    for p in files:
        f.write(f'        <file>{p}</file>\n')
    f.write('    </qresource>\n</RCC>\n')
print(len(files), 'files')
