"""Exercise Orbloom on Violet Agent Preview (never a physical phone)."""
import argparse
import json
import subprocess
import sys
import time
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parent
support = Path.home() / 'Library/Application Support/Violet Agent'
cli = [sys.executable, str(Path.home() / 'Developer/VioletOS/tools/violet_emu.py'),
       'ctl', '--support-dir', str(support)]


def ctl(*args):
    data = json.loads(subprocess.check_output([*cli, *map(str, args)], timeout=30))
    if not data.get('ok'):
        raise RuntimeError(data.get('error', 'Preview request failed'))
    return data


def active():
    return ctl('status')['shm'].get('fgApp') == 'orbloom'


def frame():
    path = support / 'screenshots' / ('orbloom-%d.png' % time.time_ns())
    ctl('screenshot', path)
    with Image.open(path) as image:
        return image.convert('RGB')


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--installed', action='store_true', help='Test the installed demo instead of installing')
    args = parser.parse_args()
    check(ctl('status').get('emulatorOnline'), 'Start Preview first')
    apps = ctl('apps', 'list')
    check(apps.get('online'), 'No live app listing')
    names = {app['name'] for app in apps['apps']}
    if args.installed:
        check('orbloom' in names, 'Install Orbloom first')
        ctl('apps', 'launch', 'orbloom')
    else:
        names.update(apps.get('initfsAppNames', []))
        check('orbloom' not in names, 'Refusing to overwrite an existing app')
        ctl('apps', 'install', 'orbloom', root/'out/orbloom.elf', '--title', 'Orbloom', '--launch')
    time.sleep(2)
    check(active(), 'Orbloom not in foreground')
    first = frame()
    center = (360, 800)
    colors = [(255, 206, 133), (102, 227, 205)]
    initial = first.getpixel(center)
    check(initial in colors, 'Missing sun')
    expected = colors[1 - colors.index(initial)]
    region = (100, 540, 620, 1060)
    for _ in range(3):
        time.sleep(0.23)
        if first.crop(region).tobytes() != frame().crop(region).tobytes():
            break
    else:
        raise RuntimeError('No animation')
    check(active(), 'Focus lost')
    ctl('tap', *center)
    time.sleep(0.6)
    check(frame().getpixel(center) == expected, 'Touch or save failed')
    check(active(), 'Focus lost')
    ctl('tap', 360, 1370)
    time.sleep(1)
    check(not active(), 'Quit failed')
    ctl('apps', 'launch', 'orbloom')
    time.sleep(2)
    check(active() and frame().getpixel(center) == expected, 'Restore failed')
    print('PASS: draw, animation, tap, quit and reload')


if __name__ == '__main__':
    main()
