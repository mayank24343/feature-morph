"""Run the configuration sweep over all image pairs. Output: one JSON line per (pair, config)."""
import os
os.environ.setdefault("OMP_NUM_THREADS", "1"); os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")
import sys, json, time, itertools
from multiprocessing import Pool
import numpy as np, cv2
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import morphlib as M

DATA = sys.argv[1]; OUT = sys.argv[2]; T = float(sys.argv[3]) if len(sys.argv) > 3 else 0.5
WHICH = sys.argv[4] if len(sys.argv) > 4 else "main"

def configs():
    C = [dict(exp="E0_crossdissolve", density="none", rule="none", prm={})]
    for d in ["sparse", "medium", "dense"]:
        for a, b in itertools.product([0.001, 1, 5, 20], [0.5, 1, 2]):
            C.append(dict(exp="E1_bn_ab", density=d, rule="bn", prm=dict(a=a, b=b, p=0.5)))
        for (a, b), p in itertools.product([(0.001, 2), (5, 1)], [0, 1]):
            C.append(dict(exp="E2_bn_p", density=d, rule="bn", prm=dict(a=a, b=b, p=p)))
        for s in [10, 25, 50]:
            C.append(dict(exp="E3_rule", density=d, rule="gauss", prm=dict(s=s, p=0.5)))
            C.append(dict(exp="E3_rule", density=d, rule="exp", prm=dict(s=s, p=0.5)))
        for a in [0.05, 0.25]:
            C.append(dict(exp="E3_rule", density=d, rule="bn_norm", prm=dict(a=a, b=2, p=0.5)))
    for n in [8, 12, 16, 24, 32]:
        C.append(dict(exp="E4_nlines", density=f"dense_sub{n}", rule="bn", prm=dict(a=0.001, b=2, p=0.5)))
    return C

def tprofile_configs():
    return [dict(exp="T_profile", density="none", rule="none", prm={}),
            dict(exp="T_profile", density="dense", rule="bn", prm=dict(a=0.001, b=2, p=0.5)),
            dict(exp="T_profile", density="dense", rule="bn", prm=dict(a=5, b=2, p=0.5)),
            dict(exp="T_profile", density="dense", rule="exp", prm=dict(s=25, p=0.5))]

def get_lines(lmA, lmB, density, pair_idx):
    if density == "none":
        return np.zeros((0, 4)), np.zeros((0, 4))
    if density.startswith("dense_sub"):
        n = int(density[9:]); LA, LB, _ = M.build_lines(lmA, lmB, "dense")
        idx = np.sort(np.random.default_rng(1000 + pair_idx).choice(len(LA), min(n, len(LA)), replace=False))
        return LA[idx], LB[idx]
    LA, LB, _ = M.build_lines(lmA, lmB, density)
    return LA, LB

def work(job):
    i, (a, b) = job
    lm = np.load(os.path.join(DATA, "landmarks.npz"))
    A = cv2.imread(os.path.join(DATA, "faces", a)); B = cv2.imread(os.path.join(DATA, "faces", b))
    held = sorted(set(range(478)) - M.dense_landmark_ids())
    rows = []
    for c in (configs() if WHICH == "main" else tprofile_configs()):
        LA, LB = get_lines(lm[a], lm[b], c["density"], i)
        rule = c["rule"] if c["rule"] != "none" else "bn"
        ts = [T] if WHICH == "main" else [0.25, 0.5, 0.75]
        for t in ts:
            r = M.evaluate(A, B, lm[a], lm[b], LA, LB, rule, c["prm"] or dict(a=1, b=1, p=0), t=t, heldout=held)
            rows.append({"pair": i, "img_a": a, "img_b": b, "t": t, **{k: v for k, v in c.items() if k != "prm"},
                         **{f"prm_{k}": v for k, v in c["prm"].items()}, **r})
    return rows

if __name__ == "__main__":
    pairs = json.load(open(os.path.join(DATA, "pairs.json")))["pairs"]
    done = set()
    if os.path.exists(OUT):
        done = {json.loads(l)["pair"] for l in open(OUT)}
    jobs = [(i, p) for i, p in enumerate(pairs) if i not in done]
    print(f"{len(configs()) if WHICH=='main' else len(tprofile_configs())} configs, {len(jobs)} pairs to run", flush=True)
    t0 = time.time()
    with Pool(2) as pool, open(OUT, "a") as f:
        for k, rows in enumerate(pool.imap_unordered(work, jobs)):
            for r in rows: f.write(json.dumps(r) + "\n")
            f.flush()
            print(f"pair {rows[0]['pair']} done ({k+1}/{len(jobs)}) {time.time()-t0:.0f}s", flush=True)
