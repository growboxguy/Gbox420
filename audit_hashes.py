from pathlib import Path
from bs4 import BeautifulSoup
import hashlib
import requests

CURRENT = Path('D:/Gbox420/site')
BACKUP = Path('D:/Gbox420/TEST/site')
PAGES = [Path('home.html'), Path('arduino/main-module.html'), Path('arduino/dc-side.html'), Path('home-assistant/add-ons.html'), Path('lights/led-strips.html')]


def get_images(root, page):
    soup = BeautifulSoup((root / page).read_text(encoding='utf-8'), 'html.parser')
    return soup.find_all('img')


def digest(data):
    return hashlib.sha1(data).hexdigest()[:8]

session = requests.Session()
for page in PAGES:
    print('\nPAGE', page)
    current = get_images(CURRENT, page)
    backup = get_images(BACKUP, page)
    for index in range(min(3, len(current), len(backup))):
        cur = current[index].get('src', '')
        bak = backup[index].get('src', '')
        print(' image', index + 1)
        print('  current:', cur[:90])
        print('  backup:', bak[:90])
        if bak.startswith(('http://', 'https://')):
            continue
        backup_file = (BACKUP / page.parent / bak).resolve()
        if not backup_file.exists():
            print('  backup file missing:', backup_file)
            continue
        backup_hash = digest(backup_file.read_bytes())
        try:
            response = session.get(cur, timeout=30)
            response.raise_for_status()
            current_hash = digest(response.content)
            print('  hashes: current', current_hash, 'backup', backup_hash, 'match', current_hash == backup_hash)
        except requests.RequestException as exc:
            print('  download failed:', exc)
