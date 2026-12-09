"""Build dashboard datasets (JSON {rows, meta}) from the sweep outputs."""
import json, sys, pandas as pd, numpy as np
R = "/home/claude/results"
src = open(__file__).read()
s = pd.read_csv(f"{R}/analysis/config_summary.csv", index_col=0)
d = pd.DataFrame([json.loads(l) for l in open(f"{R}/sweep_t05.jsonl")])
for c in ["prm_a", "prm_b", "prm_p", "prm_s"]: d[c] = d.get(c)
def label(r):
    if r.rule == "none": return "cross-dissolve (no lines)"
    if r.rule in ("bn", "bn_norm"): return f"{r.density} | {r.rule} a={r.prm_a:g} b={r.prm_b:g} p={r.prm_p:g}"
    return f"{r.density} | {r.rule} s={r.prm_s:g} p={r.prm_p:g}"
d["config"] = d.apply(label, axis=1)
ci = d.groupby("config").G_lmk_pct_iod.sem() * 1.96
s["G_lmk_ci95"] = ci
s["rule_label"] = s.rule.map({"bn": "Beier–Neely", "bn_norm": "BN, length-normalised distance", "gauss": "Gaussian", "exp": "Exponential", "none": "none"})
s["ghost_vs_default_pct"] = (s.G_score / s.loc["dense | bn a=0.001 b=2 p=0.5", "G_score"] - 1) * 100
s["distortion_vs_default_pct"] = s.D_score - 100
cols = ["exp", "density", "rule", "rule_label", "prm_a", "prm_b", "prm_p", "prm_s", "n_lines", "n_pairs",
        "D_score", "G_score", "G_img_score", "Q_vs_default", "ghost_vs_default_pct", "distortion_vs_default_pct",
        "D_fold_pct", "D_conf_mean", "D_area_dev", "D_bend", "D_oob_pct", "G_lmk_pct_iod", "G_lmk_ci95", "G_edge_pct", "G_dssim"]
import re
mk = lambda c: re.sub(r"_+", "_", re.sub(r"[^A-Za-z0-9.]", "_", c)).strip("_")
rows = s[cols].reset_index().rename(columns={"index": "config"})
rows.insert(0, "key", rows.config.map(mk))
rows = rows.replace({np.nan: None}).round(4).to_dict("records")
meta = [{"label": "make_dash_data.py", "value": src, "type": "code", "lang": "python"},
        {"label": "Input", "value": "config_summary.csv (analyze.py) + sweep_t05.jsonl (run_sweep.py, 100 pairs × 78 configs, t=0.5)"}]
json.dump({"rows": rows, "meta": meta}, open(f"{R}/dash/configs.json", "w"))
t = [json.loads(l) for l in open(f"{R}/tprofile.jsonl")]
for r in t:
    r["config"] = {"none": "cross-dissolve (no lines)"}.get(r["rule"], None) or \
        (f"dense | bn a={r['prm_a']:g} b={r['prm_b']:g} p=0.5" if r["rule"] == "bn" else f"dense | exp s={r['prm_s']:g} p=0.5")
tp = pd.DataFrame(t).groupby(["config", "t"])[["G_lmk_pct_iod", "D_bend", "D_fold_pct"]].mean().reset_index().round(4)
tp.insert(0, "key", tp.config.map(mk) + "_t" + tp.t.astype(str))
json.dump({"rows": tp.to_dict("records"), "meta": meta[:1] + [{"label": "Input", "value": "tprofile.jsonl (run_sweep.py tprofile, 100 pairs, t in 0.25/0.5/0.75)"}]},
          open(f"{R}/dash/tprofile.json", "w"))
print(len(rows), len(tp))
