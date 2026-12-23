#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

root="$(cd "$(dirname "$0")" && pwd)"

if ! command -v psp-gcc >/dev/null 2>&1; then
    for candidate in "${PSPDEV:-}" "$HOME/pspdev" /usr/local/pspdev /opt/pspdev; do
        if [ -n "$candidate" ] && [ -x "$candidate/bin/psp-gcc" ]; then
            export PSPDEV="$candidate"
            export PATH="$candidate/bin:$PATH"
            break
        fi
    done
fi
if ! command -v psp-gcc >/dev/null 2>&1; then
    echo "psp-gcc not found; install PSPDEV and put it on PATH or set PSPDEV" >&2
    exit 1
fi
if ! command -v zip >/dev/null 2>&1; then
    echo "zip not found; install zip to create the release package" >&2
    exit 1
fi

make -C "$root/plugin" clean >/dev/null
make -C "$root/plugin" >/dev/null

dist="$root/dist/PortableOpsPPSSPP"
rm -rf "$dist"
mkdir -p "$dist/PSP/PLUGINS/PortableOpsPPSSPP" "$dist/PSP/Cheats"
cp "$root/plugin/portable_ops_ppsspp.prx" "$root/plugin/plugin.ini" "$root/plugin/config.ini" \
   "$dist/PSP/PLUGINS/PortableOpsPPSSPP/"
cp "$root"/cheats/*.ini "$dist/PSP/Cheats/"
cp "$root/README.md" "$root/CHANGELOG.md" "$root/THIRD_PARTY_NOTICES.md" "$root/LICENSE" "$dist/"

(cd "$dist" && rm -f "$root/dist/PortableOpsPPSSPP.zip" && zip -qr "$root/dist/PortableOpsPPSSPP.zip" .)
echo "wrote $root/dist/PortableOpsPPSSPP.zip"

find "$dist" -type f -printf '%P\n' | sort
