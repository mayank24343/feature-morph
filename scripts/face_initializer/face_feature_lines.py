import argparse
import json
import sys
from pathlib import Path

import cv2
import mediapipe as mp
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_MODEL = ROOT / "models" / "face_landmarker.task"

from face_topology import CHAINS_BY_DENSITY, REGION_ORDER, chain_edges, parse_regions

REGION_COLORS = {
    "head": (255, 210, 70),
    "jaw": (0, 210, 255),
    "brows": (255, 180, 0),
    "eyes": (0, 220, 80),
    "nose": (255, 80, 180),
    "mouth": (80, 100, 255),
    "crease": (180, 180, 255),
}

def detect_one_face(image_rgb, model_path, confidence):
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
            "This version supports single-face pairs only."
        )
    return result.face_landmarks[0]

def load_image(path):
    bgr = cv2.imread(str(path), cv2.IMREAD_COLOR)
    if bgr is None:
        raise FileNotFoundError(f"Cannot read image: {path}")
    return cv2.cvtColor(bgr, cv2.COLOR_BGR2RGB)

def point_px(landmarks, index, width, height):
    lm = landmarks[index]
    return [float(lm.x * width), float(lm.y * height)]

def build_pairs(landmarks_a, size_a, landmarks_b, size_b, regions, density, min_length):
    wa, ha = size_a
    wb, hb = size_b
    pairs = []
    rejected = []
    selected_topology = CHAINS_BY_DENSITY[density]
    for region in regions:
        for i0, i1 in chain_edges(selected_topology.get(region, [])):
            a0 = point_px(landmarks_a, i0, wa, ha)
            a1 = point_px(landmarks_a, i1, wa, ha)
            b0 = point_px(landmarks_b, i0, wb, hb)
            b1 = point_px(landmarks_b, i1, wb, hb)
            len_a = float(np.linalg.norm(np.array(a1) - np.array(a0)))
            len_b = float(np.linalg.norm(np.array(b1) - np.array(b0)))
            item = {
                "region": region,
                "landmark_indices": [int(i0), int(i1)],
                "source": {"p": a0, "q": a1},
                "destination": {"p": b0, "q": b1},
                "length_image_a": len_a,
                "length_image_b": len_b,
            }
            if len_a < min_length or len_b < min_length:
                item["rejection_reason"] = "segment shorter than --min-line-length in at least one image"
                rejected.append(item)
            else:
                pairs.append(item)
    return pairs, rejected

def draw_image(image_rgb, pairs, side, title):
    canvas = cv2.cvtColor(image_rgb.copy(), cv2.COLOR_RGB2BGR)
    h, w = canvas.shape[:2]
    for idx, pair in enumerate(pairs):
        points = pair["source"] if side == "a" else pair["destination"]
        p = tuple(np.round(points["p"]).astype(int))
        q = tuple(np.round(points["q"]).astype(int))
        color = REGION_COLORS[pair["region"]]
        cv2.line(canvas, p, q, color, 2, cv2.LINE_AA)
        cv2.circle(canvas, p, 4, (255, 255, 255), -1, cv2.LINE_AA)
        cv2.circle(canvas, q, 4, (255, 255, 255), -1, cv2.LINE_AA)
        cv2.putText(canvas, str(idx), (p[0] + 3, p[1] - 3),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.42, color, 1, cv2.LINE_AA)
    cv2.putText(canvas, title, (14, 28), cv2.FONT_HERSHEY_SIMPLEX,
                0.8, (0, 0, 0), 3, cv2.LINE_AA)
    cv2.putText(canvas, title, (14, 28), cv2.FONT_HERSHEY_SIMPLEX,
                0.8, (255, 255, 255), 1, cv2.LINE_AA)
    return canvas

def resize_height(image, target_height):
    h, w = image.shape[:2]
    scale = target_height / h
    width = max(1, int(round(w * scale)))
    return cv2.resize(image, (width, target_height),
                      interpolation=cv2.INTER_AREA if scale < 1 else cv2.INTER_LINEAR)

