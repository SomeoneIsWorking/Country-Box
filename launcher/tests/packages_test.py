#!/usr/bin/env python3
# Country-Box: test of games read from the player's own packages (launcher/src/packages.cpp). Uses a scratch library and
# symbolic links to the packages, which are only read.
#
#   python3 launcher/tests/packages_test.py build/launcher/country-box-launcher GAME PACKAGE [UPDATE] [--copy EXTRACTED]
#
# GAME is returns or freeze. With --copy, the program files kept in the library are compared with the extracted ones.
import argparse
import filecmp
import json
import os
import subprocess
import tempfile
from pathlib import Path

fails = 0


def check(ok, what):
    global fails
    print(('ok    ' if ok else 'FAIL  ') + what)
    fails += not ok


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('exe')
    ap.add_argument('game', choices=('returns', 'freeze'))
    ap.add_argument('package', type=Path)
    ap.add_argument('update', type=Path, nargs='?')
    ap.add_argument('--copy', type=Path)
    a = ap.parse_args()
    gid = {'returns': 'dkcrhd', 'freeze': 'dkctf'}[a.game]
    other = {'returns': 'freeze', 'freeze': 'returns'}[a.game]
    with tempfile.TemporaryDirectory(prefix='cb-packages-') as t:
        home, roms = Path(t) / 'home', Path(t) / 'roms'
        home.mkdir()
        roms.mkdir()
        links = [roms / p.name for p in (a.package, a.update) if p]
        for link, target in zip(links, (a.package, a.update)):
            link.symlink_to(target.resolve())

        def run(*args, **env):
            p = subprocess.run([a.exe, *args], capture_output=True, text=True, timeout=600,
                               env=dict(os.environ, CB_LAUNCHER_HOME=str(home), **env))
            return p.returncode, json.loads(p.stdout)

        def state():
            return next(g for g in run('--status')[1]['games'] if g['id'] == gid)

        rc, r = run('--add', a.game, str(roms), '--quick')
        check(rc == 0 and r['ok'], f'the folder of the packages is accepted ({r["explain"]})')
        lib = home / 'packages' / gid
        check(sorted(p.name for p in (lib / 'romfs').iterdir()) == ['files.tsv', 'packages.txt'], 'no game file is copied')
        check(state()['state'] == 'needs_build', 'the game can be prepared')
        if a.copy:
            names = [p.name for p in (a.copy / 'exefs').iterdir()]
            same = filecmp.cmpfiles(lib / 'exefs', a.copy / 'exefs', names, shallow=False)[0]
            check(sorted(same) == sorted(names), 'the program files are those of the extracted copy')
            rows = sorted(line.split('\t', 1) for line in (lib / 'romfs' / 'files.tsv').read_text().splitlines())
            tree = sorted([str(p.stat().st_size), p.relative_to(a.copy / 'romfs').as_posix()]
                          for p in (a.copy / 'romfs').rglob('*') if p.is_file())
            check(rows == tree, 'the list of files is that of the extracted copy')
        rc, r = run('--verify', a.game, str(links[0]), '--quick')
        check(rc == 0 and r['ok'], 'the package itself is accepted')
        rc, r = run('--verify', other, str(roms), '--quick')
        check(rc == 1 and r['result'] == 'other_game', 'the other game says whose packages these are')
        moved = links[0].with_suffix('.moved')
        links[0].rename(moved)
        s = state()
        check(s['state'] == 'copy_missing' and links[0].name in s['detail'], 'a moved package is named')
        rc, r = run('--verify', a.game, str(lib), '--quick')
        check(rc == 1 and r['result'] == 'package_gone' and links[0].name in r['headline'], 'and its check says so')
        moved.rename(links[0])
        check(state()['state'] == 'needs_build', 'back in its place, the game is ready again')
        (roms / 'prod.keys').write_text('header_key = 00\n')
        rc, r = run('--verify', a.game, str(roms), '--quick')
        check(rc == 0 and r['ok'], 'a key file that does not fit is passed over')
        links[0].unlink()
        links[0].write_bytes(b'PFS0' + bytes(100))
        rc, r = run('--verify', a.game, str(links[0]), '--quick')
        check(rc == 1 and r['result'] == 'packed' and r['details'], 'a damaged package gives the reason')
    print('FAILED' if fails else 'all passed')
    raise SystemExit(bool(fails))


if __name__ == '__main__':
    main()
