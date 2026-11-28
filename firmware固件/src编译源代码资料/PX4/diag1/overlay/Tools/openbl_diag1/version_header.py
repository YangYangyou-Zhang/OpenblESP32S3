#!/usr/bin/env python3
"""Emit the PX4 version header for this exact Git-free source export."""
import argparse
from pathlib import Path

BASE = '090e22da07d36507529ec359ac8e8249f49ecf3e'
KERNEL = '75819a38b59a1814a836525f48a95f76153043ee'
APPS = '8ff533beb37eeef1f288c467acd7c50b542464eb'
MAVLINK = '5bfd76d80281f6027134e854aafe6cb3dbfbe9e1'
TAG = 'v1.16.0-rc1'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    required = {'.git-revision': BASE, '.openbl-source-tag': TAG,
                'platforms/nuttx/NuttX/nuttx/.git-revision': KERNEL,
                'platforms/nuttx/NuttX/apps/.git-revision': APPS,
                'src/modules/mavlink/mavlink/.git-revision': MAVLINK}
    for filename, expected in required.items():
        if (args.source / filename).read_text(encoding='ascii').strip() != expected:
            parser.error(f'wrong pin in {filename}')
    header = f'''// Generated from verified upstream export pins, not a new project Git revision.
#pragma once
#define PX4_GIT_VERSION_STR "{BASE}"
#define PX4_GIT_VERSION_BINARY 0x{BASE[:16]}
#define PX4_GIT_TAG_STR "{TAG}"
#define PX4_GIT_BRANCH_NAME "openbl-esp32s3-diag1"
#define PX4_GIT_OEM_VERSION_STR "OpenblESP32S3 PX4 diag1"
#define PX4_GIT_TAG_OR_BRANCH_NAME "openbl-esp32s3-diag1"
// Needed by the mavlink module (gcs target); the diag target never links it.
#define MAVLINK_LIB_GIT_VERSION_STR "{MAVLINK}"
#define MAVLINK_LIB_GIT_VERSION_BINARY 0x{MAVLINK[:16]}
#define NUTTX_GIT_VERSION_STR "{KERNEL}"
#define NUTTX_GIT_VERSION_BINARY 0x{KERNEL[:16]}
// The fork pins a commit on the 12.10 line, not a published kernel release tag.
#define NUTTX_GIT_TAG_STR "v12.10.0-dev"
'''
    args.output.write_text(header, encoding='ascii')


if __name__ == '__main__':
    main()
