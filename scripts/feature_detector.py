#!/usr/bin/env python3
"""Auto-initialize feature lines for an image pair.

Output JSON (shared format with the C++ editor), pixel coords, origin BOTTOM-LEFT:
{
  "image0": "a.png", "image1": "b.png", "width": W, "height": H,
  "lines0": [{"p": [x, y], "q": [x, y]}, ...],
  "lines1": [{"p": [x, y], "q": [x, y]}, ...]
}
"""
import argparse
import json
from pathlib import Path

import cv2
import numpy as np


def detect_lines(img_bgr: np.ndarray, max_lines: int):
    """Return up to max_lines segments [(x1, y1, x2, y2)] in image (top-left) coords.

    Rule-based baseline: Canny + probabilistic Hough, longest segments first.
    TODO: replace/extend with learned detectors (e.g. facial landmarks, LSD, SuperPoint).
    """
    gray = cv2.cvtColor(img_bgr, cv2.COLOR_BGR2GRAY)
    edges = cv2.Canny(cv2.GaussianBlur(gray, (5, 5), 0), 50, 150)
    segs = cv2.HoughLinesP(edges, 1, np.pi / 180, threshold=50,
                           minLineLength=0.1 * min(gray.shape), maxLineGap=10)
    if segs is None:
        return []
    segs = segs[:, 0, :].astype(float)
    lengths = np.hypot(segs[:, 2] - segs[:, 0], segs[:, 3] - segs[:, 1])
    order = np.argsort(-lengths)[:max_lines]
    # TODO: non-max suppression of near-duplicate lines
    return [tuple(segs[i]) for i in order]


def to_gl_coords(segs, height: int):
    """Flip y so origin is bottom-left (matches the C++ side)."""
    return [{"p": [x1, height - y1], "q": [x2, height - y2]} for x1, y1, x2, y2 in segs]


def match_lines(lines0, lines1):
    """Establish correspondences between the two detected sets.

    TODO: real matching (e.g. by descriptor / geometric consistency).
    Placeholder: pair by order and truncate to the shorter list.
    """
    n = min(len(lines0), len(lines1))
    return lines0[:n], lines1[:n]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("image0", type=Path)
    ap.add_argument("image1", type=Path)
    ap.add_argument("-o", "--output", type=Path, default=Path("assets/lines/auto_lines.json"))
    ap.add_argument("--max-lines", type=int, default=16)
    args = ap.parse_args()

    im0, im1 = cv2.imread(str(args.image0)), cv2.imread(str(args.image1))
    if im0 is None or im1 is None:
        raise SystemExit("Could not read input images")
    if im0.shape != im1.shape:
        im1 = cv2.resize(im1, (im0.shape[1], im0.shape[0]))
    h, w = im0.shape[:2]

    l0 = to_gl_coords(detect_lines(im0, args.max_lines), h)
    l1 = to_gl_coords(detect_lines(im1, args.max_lines), h)
    l0, l1 = match_lines(l0, l1)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps({
        "image0": args.image0.name, "image1": args.image1.name,
        "width": w, "height": h, "lines0": l0, "lines1": l1,
    }, indent=2))
    print(f"Wrote {len(l0)} line pairs to {args.output}")


if __name__ == "__main__":
    main()