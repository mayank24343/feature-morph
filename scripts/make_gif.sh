#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 2 ]]; then echo "Usage: $0 <frames_directory> <output.gif> [fps]" >&2; exit 2; fi
FRAMES_DIR="$1"; OUTPUT="$2"; FPS="${3:-15}"
ffmpeg -y -framerate "$FPS" -i "$FRAMES_DIR/frame_%04d.png" -vf "split[s0][s1];[s0]palettegen[p];[s1][p]paletteuse" "$OUTPUT"
