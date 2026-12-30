#!/usr/bin/env python3
"""Rasterises the shared Xbox and PlayStation button pictures into core/runtime/button_pictures_art.h.

The pictures are the SVGs of port-assets' sets gamepad-xbox360 and gamepad-playstation, which share their names
(https://github.com/SomeoneIsWorking/port-assets, MIT), each cut to what it draws, at most SIZE pixels on its longer side, as RGBA packed with zlib. The header is checked in, so a build
of the runtime does not need this tool. Run it again when a set changes:

    uv run --no-project --with resvg-py --with pillow python core/tools/draw_button_pictures.py --port-assets DIR
"""
import argparse
import io
import zlib
from pathlib import Path

SETS = ('gamepad-xbox360', 'gamepad-playstation')
SIZE = 160   # the largest place a game has for one is 148 pixels
NAMES = ('face_a face_b face_x face_y lb rb lt rt menu view ls rs dpad dpad_left dpad_up dpad_right dpad_down '
         'stick stick_l stick_r ls_down ls_up ls_left ls_right').split()
OUT = Path(__file__).resolve().parents[1] / 'runtime' / 'button_pictures_art.h'


def picture(svg):
    import resvg_py
    from PIL import Image
    big = Image.open(io.BytesIO(bytes(resvg_py.svg_to_bytes(svg_path=str(svg), width=SIZE * 2, height=SIZE * 2)))).convert('RGBA')
    cut = big.crop(big.getchannel('A').getbbox())
    k = SIZE / max(cut.size)
    return cut.resize((round(cut.width * k), round(cut.height * k)), Image.LANCZOS)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--port-assets', type=Path, required=True, help='a checkout of port-assets')
    ap.add_argument('--out', type=Path, default=OUT, help='the header to write (default: %(default)s)')
    a = ap.parse_args()
    pictures = [picture(a.port_assets / 'sets' / s / f'{n}.svg') for s in SETS for n in NAMES]
    raw = b''.join(p.tobytes() for p in pictures)
    packed = zlib.compress(raw, 9)
    lines = ['// Made by tools/draw_button_pictures.py from port-assets (MIT, Copyright (c) 2026 SomeoneIsWorking).',
             '// RGBA pictures one after another, top row first, packed with zlib: one set after the other, both in the order of the enum.', '#pragma once', '#include <stdint.h>', '',
             'enum { ART_XBOX, ART_PLAYSTATION, ART_SETS };',
             'enum {', *(f'    ART_{n.upper()},' for n in NAMES), '    ART_COUNT', '};',
             'static const struct { uint16_t w, h; } art_size[ART_SETS * ART_COUNT] = {',
             *(f'    {{{p.width}, {p.height}}},' for p in pictures), '};',
             f'enum {{ ART_BYTES = {len(raw)} }};', 'static const uint8_t art_packed[] = {']
    lines += ['    ' + ','.join(str(b) for b in packed[i:i + 32]) + ',' for i in range(0, len(packed), 32)]
    a.out.write_text('\n'.join(lines + ['};', '']))
    print(f'{a.out}: {len(pictures)} pictures, {len(packed)} bytes packed')


if __name__ == '__main__':
    main()
