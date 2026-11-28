#!/usr/bin/env python3
"""Apply diag1 only to a clean, private export of the exact upstream revisions.
Requires GNU patch. No checkout, download, erase, serial access, or flash write.
"""
import argparse
from pathlib import Path
import shutil
import subprocess

ROOT = '090e22da07d36507529ec359ac8e8249f49ecf3e'
PINS = {
    '.': ROOT,
    'platforms/nuttx/NuttX/nuttx': '75819a38b59a1814a836525f48a95f76153043ee',
    'platforms/nuttx/NuttX/apps': '8ff533beb37eeef1f288c467acd7c50b542464eb',
    'platforms/nuttx/NuttX/nuttx/arch/xtensa/src/esp32s3/esp-hal-3rdparty': '65d20bfeed8dc22ff6eb096cea4486f925b92f1e',
}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('export', type=Path, help='isolated upstream export (not a Git working tree)')
    args = ap.parse_args()
    root = args.export.resolve(strict=True)
    if any((p / '.git').exists() for p in (root, *root.parents)):
        ap.error('use a separate source export, not a Git checkout')
    for sub, rev in PINS.items():
        pin = root / sub / '.git-revision'
        if not pin.is_file() or pin.read_text(encoding='ascii').strip() != rev:
            ap.error(f'missing or wrong source revision: {pin}')
    if (root / '.openbl-source-tag').read_text(encoding='ascii').strip() != 'v1.16.0-rc1':
        ap.error('wrong fork tag')
    here = Path(__file__).resolve().parent
    overlay = here / 'overlay'
    files = sorted(f for f in overlay.rglob('*') if f.is_file())
    for f in files:
        dst = root / f.relative_to(overlay)
        if dst.exists() or dst.is_symlink() or root not in dst.resolve().parents:
            ap.error(f'not a fresh export: {dst}')
    for path in sorted((here / 'patches').glob('*.patch')):
        cmd = ['patch','--batch','--forward','--fuzz=0','-d',str(root),'-p1','-i',str(path)]
        subprocess.run(cmd + ['--dry-run'], check=True)
        subprocess.run(cmd, check=True)
    for f in files:
        dst = root / f.relative_to(overlay)
        dst.parent.mkdir(parents=True, exist_ok=True)
        with f.open('rb') as src, dst.open('xb') as out:
            shutil.copyfileobj(src, out)
    print(f'Installed {len(files)} overlay files into the pinned private export.')


if __name__ == '__main__':
    main()
