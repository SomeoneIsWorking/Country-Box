#!/usr/bin/env python3
"""Put this tree's launcher, build kit sources and package files into a released Country-Box AppImage.

    python3 launcher/repack_appimage.py RELEASE.AppImage OUT.AppImage [--launcher FILE]

Everything else of the release stays as it is: the AppImage runtime, SDL, the compiler kit and the shader translator.
The launcher is build/launcher/country-box-launcher (launcher/build.py); built on this machine, it needs this machine's
C library or a newer one. launcher/make_appimage.sh makes a whole AppImage for every distribution instead.
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('release', type=Path)
    ap.add_argument('out', type=Path)
    ap.add_argument('--launcher', type=Path, default=ROOT / 'build' / 'launcher' / 'country-box-launcher')
    a = ap.parse_args()
    release, out = a.release.resolve(), a.out.resolve()
    for tool in ('unsquashfs', 'mksquashfs'):
        if not shutil.which(tool):
            sys.exit(f'missing: {tool} (squashfs-tools)')
    offset = int(subprocess.run([str(release), '--appimage-offset'], check=True, capture_output=True, text=True).stdout)
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent, prefix='repack-') as tmp:
        tree, image = Path(tmp) / 'AppDir', Path(tmp) / 'image'
        subprocess.run(['unsquashfs', '-q', '-n', '-no-xattrs', '-o', str(offset), '-d', str(tree), str(release)], check=True)
        shutil.copy2(a.launcher, tree / 'usr' / 'bin' / 'country-box-launcher')
        for file in (ROOT / 'launcher' / 'appimage' / 'AppRun', ROOT / 'launcher' / 'appimage' / 'country-box.desktop',
                     ROOT / 'recomplauncher.json'):
            shutil.copy2(file, tree / file.name)
        kit = tree / 'usr' / 'share' / 'country-box' / 'prep'
        old = Path(tmp) / 'old-prep'
        kit.rename(old)
        subprocess.run([sys.executable, str(ROOT / 'launcher' / 'make_prep_payload.py'), str(kit), '--xlate',
                        str(old / 'build' / 'xlate')], check=True)
        subprocess.run(['mksquashfs', str(tree), str(image), '-root-owned', '-noappend', '-no-xattrs', '-quiet', '-no-progress',
                        '-comp', 'zstd'], check=True)
        part = out.with_name(out.name + '.part')
        with part.open('wb') as f, release.open('rb') as head, image.open('rb') as body:
            f.write(head.read(offset))
            shutil.copyfileobj(body, f)
        part.chmod(0o755)
        os.replace(part, out)
    print(f'built {out}')


if __name__ == '__main__':
    main()
