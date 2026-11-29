#!/usr/bin/env python3
"""
Interactive MediaPipe Face Landmarker topology inspector.

Keys:
  0      show all semantic regions
  1      head
  2      jaw / lower face
  3      eyebrows
  4      eyes
  5      nose
  6      mouth
  7      crease
  d      cycle sparse -> medium -> dense
  i      toggle landmark IDs (all 478)
  p      toggle landmark dots
  c      toggle your selected chain connections
  t      toggle tessellation candidate overlay
  s      save preview PNG + topology JSON
  q/ESC  quit

This tool is for inspecting topology candidates, not for silently approving
all mesh edges as Beier-Neely constraints.
"""
import argparse
import json
import sys
from pathlib import Path

import cv2
import mediapipe as mp
import numpy as np

from face_topology import CHAINS_BY_DENSITY, REGION_ORDER, chain_edges

# Region colors in BGR.
COLORS = {
    "head": (255, 210, 70),
    "jaw": (40, 210, 255),
    "brows": (0, 190, 255),
    "eyes": (70, 230, 90),
    "nose": (230, 100, 220),
    "mouth": (80, 130, 255),
    "crease": (180, 180, 255),
}
DENSITIES = ["sparse", "medium", "dense"]


def sparse_edges(chains, stride=3):
    """Nested sparse subset: every stride-th edge, plus each chain's final edge."""
    out = []
    for chain in chains:
        edges = list(zip(chain[:-1], chain[1:]))
        chosen = edges[::stride]
        if edges and edges[-1] not in chosen:
            chosen.append(edges[-1])
        out.extend((int(a), int(b)) for a, b in chosen)
    return out


def get_tessellation_edges():
    # Face Landmarker API exposes the canonical 478-landmark tessellation graph.
    # Keep the import isolated so a MediaPipe version mismatch is reported clearly.
    conn = mp.tasks.vision.FaceLandmarksConnections
    raw = conn.FACE_LANDMARKS_TESSELATION
    edges = []
    for e in raw:
        a = int(getattr(e, "start", getattr(e, "start_index", -1)))
        b = int(getattr(e, "end", getattr(e, "end_index", -1)))
        if a >= 0 and b >= 0:
            edges.append((a, b))
    return sorted(set(tuple(sorted(x)) for x in edges))


def detect_landmarks(image_rgb, model_path, confidence):
    options = mp.tasks.vision.FaceLandmarkerOptions(
        base_options=mp.tasks.BaseOptions(model_asset_path=str(model_path)),
        running_mode=mp.tasks.vision.RunningMode.IMAGE,
        num_faces=2,
        min_face_detection_confidence=confidence,
        min_face_presence_confidence=confidence,
        min_tracking_confidence=confidence,
        output_face_blendshapes=False,
        output_facial_transformation_matrixes=False,
    )
    mp_image = mp.Image(image_format=mp.ImageFormat.SRGB, data=image_rgb)
    with mp.tasks.vision.FaceLandmarker.create_from_options(options) as detector:
        result = detector.detect(mp_image)
    count = len(result.face_landmarks)
    if count != 1:
        raise RuntimeError(
            f"Expected exactly one face, detected {count}. "
            "Use a single-face, reasonably front-facing image."
        )
    points = np.array([[lm.x, lm.y, lm.z] for lm in result.face_landmarks[0]],
                      dtype=np.float32)
    if len(points) not in (468, 478):
        raise RuntimeError(f"Expected 468 or 478 landmarks, got {len(points)}.")
    return points


def scale_image(image, max_width, max_height):
    h, w = image.shape[:2]
    scale = min(max_width / w, max_height / h, 1.0)
    if scale < 1:
        image = cv2.resize(image, (int(w * scale), int(h * scale)),
                           interpolation=cv2.INTER_AREA)
    return image, scale


