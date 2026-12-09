"""Filter faces, cache MediaPipe landmarks, and draw 100 random image pairs (seed 0)."""
import json, sys, random
from pathlib import Path
import cv2, numpy as np, mediapipe as mp
FACES = Path(sys.argv[1]); MODEL = sys.argv[2]; OUT = Path(sys.argv[3])
EXCLUDE = {6,36,63,79,81,89,92,94,95,96,98,100,102,103,104,105,106}  # seg maps, masks, <90px sources, blurry
meta = json.load(open(FACES / "faces.json"))
o = mp.tasks.vision.FaceLandmarkerOptions(base_options=mp.tasks.BaseOptions(model_asset_path=MODEL),
    running_mode=mp.tasks.vision.RunningMode.IMAGE, num_faces=2)
det = mp.tasks.vision.FaceLandmarker.create_from_options(o)
lms = {}
for i, m in enumerate(meta):
    if i in EXCLUDE: continue
    rgb = cv2.cvtColor(cv2.imread(str(FACES / m["file"])), cv2.COLOR_BGR2RGB)
    r = det.detect(mp.Image(image_format=mp.ImageFormat.SRGB, data=rgb))
    assert len(r.face_landmarks) == 1
    lms[m["file"]] = np.array([[l.x * 400, l.y * 400] for l in r.face_landmarks[0]], np.float32)
names = sorted(lms)
rng = random.Random(0)
allp = [(a, b) for i, a in enumerate(names) for b in names[i+1:]]
rng.shuffle(allp)
use = {n: 0 for n in names}; pairs = []
for a, b in allp:                      # each face used at most 2 times -> broad coverage
    if use[a] < 2 and use[b] < 2:
        pairs.append((a, b)); use[a] += 1; use[b] += 1
    if len(pairs) == 100: break
OUT.mkdir(exist_ok=True, parents=True)
np.savez(OUT / "landmarks.npz", **lms)
json.dump({"pairs": pairs, "n_faces_pool": len(names), "faces_used": sum(v > 0 for v in use.values())},
          open(OUT / "pairs.json", "w"), indent=1)
print(len(names), "faces;", len(pairs), "pairs;", sum(v>0 for v in use.values()), "faces used")
