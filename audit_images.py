from pathlib import Path
from bs4 import BeautifulSoup
import posixpath

CURRENT = Path('D:/Gbox420/site')
BACKUP = Path('D:/Gbox420/TEST/site')


def images(root, page):
    soup = BeautifulSoup((root / page).read_text(encoding='utf-8'), 'html.parser')
    return [img.get('src', '') for img in soup.find_all('img')]


def files(root, page):
    folder = root / 'images' / posixpath.splitext(str(page))[0]
    return sorted(p.name for p in folder.iterdir() if p.is_file()) if folder.exists() else []

for page in [Path('home.html'), Path('arduino/main-module.html'), Path('arduino/dc-side.html'), Path('home-assistant/add-ons.html'), Path('lights/led-strips.html'), Path('lights/simple-led-cob.html')]:
    print('\nPAGE', page)
    for label, root in [('current', CURRENT), ('backup', BACKUP)]:
        src = images(root, page)
        local = [s for s in src if not s.startswith(('http://', 'https://'))]
        remote = [s for s in src if s.startswith(('http://', 'https://'))]
        print(label, 'images=', len(src), 'local=', len(local), 'remote=', len(remote))
        print('  first src:', [s[:100] for s in src[:3]])
        print('  files:', files(root, page)[:8], '... total', len(files(root, page)))
    a = images(CURRENT, page)
    b = images(BACKUP, page)
    print('same remote URLs by position:', sum(x == y for x, y in zip(a, b) if x.startswith('http') and y.startswith('http')))
    print('current remote set in backup:', len(set(a) & set(b)))
