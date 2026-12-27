#!/usr/bin/env bash
# denoise.sh <in.png> <out.png>: Open Image Denoise (.toolchains/oidn), as Debian's Blender is built without it.
set -euo pipefail
oidn=$(cd "$(dirname "$0")/../../.toolchains/oidn" && pwd)
t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
magick "$1" -alpha off -depth 32 -define quantum:format=floating-point -endian LSB "$t/in.pfm"
LD_LIBRARY_PATH=$oidn/lib "$oidn/bin/oidnDenoise" --ldr "$t/in.pfm" --srgb -o "$t/out.pfm" >/dev/null
magick "$t/out.pfm" -depth 8 "$2"
