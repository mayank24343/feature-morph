"""Visual check of the metrics for selected pairs/configs: morph, ghost-edge map, Jacobian (fold) map."""
import sys, json, os
import numpy as np, cv2
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import morphlib as M

DATA, OUT = sys.argv[1], sys.argv[2]
pair_ids = [int(x) for x in sys.argv[3].split(",")]
CFGS = [("none", "bn", dict(a=1, b=1, p=0), "cross-dissolve"),
        ("sparse", "bn", dict(a=0.001, b=2, p=0.5), "sparse, app default"),
        ("dense", "bn", dict(a=0.001, b=2, p=0.5), "dense, app default"),
        ("dense", "bn", dict(a=5, b=2, p=0.5), "dense, a=5 b=2"),
        ("dense", "exp", dict(s=25, p=0.5), "dense, exp s=25"),
        ("dense", "bn", dict(a=20, b=0.5, p=0.5), "dense, a=20 b=0.5")]
lm = np.load(f"{DATA}/landmarks.npz"); pairs = json.load(open(f"{DATA}/pairs.json"))["pairs"]
held = sorted(set(range(478)) - M.dense_landmark_ids())
S = 260
def tag(img, txt):
    img = img.copy(); cv2.rectangle(img, (0, 0), (img.shape[1], 22), (255, 255, 255), -1)
    cv2.putText(img, txt, (4, 16), cv2.FONT_HERSHEY_SIMPLEX, 0.45, (25, 25, 25), 1, cv2.LINE_AA); return img
for pid in pair_ids:
    a, b = pairs[pid]; A = cv2.imread(f"{DATA}/faces/{a}"); B = cv2.imread(f"{DATA}/faces/{b}")
    cols = []
    for dens, rule, prm, name in CFGS:
        LA, LB = (np.zeros((0, 4)),) * 2 if dens == "none" else M.build_lines(lm[a], lm[b], dens)[:2]
        r = M.evaluate(A, B, lm[a], lm[b], LA, LB, rule, prm, heldout=held, keep_images=True)
        mask = r["_mask"]
        ea = cv2.Canny(cv2.GaussianBlur(cv2.cvtColor(r["_wa"], cv2.COLOR_BGR2GRAY), (3, 3), 0), 40, 120) > 0
        eb = cv2.Canny(cv2.GaussianBlur(cv2.cvtColor(r["_wb"], cv2.COLOR_BGR2GRAY), (3, 3), 0), 40, 120) > 0
        k = np.ones((3, 3), np.uint8)
        da, db = cv2.dilate(ea.astype(np.uint8), k) > 0, cv2.dilate(eb.astype(np.uint8), k) > 0
        gh = np.full(A.shape, 245, np.uint8)
        gh[ea & db] = (90, 90, 90); gh[ea & ~db] = (71, 70, 236); gh[eb & ~da] = (224, 125, 37)
        gh[~mask] = (gh[~mask] * 0.35 + 255 * 0.65).astype(np.uint8)
        F = r["_FA"]; fy, fx = np.gradient(F[..., 0]); gy, gx = np.gradient(F[..., 1]); det = fx * gy - fy * gx
        ld = np.clip(np.log(np.maximum(np.abs(det), 1e-3)) / 1.0, -1, 1)
        jm = np.full(A.shape, 255, np.float32)
        jm[..., 0] -= np.clip(-ld, 0, 1)[...] * 0; jm[..., :] = 255
        jm[..., 2] -= np.clip(ld, 0, 1) * 200; jm[..., 1] -= np.abs(ld) * 120; jm[..., 0] -= np.clip(-ld, 0, 1) * 200
        jm[det <= 0] = (0, 0, 0)
        jm = jm.astype(np.uint8)
        txt = f"D={r['D_bend']:.2f} fold={r['D_fold_pct']:.2f}% | G_lmk={r['G_lmk_pct_iod']:.1f}%"
        col = np.vstack([tag(cv2.resize(r["_morph"], (S, S)), name), tag(cv2.resize(gh, (S, S)), "ghost edges A/B"),
                         tag(cv2.resize(jm, (S, S)), "log|detJ| (black=fold)")])
        cv2.putText(col, txt, (4, col.shape[0] - 6), cv2.FONT_HERSHEY_SIMPLEX, 0.38, (25, 25, 25), 1, cv2.LINE_AA)
        cols.append(col); cols.append(np.full((col.shape[0], 6, 3), 255, np.uint8))
    src = np.vstack([tag(cv2.resize(A, (S, S)), "Image A"), tag(cv2.resize(B, (S, S)), "Image B"), np.full((S, S, 3), 255, np.uint8)])
    cv2.imwrite(f"{OUT}/fig4_examples_pair{pid:03d}.png", np.hstack([src, np.full((src.shape[0], 6, 3), 255, np.uint8)] + cols))
    print("wrote pair", pid)
