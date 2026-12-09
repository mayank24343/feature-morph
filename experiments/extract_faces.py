"""Extract single synthetic faces from Microsoft FaceSynthetics / DigiFace1M sample grids.

Sliding-window MediaPipe landmark scan -> dedupe -> square crop -> 400x400.
Keeps only crops in which exactly one roughly frontal face is re-detected.
"""
import glob, json, sys
from pathlib import Path
import cv2, numpy as np
import mediapipe as mp

MODEL = sys.argv[1]
RAW = Path(sys.argv[2]); OUT = Path(sys.argv[3]); OUT.mkdir(parents=True, exist_ok=True)
SIZE = 400

def make_detector(n):
    o = mp.tasks.vision.FaceLandmarkerOptions(
        base_options=mp.tasks.BaseOptions(model_asset_path=MODEL),
        running_mode=mp.tasks.vision.RunningMode.IMAGE, num_faces=n,
        min_face_detection_confidence=0.5, min_face_presence_confidence=0.5)
    return mp.tasks.vision.FaceLandmarker.create_from_options(o)

det_many = make_detector(6)
det_one = make_detector(2)

def landmarks(det, rgb):
    r = det.detect(mp.Image(image_format=mp.ImageFormat.SRGB, data=np.ascontiguousarray(rgb)))
    h, w = rgb.shape[:2]
    return [np.array([[l.x * w, l.y * h] for l in f]) for f in r.face_landmarks]

def iou(a, b):
    x0, y0 = max(a[0], b[0]), max(a[1], b[1]); x1, y1 = min(a[2], b[2]), min(a[3], b[3])
    i = max(0, x1 - x0) * max(0, y1 - y0)
    return i / ((a[2]-a[0])*(a[3]-a[1]) + (b[2]-b[0])*(b[3]-b[1]) - i)

def frontal(lm):
    # yaw proxy: nose tip (1) horizontally centred between outer eye corners (33, 263)
    l, r, n = lm[33], lm[263], lm[1]
    iod = np.linalg.norm(r - l)
    off = abs((n[0] - (l[0] + r[0]) / 2)) / iod
    roll = abs(np.degrees(np.arctan2(r[1]-l[1], r[0]-l[0])))
    return off < 0.18 and roll < 15, iod

kept = []
for f in sorted(RAW.glob("*")):
    bgr = cv2.imread(str(f)); rgb = cv2.cvtColor(bgr, cv2.COLOR_BGR2RGB)
    H, W = rgb.shape[:2]
    boxes = []
    for win in [150, 220, 320, 460, 700, 1000]:
        if win > max(H, W) * 1.05: continue
        st = win // 2
        for y in range(0, max(1, H - win // 2), st):
            for x in range(0, max(1, W - win // 2), st):
                crop = rgb[y:y+win, x:x+win]
                if min(crop.shape[:2]) < win * 0.6: continue
                scale = 384 / max(crop.shape[:2])
                cs = cv2.resize(crop, None, fx=scale, fy=scale)
                for lm in landmarks(det_many, cs):
                    lm = lm / scale + [x, y]
                    b = [*lm.min(0), *lm.max(0)]
                    # whole face must be well inside the window
                    m = 0.08 * win
                    if b[0] < x+m or b[1] < y+m or b[2] > x+crop.shape[1]-m or b[3] > y+crop.shape[0]-m:
                        continue
                    boxes.append(b)
    uniq = []
    for b in sorted(boxes, key=lambda b: -(b[2]-b[0])):
        if all(iou(b, u) < 0.3 for u in uniq): uniq.append(b)
    n_ok = 0
    for k, b in enumerate(uniq):
        cx, cy = (b[0]+b[2])/2, (b[1]+b[3])/2
        side = 1.9 * max(b[2]-b[0], b[3]-b[1])
        x0, y0 = int(round(cx - side/2)), int(round(cy - side/2 - 0.05*side)); s = int(round(side))
        pad = cv2.copyMakeBorder(bgr, s, s, s, s, cv2.BORDER_REPLICATE)
        c = pad[y0+s:y0+2*s, x0+s:x0+2*s]
        if min(c.shape[:2]) < 60: continue
        c = cv2.resize(c, (SIZE, SIZE), interpolation=cv2.INTER_CUBIC if c.shape[0] < SIZE else cv2.INTER_AREA)
        lms = landmarks(det_one, cv2.cvtColor(c, cv2.COLOR_BGR2RGB))
        if len(lms) != 1: continue
        ok, iod = frontal(lms[0])
        if not ok: continue
        name = f"{f.stem}_{k:02d}.png"
        cv2.imwrite(str(OUT / name), c)
        kept.append({"file": name, "source_grid": f.name, "src_px": round(side), "iod_px_400": float(iod)})
        n_ok += 1
    print(f"{f.name}: {len(uniq)} faces found, {n_ok} kept", flush=True)

json.dump(kept, open(OUT / "faces.json", "w"), indent=1)
print("total kept", len(kept))