def make_canvas(image_rgb, landmarks, selected_regions, density, show_ids,
                show_points, show_contours, show_mesh, scale):
    h, w = image_rgb.shape[:2]
    canvas = cv2.cvtColor(image_rgb.copy(), cv2.COLOR_RGB2BGR)
    active = set(selected_regions)

    # Mesh candidate layer first, behind the curated contours.
    if show_mesh:
        try:
            mesh_edges = get_tessellation_edges()
        except Exception as exc:
            mesh_edges = []
            cv2.putText(canvas, f"Tessellation unavailable: {exc}", (12, h - 18),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.45, (0, 0, 255), 1, cv2.LINE_AA)
        for a, b in mesh_edges:
            if a >= len(landmarks) or b >= len(landmarks):
                continue
            p = tuple(np.round(landmarks[a, :2] * [w, h]).astype(int))
            q = tuple(np.round(landmarks[b, :2] * [w, h]).astype(int))
            cv2.line(canvas, p, q, (100, 100, 100), 1, cv2.LINE_AA)

    for region in REGION_ORDER:
        if region not in active:
            continue
        chains = CHAINS_BY_DENSITY[density].get(region, [])
        chosen = chain_edges(chains)
        color = COLORS[region]

        if show_contours:
            for a, b in chosen:
                if a >= len(landmarks) or b >= len(landmarks):
                    continue
                p = tuple(np.round(landmarks[a, :2] * [w, h]).astype(int))
                q = tuple(np.round(landmarks[b, :2] * [w, h]).astype(int))
                thickness = 3 if density == "sparse" else 2
                cv2.line(canvas, p, q, color, thickness, cv2.LINE_AA)

    if show_points or show_ids:
        for idx, lm in enumerate(landmarks):
            x, y = np.round(lm[:2] * [w, h]).astype(int)
            if show_points:
                cv2.circle(canvas, (x, y), 2, (235, 235, 235), -1, cv2.LINE_AA)
            if show_ids:
                cv2.putText(canvas, str(idx), (x + 3, y - 3),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.30, (255, 255, 255),
                            1, cv2.LINE_AA)

    labels = {
        "head": "1 Head",
        "jaw": "2 Jaw",
        "brows": "3 Brows",
        "eyes": "4 Eyes",
        "nose": "5 Nose",
        "mouth": "6 Mouth",
        "crease": "7 Crease",
    }
    y = 25
    cv2.rectangle(canvas, (8, 7), (min(w - 8, 440), 7 + 28 * 6), (9, 15, 26), -1)
    cv2.putText(canvas, f"FACE TOPOLOGY INSPECTOR | {density.upper()}",
                (16, y), cv2.FONT_HERSHEY_SIMPLEX, 0.55, (255, 255, 255), 1, cv2.LINE_AA)
    y += 25
    for region in REGION_ORDER:
        if region in active:
            txt = f"{labels[region]}: ON"
            color = COLORS[region]
        else:
            txt = f"{labels[region]}: off"
            color = (130, 130, 130)
        cv2.putText(canvas, txt, (16, y), cv2.FONT_HERSHEY_SIMPLEX,
                    0.43, color, 1, cv2.LINE_AA)
        y += 22

    footer = "0 all | 1-7 regions | d density | i IDs | p points | c lines | t mesh | s save | q quit"
    cv2.rectangle(canvas, (0, h - 30), (w, h), (9, 15, 26), -1)
    cv2.putText(canvas, footer, (10, h - 10), cv2.FONT_HERSHEY_SIMPLEX,
                0.42, (220, 225, 235), 1, cv2.LINE_AA)
    return canvas


