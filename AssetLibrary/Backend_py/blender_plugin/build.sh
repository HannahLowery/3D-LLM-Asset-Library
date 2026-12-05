#!/bin/sh
# Builds asset_library-<version>.zip (install it in Blender: Preferences → Add-ons → Install from Disk…)
set -e
cd "$(dirname "$0")"
BLENDER="${BLENDER:-/Applications/Blender.app/Contents/MacOS/Blender}"
find asset_library -name __pycache__ -prune -exec rm -rf {} +
"$BLENDER" --command extension validate asset_library
"$BLENDER" --command extension build --source-dir asset_library --output-dir .
