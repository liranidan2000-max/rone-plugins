"""The icon Windows shows beside every RONE program in Settings > Installed apps.

  python installer/art/source/app_icons.py          remake installer/art/app-icons/*.ico
  python installer/art/source/app_icons.py --check  fail when an installer has no icon

Each .ico is made from the plugin's own mark, RonePluginsCenter/Resources/<Id>_icon.png (tools/center-icons.mjs),
and is named after the installer's AppName, because installer/app-icon.iss and the Center's installer look it up by name.
"""
import json, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / 'installer/art/app-icons'
RES = ROOT / 'RonePluginsCenter/Resources'
SIZES = [16, 20, 24, 32, 40, 48, 64, 128, 256]
# Released plugins only (versions.json): the Center's installer brings these files to every customer, so a plugin
# still in development gets its icon here in its release round.


def names():
    plugins = json.loads((ROOT / 'versions.json').read_text(encoding='utf-8'))['plugins']
    return {p['name']: p['id'] for p in plugins}


def build():
    from PIL import Image
    OUT.mkdir(parents=True, exist_ok=True)
    for name, pid in names().items():
        png = RES / f'{pid}_icon.png'
        if not png.exists():
            print('no mark yet:', name); continue
        im = Image.open(png).convert('RGBA')
        im.save(OUT / f'{name}.ico', sizes=[(s, s) for s in SIZES])
        print('made', name)


def check():
    bad = []
    for iss in sorted((ROOT / 'installer').glob('*.iss')):
        if iss.name in ('app-icon.iss', 'RONE_Plugins.iss', 'RONE_AAX.iss', 'RoneStemsFixer.iss'):
            continue  # the Center and the AAX bundle carry the brand icon; Stems is not on sale
        text = iss.read_text(encoding='utf-8-sig')
        app = re.search(r'^AppName=(.+?)\s*$', text, re.M).group(1)
        if app not in names():
            continue  # not released yet
        if '#include "app-icon.iss"' not in text:
            bad.append(f'{iss.name}: no #include "app-icon.iss"')
        if not (OUT / f'{app}.ico').exists():
            bad.append(f'{iss.name}: no art/app-icons/{app}.ico')
    print('\n'.join(bad) or 'every installer has its icon')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(check() if '--check' in sys.argv else build())