def export_topology(path, landmarks, selected_regions, density, image_path):
    result = {
        "schema_version": 1,
        "model": "MediaPipe Face Landmarker",
        "landmark_count": int(len(landmarks)),
        "image": str(Path(image_path).resolve()),
        "coordinate_system": "normalized_image_coordinates",
        "density": density,
        "regions": {},
        "landmarks": [
            {"id": int(i), "x": float(p[0]), "y": float(p[1]), "z": float(p[2])}
            for i, p in enumerate(landmarks)
        ],
        "notes": [
            "Connections are the manually specified chains in this script.",
            "Sparse, medium, and dense use their own explicit chain lists; no edges are inferred.",
            "The tessellation overlay is optional visual context and is not included in exported connections."
        ]
    }
    for region in selected_regions:
        chains = CHAINS_BY_DENSITY[density].get(region, [])
        edges = chain_edges(chains)
        result["regions"][region] = {
            "chains": chains,
            "connections": [list(e) for e in edges],
            "connection_count": len(edges),
        }
    Path(path).write_text(json.dumps(result, indent=2), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description="Interactive visual inspector for MediaPipe facial topology.")
    parser.add_argument("image", type=Path, help="Single-face image")
    parser.add_argument("--model", type=Path, default=Path(__file__).resolve().parents[1] / "models" / "face_landmarker.task")
    parser.add_argument("--confidence", type=float, default=0.5)
    parser.add_argument("--density", choices=DENSITIES, default="sparse")
    parser.add_argument("--max-width", type=int, default=1500)
    parser.add_argument("--max-height", type=int, default=1000)
    parser.add_argument("--output-dir", type=Path, default=Path("topology_inspection"))
    args = parser.parse_args()

    if not args.image.exists():
        raise FileNotFoundError(f"Image not found: {args.image}")
    if not args.model.exists():
        raise FileNotFoundError(f"Model not found: {args.model}")

    bgr = cv2.imread(str(args.image), cv2.IMREAD_COLOR)
    if bgr is None:
        raise RuntimeError(f"Could not read image: {args.image}")
    image_rgb = cv2.cvtColor(bgr, cv2.COLOR_BGR2RGB)
    landmarks = detect_landmarks(image_rgb, args.model, args.confidence)
    display_rgb, scale = scale_image(image_rgb, args.max_width, args.max_height)
    # Scale normalized landmarks implicitly by drawing against display dimensions.
    selected = set(REGION_ORDER)
    density_idx = DENSITIES.index(args.density)
    show_ids = False
    show_points = True
    show_contours = True
    show_mesh = False

    window = "Face Topology Inspector"
    cv2.namedWindow(window, cv2.WINDOW_NORMAL)
    cv2.resizeWindow(window, display_rgb.shape[1], display_rgb.shape[0])

    print(f"Detected {len(landmarks)} landmarks. Window controls:")
    print("0=all, 1=head, 2=jaw, 3=brows, 4=eyes, 5=nose, 6=mouth, 7=crease")
    print("d=cycle density, i=toggle all IDs, p=toggle dots, c=toggle contours, t=toggle mesh")
    print("s=save PNG+JSON, q/ESC=quit")

    while True:
        density = DENSITIES[density_idx]
        canvas = make_canvas(display_rgb, landmarks, selected, density,
                             show_ids, show_points, show_contours, show_mesh, scale)
        cv2.imshow(window, canvas)
        key = cv2.waitKey(30) & 0xFF
        if key in (27, ord("q")):
            break
        elif key == ord("0"):
            selected = set(REGION_ORDER)
        elif key in [ord(str(i)) for i in range(1, 8)]:
            region = REGION_ORDER[key - ord("1")]
            if region in selected:
                selected.remove(region)
            else:
                selected.add(region)
        elif key == ord("d"):
            density_idx = (density_idx + 1) % len(DENSITIES)
        elif key == ord("i"):
            show_ids = not show_ids
        elif key == ord("p"):
            show_points = not show_points
        elif key == ord("c"):
            show_contours = not show_contours
        elif key == ord("t"):
            show_mesh = not show_mesh
        elif key == ord("s"):
            args.output_dir.mkdir(parents=True, exist_ok=True)
            stem = args.image.stem
            png_path = args.output_dir / f"{stem}_{density}_inspection.png"
            json_path = args.output_dir / f"{stem}_{density}_topology.json"
            cv2.imwrite(str(png_path), canvas)
            export_topology(json_path, landmarks, sorted(selected), density, args.image)
            print(f"Saved preview: {png_path}")
            print(f"Saved topology: {json_path}")

    cv2.destroyAllWindows()


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        sys.exit(1)
