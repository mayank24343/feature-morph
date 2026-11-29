#!/usr/bin/env bash
set -euo pipefail
if [[ $# -lt 2 ]]; then echo "Usage: $0 <frames_directory> <output.mp4> [fps]" >&2; exit 2; fi
FRAMES_DIR="$1"; OUTPUT="$2"; FPS="${3:-30}"
ffmpeg -y -framerate "$FPS" -i "$FRAMES_DIR/frame_%04d.png" -c:v libx264 -pix_fmt yuv420p -crf 18 -movflags +faststart "$OUTPUT"
