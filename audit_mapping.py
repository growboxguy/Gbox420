from pathlib import Path
from bs4 import BeautifulSoup
import posixpath

CURRENT = Path('D:/Gbox420/site')
BACKUP = Path('D:/Gbox420/TEST/site')


def page_images(root, page):
    soup = BeautifulSoup((root / page).read_text(encoding='utf-8'), 'html.parser')
    return soup.find_all('img')


def local_files(root, page):
    folder = root / 'images' / posixpath.splitext(str(page))[0]
    return sorted(p for p in folder.iterdir() if p.is_file()) if folder.exists() else []

for page in sorted(p.relative_to(CURRENT) for p in CURRENT.rglob('*.html')):
    current = page_images(CURRENT, page)
    backup = page_images(BACKUP, page)
    current_files = local_files(CURRENT, page)
    backup_files = local_files(BACKUP, page)
    backup_local = [img for img in backup if not img.get('src', '').startswith(('http://', 'https://'))]
    print(page, 'current=', len(current), 'backup=', len(backup), 'backup_local=', len(backup_local), 'current_files=', len(current_files), 'backup_files=', len(backup_files))
    if len(current) == len(backup) and len(current) == len(current_files):
        print('  exact one-to-one local mapping available')
    elif len(current) == len(backup) and len(backup_local) == len(current):
        print('  backup local paths available')
    else:
        print('  needs download or manual mapping')
