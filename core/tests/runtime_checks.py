#!/usr/bin/env python3
"""Build and run small checks of the shipping runtime sources (Linux); no game files are needed.

  coop   coop_check.c: two players land on one enemy (dkcr_coop.c, Returns HD 1.0.0)
  pads   pads_check.c: which controller is whose, joining and leaving (pad_players.cpp, SDL's virtual gamepads)
  size   size_check.c: the picture's size follows a window that is resized (render_size.c, a hidden SDL window)

Programs go to core/build/test/. Exit code 0 when every check passes.
"""
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CHECKS = {
    'coop': (['tests/coop_check.c', 'runtime/dkcr_coop.c'], []),
    'pads': (['tests/pads_check.c', 'runtime/pad_players.cpp', 'runtime/third_party/lucent/src/player_devices.cpp'], ['-lSDL3', '-lstdc++']),
    'size': (['tests/size_check.c', 'runtime/render_size.c'], ['-lSDL3']),
}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('checks', nargs='*', metavar='CHECK', help='coop, pads, size (default: all)')
    ap.add_argument('--cc', default='clang', help='C compiler (default clang)')
    args = ap.parse_args()
    if unknown := set(args.checks) - set(CHECKS):
        ap.error(f'no check named {", ".join(sorted(unknown))}')
    work = ROOT / 'build' / 'test'
    work.mkdir(parents=True, exist_ok=True)
    failed = 0
    for name in args.checks or CHECKS:
        sources, libs = CHECKS[name]
        exe = work / f'{name}_check'
        flags = ['-O1', '-march=x86-64-v3', '-fno-strict-aliasing', '-Wall', '-Wextra', '-I', str(ROOT / 'runtime'),
                 '-I', str(ROOT / 'runtime/third_party/lucent/include')]
        objects = []
        for source in sources:
            objects.append(work / f'{name}_{Path(source).name}.o')
            std = '-std=c++20' if source.endswith('.cpp') else '-std=gnu17'
            subprocess.check_call([args.cc, std, *flags, '-c', str(ROOT / source), '-o', str(objects[-1])])
        subprocess.check_call([args.cc, *map(str, objects), '-o', str(exe), *libs])
        failed |= subprocess.run([str(exe)]).returncode != 0
    return int(failed)


if __name__ == '__main__':
    sys.exit(main())