def main():
    parser = argparse.ArgumentParser(
        description="Generate editable semantic facial feature-line pairs from two single-face images."
    )
    parser.add_argument("image_a")
    parser.add_argument("image_b")
    parser.add_argument("--model", type=Path, default=DEFAULT_MODEL)
    parser.add_argument("--regions", default="all",
        help="Comma-separated regions: head,jaw,brows,eyes,nose,mouth,crease; aliases: jawline,eyebrows; or all.")
    parser.add_argument("--density", choices=["sparse", "medium", "dense"], default="sparse")
    parser.add_argument("--min-line-length", type=float, default=4.0,
        help="Reject a line if it is shorter than this many pixels in either original image.")
    parser.add_argument("--min-detection-confidence", type=float, default=0.5)
    parser.add_argument("--output-dir", type=Path, default=Path("outputs"))
    args = parser.parse_args()

    if not args.model.exists():
        raise FileNotFoundError(f"Model not found: {args.model}. Run python src\\download_model.py")
    if args.min_line_length < 0:
        raise ValueError("--min-line-length cannot be negative.")

    regions = parse_regions(args.regions)
    image_a = load_image(args.image_a)
    image_b = load_image(args.image_b)
    ha, wa = image_a.shape[:2]
    hb, wb = image_b.shape[:2]

    landmarks_a = detect_one_face(image_a, args.model, args.min_detection_confidence)
    landmarks_b = detect_one_face(image_b, args.model, args.min_detection_confidence)

    pairs, rejected = build_pairs(
        landmarks_a, (wa, ha), landmarks_b, (wb, hb),
        regions, args.density, args.min_line_length
    )
    preview_a = draw_image(image_a, pairs, "a", f"Image A | {len(pairs)} accepted lines")
    preview_b = draw_image(image_b, pairs, "b", f"Image B | {len(pairs)} accepted lines")
    target_h = max(preview_a.shape[0], preview_b.shape[0])
    preview_a = resize_height(preview_a, target_h)
    preview_b = resize_height(preview_b, target_h)
    gap = np.full((target_h, 24, 3), 245, dtype=np.uint8)
    combined = np.concatenate([preview_a, gap, preview_b], axis=1)

    args.output_dir.mkdir(parents=True, exist_ok=True)
    cv2.imwrite(str(args.output_dir / "feature_lines_preview.png"), combined)

    payload = {
        "schema_version": 1,
        "generator": "MediaPipe Face Landmarker + manually curated landmark chains",
        "face_count_per_image": 1,
        "image_a": {"path": str(Path(args.image_a).resolve()), "width": wa, "height": ha},
        "image_b": {"path": str(Path(args.image_b).resolve()), "width": wb, "height": hb},
        "configuration": {
            "regions": regions,
            "density": args.density,
            "min_line_length_px": args.min_line_length,
        },
        "summary": {
            "candidate_count_before_length_filter": len(pairs) + len(rejected),
            "accepted_count": len(pairs),
            "rejected_count": len(rejected),
            "accepted_by_region": {
                region: sum(1 for p in pairs if p["region"] == region)
                for region in regions
            },
        },
        "feature_line_pairs": pairs,
        "rejected_candidates": rejected,
        "coordinate_convention": "Original-image pixel coordinates; p and q correspond by MediaPipe semantic landmark index.",
        "topology": {
            region: {
                "chains": CHAINS_BY_DENSITY[args.density].get(region, []),
                "connections": [list(edge) for edge in chain_edges(CHAINS_BY_DENSITY[args.density].get(region, []))],
            }
            for region in regions
        },
        "note": "Feature-line pairs are generated from the explicitly selected landmark chains. The same landmark IDs define correspondences across both images. The two images may have different dimensions.",
    }
    out_json = args.output_dir / "feature_line_pairs.json"
    out_json.write_text(json.dumps(payload, indent=2), encoding="utf-8")
    print(f"Image A: {wa}x{ha}; Image B: {wb}x{hb}")
    print(f"Selected regions: {', '.join(regions)}")
    print(f"Accepted: {len(pairs)} | Rejected: {len(rejected)}")
    print(f"Preview: {args.output_dir / 'feature_lines_preview.png'}")
    print(f"JSON: {out_json}")

if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        sys.exit(1)
