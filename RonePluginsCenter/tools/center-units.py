"""The Center's pictures of the units: Resources/units/unit_<PluginId>.webp.

    python RonePluginsCenter/tools/center-units.py            # every plugin in the table
    python RonePluginsCenter/tools/center-units.py rone-max   # one plugin

Source = the straight front view of the brand kit (rone-brain/brand/kit/assets/views/<slug>/front.webp), made by
`WEBSITE RONE AUDIO/scripts/unit-render/views.py --unit <slug>`. The Center shows every unit from the front since the
Hardware redesign (Liran approved the mockup 21.12.2026); never drop a 3/4 cutout in here, one angled unit between
front ones looks like a mistake. RONE VST MANAGER is an app: its picture is its own window and is not made here.
"""
import sys
from pathlib import Path
from PIL import Image

HERE = Path(__file__).resolve().parent
OUT = HERE.parent / 'Resources' / 'units'
KIT = Path(r'D:/RONE PLUGINS/rone-brain/brand/kit/assets/views')
LONG = 900      # px on the longer side: the plugin page shows a unit up to about 440 px, twice that on a 200 % screen
UNITS = {
    'afterspace': 'RoneAfterspace', 'reverse-reverb': 'ReverseReverb', 'rone-1176': 'Rone1176', 'rone-2a': 'Rone2A',
    'rone-analyzer': 'RONEAnalyzer', 'rone-clipper': 'RoneClipper', 'rone-delay': 'RoneDelay', 'rone-dmt': 'RoneGrain',
    'rone-eclipse': 'RoneFilter', 'rone-flanger': 'RoneFlanger', 'rone-fuzz': 'RoneFuzz', 'rone-hook': 'RoneHook',
    'rone-iron': 'RoneIron', 'rone-listen': 'RoneListen', 'rone-panorama': 'RonePanorama', 'rone-reverb': 'RoneReverb',
    'rone-rise': 'RoneRise', 'rone-sidechain': 'RoneSidechain', 'rone-stucker': 'RoneStucker',
    'rone-stutter': 'RoneStutter', 'rone-throw': 'RoneThrow', 'rone-timer': 'RoneTimer', 'rone-wide': 'RoneWide',
    'rone-max': 'RoneMax', 'rone-tonic': 'RoneTonic',
}

def make(slug):
    im = Image.open(KIT / slug / 'front.webp').convert('RGBA')
    im = im.crop(im.getchannel('A').getbbox())
    k = LONG / max(im.size)
    im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    dst = OUT / f'unit_{UNITS[slug]}.webp'
    im.save(dst, 'WEBP', quality=86, method=6)
    print(f'{slug:16} -> {dst.name:26} {im.width}x{im.height}  {dst.stat().st_size // 1024} KB')

asked = sys.argv[1:]
# With no name: only the units the Center already carries (a plugin joins with its own release).
for s in asked or [s for s, pid in UNITS.items() if (OUT / f'unit_{pid}.webp').exists()]:
    make(s)
