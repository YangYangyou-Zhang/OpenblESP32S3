#!/usr/bin/env python3
"""Apply the sensors/gcs target on top of a diag1-applied private export.

The baseline is the pinned community fork v1.16.0-rc1 (090e22da) with the
diag1 package already applied: boards/openbl/esp32s3/src/openbl_diag.c and
ROMFS/openbl_esp32s3_diag/init.d/rcS must exist. This script installs the
files under overlay/ verbatim. New files are created exclusively; files that
already exist with different content are backed up to <name>.pre-sensors
(exclusive create) before they are replaced, so an in-tree diff against the
pre-sensors state is always possible.

No checkout, download, erase, serial access or flash write happens here.

Usage:
    python3 apply_overlay.py /path/to/private/PX4-Autopilot [--dry-run]
Then verify the result against SOURCE-SHA256SUMS.
"""
import argparse
import hashlib
import shutil
from pathlib import Path

ROOT = '090e22da07d36507529ec359ac8e8249f49ecf3e'
PINS = {
    '.': ROOT,
    'platforms/nuttx/NuttX/nuttx': '75819a38b59a1814a836525f48a95f76153043ee',
    'platforms/nuttx/NuttX/apps': '8ff533beb37eeef1f288c467acd7c50b542464eb',
    'platforms/nuttx/NuttX/nuttx/arch/xtensa/src/esp32s3/esp-hal-3rdparty': '65d20bfeed8dc22ff6eb096cea4486f925b92f1e',
}
DIAG1_MARKERS = (
    'boards/openbl/esp32s3/src/openbl_diag.c',
    'ROMFS/openbl_esp32s3_diag/init.d/rcS',
    'boards/openbl/esp32s3/nuttx-config/nsh/defconfig',
)


def sha256(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1 << 20), b''):
            h.update(chunk)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('export', type=Path, help='private export with diag1 already applied')
    ap.add_argument('--dry-run', action='store_true', help='print the plan, change nothing')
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
    for marker in DIAG1_MARKERS:
        if not (root / marker).is_file():
            ap.error(f'diag1 is not applied yet (missing {marker}); apply PX4/diag1 first')

    here = Path(__file__).resolve().parent
    overlay = here / 'overlay'
    manifest = {}
    for line in (here / 'SOURCE-SHA256SUMS').read_text(encoding='utf-8').splitlines():
        digest, rel = line.split('  ', 1)
        manifest[rel] = digest

    plan = []
    for src in sorted(f for f in overlay.rglob('*') if f.is_file()):
        rel = src.relative_to(overlay).as_posix()
        dst = root / rel
        if not dst.exists():
            plan.append(('create', rel, src, dst))
        elif sha256(dst) == sha256(src):
            plan.append(('same', rel, src, dst))
        else:
            backup = dst.with_name(dst.name + '.pre-sensors')
            if backup.exists():
                ap.error(f'backup already exists, inspect before re-running: {backup}')
            plan.append(('replace', rel, src, dst))

    for action, rel, _, _ in plan:
        print(f'{action:8s} {rel}')
    if args.dry_run:
        print('dry run: nothing written')
        return

    installed = 0
    for action, rel, src, dst in plan:
        if action == 'same':
            continue
        dst.parent.mkdir(parents=True, exist_ok=True)
        if action == 'replace':
            backup = dst.with_name(dst.name + '.pre-sensors')
            with dst.open('rb') as f, backup.open('xb') as out:
                shutil.copyfileobj(f, out)
            print(f'  pre-sensors {rel}: {sha256(backup)}')
        with src.open('rb') as f, dst.open('wb') as out:
            shutil.copyfileobj(f, out)
        installed += 1

    bad = []
    for src in sorted(f for f in overlay.rglob('*') if f.is_file()):
        rel = src.relative_to(overlay).as_posix()
        expected = manifest.get('overlay/' + rel)
        if expected is None:
            raise SystemExit(f'SOURCE-SHA256SUMS has no entry for overlay/{rel}')
        if sha256(root / rel) != expected:
            bad.append(rel)
    if bad:
        raise SystemExit('installed files do not match SOURCE-SHA256SUMS: ' + ', '.join(bad))

    print(f'Installed {installed} file(s); all overlay files match SOURCE-SHA256SUMS.')


if __name__ == '__main__':
    main()
