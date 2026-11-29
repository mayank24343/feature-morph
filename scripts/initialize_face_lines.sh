#!/usr/bin/env bash
set -euo pipefail

# Usage: initialize_face_lines.sh IMAGE_A IMAGE_B OUTPUT_DIR REGIONS DENSITY
# FACE_PYTHON can point to the user's existing Python interpreter. In WSL it
# may be a Windows python.exe; paths are converted to Windows UNC paths then.
IMAGE_A="$(realpath "$1")"; IMAGE_B="$(realpath "$2")"; OUTPUT_DIR="$3"; REGIONS="$4"; DENSITY="$5"
mkdir -p "$OUTPUT_DIR"
OUTPUT_DIR="$(realpath "$OUTPUT_DIR")"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
FACE_SCRIPT="$SCRIPT_DIR/face_initializer/face_feature_lines.py"
MODEL_PATH="$(cd "$SCRIPT_DIR/.." && pwd)/models/face_landmarker.task"
PYTHON_CMD="${FACE_PYTHON:-python3}"

if [[ "$PYTHON_CMD" == *.exe ]]; then
  command -v wslpath >/dev/null || { echo "wslpath is required to call Windows Python from WSL" >&2; exit 2; }
  IMAGE_A="$(wslpath -w "$IMAGE_A")"
  IMAGE_B="$(wslpath -w "$IMAGE_B")"
  OUTPUT_DIR="$(wslpath -w "$OUTPUT_DIR")"
  FACE_SCRIPT="$(wslpath -w "$FACE_SCRIPT")"
  MODEL_PATH="$(wslpath -w "$MODEL_PATH")"
  # The model is expected beside the script in face_initializer/models.
  "$PYTHON_CMD" "$FACE_SCRIPT" "$IMAGE_A" "$IMAGE_B" --regions "$REGIONS" --density "$DENSITY" --output-dir "$OUTPUT_DIR" --model "$MODEL_PATH"
else
  "$PYTHON_CMD" "$FACE_SCRIPT" "$IMAGE_A" "$IMAGE_B" --regions "$REGIONS" --density "$DENSITY" --output-dir "$OUTPUT_DIR" --model "$MODEL_PATH"
fi
