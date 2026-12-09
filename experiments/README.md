# Distortion & ghosting experiments

Quantitative evaluation of the Beier–Neely morph in this project: how the number of feature lines
(sparse / medium / dense topologies, plus random subsets) and the weighting rule
(a, b, p and alternative kernels) affect **distortion** and **ghosting**.

## Metrics (per image pair, at morph time t)

Both warps (intermediate → A, intermediate → B) are evaluated as full inverse-map fields,
exactly as `shaders/warp/feature_morph.frag` computes them. Region = convex hull of the
interpolated 478 MediaPipe landmarks, grown 8 %.

**Ghosting** — do the two warped images put the same feature in the same place?
| Metric | Definition |
|---|---|
| `G_lmk_pct_iod` (primary) | 435 landmarks that are never line endpoints are forward-mapped through each warp (Newton inversion of the inverse map). Mean distance between the A-side and B-side positions, % of inter-ocular distance. |
| `G_edge_pct` | % of Canny edges (in the face region) of warped A with no edge within 1 px in warped B, and vice versa. |
| `G_dssim` | 1 − SSIM(warped A, warped B) inside the face region. |

`G_edge_pct` and `G_dssim` include genuine identity differences between the two faces, so they
only move a few points between configurations; use them for paired comparisons.

**Distortion** — how badly does the warp field itself deform the image? (averaged over both maps)
| Metric | Definition |
|---|---|
| `D_fold_pct` | % of face-region pixels with Jacobian determinant ≤ 0 (fold-over) |
| `D_conf_mean` | mean log(σ₁/σ₂) of the Jacobian (shear / anisotropy) |
| `D_area_dev` | mean \|log det J − median log det J\| (uneven local stretching) |
| `D_bend` | mean Frobenius norm of second derivatives ×100 (kinks, creases) |
| `D_oob_pct`, `D_fold_full_pct`, `D_lmk_err_pct_iod` | out-of-image sampling, whole-frame folds, landmark error vs. ideal mid position |

**Scores**: `D_score` = mean over the four D metrics of (config mean ÷ app-default mean) × 100.
`G_score` = `G_lmk_pct_iod` as % of plain cross-dissolve. `Q_vs_default` = ½·D/D_default + ½·G/G_default
(1.0 = current app).

## Weight rules (d = distance to segment, L = line length)
| rule | weight |
|---|---|
| `bn` | L^p / (a + d)^b — app uses a=0.001, b=2, p=0.5 (hard-coded in `Application.cpp`) |
| `bn_norm` | L^p / (a + d/L)^b |
| `gauss` | L^p · exp(−d² / 2s²) |
| `exp` | L^p · exp(−d / s) |

Exponential kernels are normalised in log space (subtract the max log-weight per pixel) so far
pixels don't underflow. A GLSL port should do the same.

## Files
| File | Purpose |
|---|---|
| `morphlib.py` | NumPy port of the shader warp + all metrics |
| `face_topology.py` | copy of `scripts/face_initializer/face_topology.py` (unchanged) |
| `extract_faces.py` | cuts single faces out of the synthetic sample sheets |
| `make_pairs.py` | filters faces, caches landmarks, draws 100 pairs (seed 0) |
| `run_sweep.py` | the sweep (`main`: 78 configs × 100 pairs at t=0.5; `tprofile`: t = 0.25/0.5/0.75) |
| `analyze.py` | scores, paired Wilcoxon tests, figures |
| `visualize.py` | morph / ghost-edge / fold maps for chosen pairs |
| `parity/harness.cpp` | links `src/morph/MultiLineWarpMath.cpp` to check the port (max diff 6e-5 px) |
| `make_dash_data.py` | builds the dashboard data files |

## Reproduce
```bash
pip install mediapipe opencv-python scikit-image scipy pandas matplotlib
cd experiments
python extract_faces.py ../models/face_landmarker.task data/raw_grids data/faces   # grids already extracted in data/faces
python make_pairs.py data/faces ../models/face_landmarker.task data
python run_sweep.py data results/sweep_t05.jsonl 0.5 main          # ~40 min on 2 cores
python run_sweep.py data results/tprofile.jsonl 0.5 tprofile
python analyze.py results/sweep_t05.jsonl results/analysis
python visualize.py data results/figs 0,17
```
Paths inside `run_sweep.py` expect `DATA/faces/*.png`, `DATA/landmarks.npz`, `DATA/pairs.json`.

## Data
109 synthetic faces (no real people) cropped from the sample sheets in Microsoft's
FaceSynthetics and DigiFace-1M GitHub repos (`docs/img`); 100 pairs, each face used at most twice.
Some crops include grid gutters / neighbouring tiles at the edges. Metrics are restricted to the face
region, so this mainly affects the pictures.
