"""Builds the Plugins Center installer artwork (approved by Liran 5.12.2026) from art.html with headless Edge.

    python installer/art/source/build.py

Writes, for Inno Setup 6.7+ (installer/RONE_Plugins.iss - several sizes each, Setup picks the one that fits
the screen's scaling):
    installer/art/wizard-side-*.png   WizardImageFile      Welcome / Finish left image, 202x386 at 100%
    installer/art/wizard-back-*.png   WizardBackImageFile  one picture behind EVERY page: keep text areas empty
    installer/art/wizard-small-*.png  WizardSmallImageFile the Center's app icon, top right
    installer/art/setup.ico           SetupIconFile        Setup.exe icon = the Center's app icon
and installer/mac/dmg-background(@2x).png for scripts/ci/make-center-dmg.sh (its icon points match the plates).

The logo is the site header lockup (R line mark + RONE PLUGINS, WEBSITE RONE AUDIO/index.html #nav). Never put
a logo PNG in here: an old one slipped into the first mockup.
"""
import os, pathlib, subprocess, tempfile
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
INSTALLER = os.path.dirname(os.path.dirname(HERE))
ROOT = os.path.dirname(INSTALLER)
WIN = os.path.join(INSTALLER, 'art')
MAC = os.path.join(INSTALLER, 'mac')
APP_ICON = os.path.join(ROOT, 'RonePluginsCenter', 'Resources', 'AppIcon.png')
EDGE = os.environ.get('RONE_EDGE', r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe')
PROFILE = tempfile.mkdtemp(prefix='rone-art-edge-')


def shoot(which, w, h, scale, out):
    url = pathlib.Path(HERE, 'art.html').as_uri() + '?a=' + which
    subprocess.run([EDGE, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run',
                    f'--user-data-dir={PROFILE}', f'--window-size={w},{h}',
                    f'--force-device-scale-factor={scale}', '--virtual-time-budget=4000',
                    '--default-background-color=00000000', f'--screenshot={out}', url],
                   check=True, capture_output=True)
    im = Image.open(out)
    want = (round(w * scale), round(h * scale))
    if im.size != want:                      # Edge rounds fractional scales its own way
        im = im.resize(want, Image.LANCZOS)
    im.convert('RGB').save(out)
    print(os.path.relpath(out, ROOT), im.size)


for pct, s in ((100, 1), (150, 1.5), (200, 2), (250, 2.65)):
    shoot('side', 202, 386, s, os.path.join(WIN, f'wizard-side-{pct}.png'))
for pct, s in ((100, 1), (150, 1.67), (200, 2.14), (250, 2.75)):
    shoot('back', 596, 432, s, os.path.join(WIN, f'wizard-back-{pct}.png'))
shoot('dmg', 640, 460, 1, os.path.join(MAC, 'dmg-background.png'))
shoot('dmg', 640, 460, 2, os.path.join(MAC, 'dmg-background@2x.png'))

icon = Image.open(APP_ICON).convert('RGBA')
for px in (58, 77, 97, 116, 124, 143, 159):
    icon.resize((px, px), Image.LANCZOS).save(os.path.join(WIN, f'wizard-small-{px}.png'))
icon.save(os.path.join(WIN, 'setup.ico'), sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
print('installer/art/setup.ico')
