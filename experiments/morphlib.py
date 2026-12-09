"""NumPy port of shaders/warp/feature_morph.frag + quantitative distortion / ghosting metrics.

Geometry: top-left-origin pixel coordinates, pixel centres at (i+0.5), as in the shader
(X = vTexCoord * size).  Weight rules:
  bn       w = L^p / (a + d)^b                (Beier-Neely; app default a=0.001 b=2 p=0.5)
  gauss    w = L^p * exp(-d^2 / (2 s^2))
  exp      w = L^p * exp(-d / s)
  bn_norm  w = L^p / (a + d/L)^b              (distance measured in line lengths)
d = distance to the finite segment.  Exponential rules are normalised in log space so that
far-away pixels do not underflow to the identity map.
"""
import numpy as np, cv2
from skimage.metrics import structural_similarity
from face_topology import CHAINS_BY_DENSITY, REGION_ORDER, chain_edges

# ----------------------------------------------------------------------------- lines
def build_lines(lmA, lmB, density, min_len=4.0):
    """Exactly mirrors face_feature_lines.build_pairs (regions=all). Returns (n,4) arrays [px,py,qx,qy]."""
    A, B, ids = [], [], []
    topo = CHAINS_BY_DENSITY[density]
    for region in REGION_ORDER:
        for i0, i1 in chain_edges(topo.get(region, [])):
            a = np.r_[lmA[i0], lmA[i1]]; b = np.r_[lmB[i0], lmB[i1]]
            if np.hypot(*(a[2:] - a[:2])) < min_len or np.hypot(*(b[2:] - b[:2])) < min_len:
                continue
            A.append(a); B.append(b); ids.append((i0, i1))
    return np.array(A, np.float64), np.array(B, np.float64), ids

def dense_landmark_ids():
    s = set()
    for d in CHAINS_BY_DENSITY.values():
        for r in d.values():
            for c in r: s.update(c)
    return s

# ----------------------------------------------------------------------------- warp
def _log_weights(u, v, dist, L, rule, prm):
    p = prm.get("p", 0.0)
    if rule == "bn":
        return p * np.log(L) - prm["b"] * np.log(prm["a"] + dist)
    if rule == "bn_norm":
        return p * np.log(L) - prm["b"] * np.log(prm["a"] + dist / L)
    if rule == "gauss":
        return p * np.log(L) - dist ** 2 / (2 * prm["s"] ** 2)
    if rule == "exp":
        return p * np.log(L) - dist / prm["s"]
    raise ValueError(rule)

def warp_points(X, ref, tgt, rule="bn", prm=None):
    """Inverse map: points X (N,2) in intermediate geometry -> endpoint image. ref/tgt (n,4)."""
    prm = prm or dict(a=0.001, b=2.0, p=0.5)
    if len(ref) == 0:
        return X.copy()
    P, Q = ref[:, :2], ref[:, 2:]; P2, Q2 = tgt[:, :2], tgt[:, 2:]
    D = Q - P; D2 = Q2 - P2
    L2 = (D ** 2).sum(1); L = np.sqrt(L2); Lt = np.sqrt((D2 ** 2).sum(1))
    ok = (L2 > 1e-12) & (Lt > 1e-6)
    P, Q, P2, D, D2, L2, L, Lt = P[ok], Q[ok], P2[ok], D[ok], D2[ok], L2[ok], L[ok], Lt[ok]
    perp = np.stack([-D[:, 1], D[:, 0]], 1); perp2 = np.stack([-D2[:, 1], D2[:, 0]], 1)
    R = X[:, None, :] - P[None]                                  # (N,n,2)
    u = (R * D[None]).sum(-1) / L2[None]
    v = (R * perp[None]).sum(-1) / L[None]
    mapped = P2[None] + u[..., None] * D2[None] + (v / Lt[None])[..., None] * perp2[None]
    dist = np.where(u < 0, np.linalg.norm(X[:, None] - P[None], axis=-1),
           np.where(u > 1, np.linalg.norm(X[:, None] - Q[None], axis=-1), np.abs(v)))
    lw = _log_weights(u, v, dist, L[None], rule, prm)
    lw -= lw.max(1, keepdims=True)
    w = np.exp(lw)
    disp = (w[..., None] * (mapped - X[:, None])).sum(1) / w.sum(1, keepdims=True)
    return X + disp

def _warp_fast(X, ref, tgt, rule, prm):
    """Same maths as warp_points, float32 + matmuls (used for full fields)."""
    P, Q = ref[:, :2], ref[:, 2:]; P2, Q2 = tgt[:, :2], tgt[:, 2:]
    D = Q - P; D2 = Q2 - P2
    L2 = (D ** 2).sum(1); L = np.sqrt(L2); Lt = np.sqrt((D2 ** 2).sum(1))
    ok = (L2 > 1e-12) & (Lt > 1e-6)
    P, Q, P2, D, D2, L2, L, Lt = P[ok], Q[ok], P2[ok], D[ok], D2[ok], L2[ok], L[ok], Lt[ok]
    perp = np.stack([-D[:, 1], D[:, 0]], 1); perp2 = np.stack([-D2[:, 1], D2[:, 0]], 1)
    f = np.float32
    Xf = X.astype(f)
    u = (Xf @ D.T.astype(f) - (P * D).sum(1).astype(f)) / L2.astype(f)
    v = (Xf @ perp.T.astype(f) - (P * perp).sum(1).astype(f)) / L.astype(f)
    dP = ((Xf[:, None, :] - P[None].astype(f)) ** 2).sum(-1)
    dQ = ((Xf[:, None, :] - Q[None].astype(f)) ** 2).sum(-1)
    dist = np.where(u < 0, np.sqrt(dP), np.where(u > 1, np.sqrt(dQ), np.abs(v)))
    lw = _log_weights(u, v, dist, L[None].astype(f), rule, prm).astype(f)
    lw -= lw.max(1, keepdims=True)
    w = np.exp(lw); sw = w.sum(1, keepdims=True)
    mapped = (w @ P2.astype(f) + (w * u) @ D2.astype(f) + (w * v / Lt.astype(f)) @ perp2.astype(f)) / sw
    return mapped.astype(np.float64)

def warp_field(H, W, ref, tgt, rule, prm, chunk=40000):
    ys, xs = np.mgrid[0:H, 0:W]
    X = np.stack([xs.ravel() + 0.5, ys.ravel() + 0.5], 1).astype(np.float64)
    if len(ref) == 0:
        return X.reshape(H, W, 2)
    out = np.empty_like(X)
    for i in range(0, len(X), chunk):
        out[i:i + chunk] = _warp_fast(X[i:i + chunk], ref, tgt, rule, prm)
    return out.reshape(H, W, 2)

def srgb_to_lin(x):
    x = x / 255.0
    return np.where(x <= 0.04045, x / 12.92, ((x + 0.055) / 1.055) ** 2.4)

def lin_to_srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= 0.0031308, 12.92 * x, 1.055 * x ** (1 / 2.4) - 0.055) * 255.0

def sample(img_lin, F):
    """Bilinear sample, black outside image (sampleCanvasImage)."""
    mx = (F[..., 0] - 0.5).astype(np.float32); my = (F[..., 1] - 0.5).astype(np.float32)
    out = cv2.remap(img_lin.astype(np.float32), mx, my, cv2.INTER_LINEAR,
                    borderMode=cv2.BORDER_CONSTANT, borderValue=(0, 0, 0))
    H, W = img_lin.shape[:2]
    oob = (F[..., 0] < 0) | (F[..., 1] < 0) | (F[..., 0] >= W) | (F[..., 1] >= H)
    out[oob] = 0
    return out, oob

# ----------------------------------------------------------------------------- metrics
def jacobian_stats(F, mask):
    dFx_dy, dFx_dx = np.gradient(F[..., 0]); dFy_dy, dFy_dx = np.gradient(F[..., 1])
    det = dFx_dx * dFy_dy - dFx_dy * dFy_dx
    # singular values of 2x2 J
    a, b, c, d = dFx_dx, dFx_dy, dFy_dx, dFy_dy
    s1sq_plus = (a*a + b*b + c*c + d*d) / 2
    disc = np.sqrt(np.maximum(s1sq_plus ** 2 - det ** 2, 0))
    s1 = np.sqrt(s1sq_plus + disc); s2 = np.sqrt(np.maximum(s1sq_plus - disc, 0))
    m = mask
    fold = float((det[m] <= 0).mean() * 100)
    conf = np.log(s1[m] / np.maximum(s2[m], 1e-6))
    logdet = np.log(np.maximum(np.abs(det[m]), 1e-6))
    area = np.abs(logdet - np.median(logdet))
    # bending energy: Frobenius norm of second derivatives (px^-1)
    sec = 0
    for comp in (F[..., 0], F[..., 1]):
        gy, gx = np.gradient(comp)
        gyy, gyx = np.gradient(gy); gxy, gxx = np.gradient(gx)
        sec = sec + gxx ** 2 + gyy ** 2 + gxy ** 2 + gyx ** 2
    bend = np.sqrt(sec)[m]
    return dict(fold_pct=fold, conf_mean=float(conf.mean()), conf_p95=float(np.percentile(conf, 95)),
                area_dev=float(area.mean()), bend=float(bend.mean() * 100), bend_p99=float(np.percentile(bend, 99) * 100))

def invert_points(Y, Xinit, ref, tgt, rule, prm, iters=15):
    """Find X with warp(X)=Y by damped Newton with numerical Jacobian (forward-map landmarks)."""
    X = Xinit.copy(); h = 0.5
    for _ in range(iters):
        F0 = warp_points(X, ref, tgt, rule, prm)
        Fx = warp_points(X + [h, 0], ref, tgt, rule, prm); Fy = warp_points(X + [0, h], ref, tgt, rule, prm)
        J = np.stack([(Fx - F0) / h, (Fy - F0) / h], -1)        # (N,2,2) columns = d/dx, d/dy
        r = F0 - Y
        det = J[:, 0, 0] * J[:, 1, 1] - J[:, 0, 1] * J[:, 1, 0]
        good = np.abs(det) > 1e-3
        Jinv = np.zeros_like(J)
        Jinv[good] = np.linalg.inv(J[good])
        step = np.einsum("nij,nj->ni", Jinv, r)
        step = np.where(good[:, None], step, r)                  # fallback: identity step
        n = np.linalg.norm(step, axis=1, keepdims=True)
        X = X - step * np.minimum(1, 20 / np.maximum(n, 1e-9))
    res = np.linalg.norm(warp_points(X, ref, tgt, rule, prm) - Y, axis=1)
    return X, res

def edge_ghost(ga, gb, mask):
    """Fraction of Canny edges in one warped image with no counterpart (1px tolerance) in the other."""
    ea = cv2.Canny(cv2.GaussianBlur(ga, (3, 3), 0), 40, 120) > 0
    eb = cv2.Canny(cv2.GaussianBlur(gb, (3, 3), 0), 40, 120) > 0
    ea &= mask; eb &= mask
    k = np.ones((3, 3), np.uint8)
    da = cv2.dilate(ea.astype(np.uint8), k) > 0; db = cv2.dilate(eb.astype(np.uint8), k) > 0
    tot = ea.sum() + eb.sum()
    if tot == 0: return 0.0
    unmatched = (ea & ~db).sum() + (eb & ~da).sum()
    return float(unmatched / tot * 100)

def face_mask(pts, H, W, grow=1.08):
    c = pts.mean(0); hull = cv2.convexHull(((pts - c) * grow + c).astype(np.float32)).astype(np.int32)
    m = np.zeros((H, W), np.uint8); cv2.fillConvexPoly(m, hull, 1)
    return m > 0

def evaluate(imgA, imgB, lmA, lmB, linesA, linesB, rule, prm, t=0.5, heldout=None, keep_images=False):
    H, W = imgA.shape[:2]
    ref = (1 - t) * linesA + t * linesB
    FA = warp_field(H, W, ref, linesA, rule, prm); FB = warp_field(H, W, ref, linesB, rule, prm)
    la, oa = sample(srgb_to_lin(imgA), FA); lb, ob = sample(srgb_to_lin(imgB), FB)
    lm_mid = (1 - t) * lmA + t * lmB
    mask = face_mask(lm_mid, H, W)
    iod = np.linalg.norm(lm_mid[263] - lm_mid[33])
    out = {"iod_mid": float(iod), "n_lines": int(len(linesA))}
    # distortion: average the two inverse maps
    ja, jb = jacobian_stats(FA, mask), jacobian_stats(FB, mask)
    for k in ja: out["D_" + k] = (ja[k] + jb[k]) / 2
    full = np.ones((H, W), bool)
    out["D_fold_full_pct"] = (jacobian_stats(FA, full)["fold_pct"] + jacobian_stats(FB, full)["fold_pct"]) / 2
    out["D_oob_pct"] = float((oa | ob).mean() * 100)
    # ghosting
    sa = lin_to_srgb(la).astype(np.uint8); sb = lin_to_srgb(lb).astype(np.uint8)
    ga = cv2.cvtColor(sa, cv2.COLOR_BGR2GRAY); gb = cv2.cvtColor(sb, cv2.COLOR_BGR2GRAY)
    out["G_edge_pct"] = edge_ghost(ga, gb, mask)
    _, smap = structural_similarity(ga, gb, full=True, data_range=255)
    out["G_dssim"] = float((1 - smap[mask]).mean())
    if heldout is not None:
        Xa, ra = invert_points(lmA[heldout].astype(np.float64), lm_mid[heldout].astype(np.float64), ref, linesA, rule, prm)
        Xb, rb = invert_points(lmB[heldout].astype(np.float64), lm_mid[heldout].astype(np.float64), ref, linesB, rule, prm)
        good = (ra < 1.0) & (rb < 1.0)
        out["G_lmk_pct_iod"] = float(np.linalg.norm(Xa - Xb, axis=1)[good].mean() / iod * 100)
        out["inv_converged_pct"] = float(good.mean() * 100)
        # accuracy vs. the ideal (linearly interpolated) landmark position
        out["D_lmk_err_pct_iod"] = float(((np.linalg.norm(Xa - lm_mid[heldout], axis=1) +
                                           np.linalg.norm(Xb - lm_mid[heldout], axis=1)) / 2)[good].mean() / iod * 100)
    if keep_images:
        out["_morph"] = lin_to_srgb((1 - t) * la + t * lb).astype(np.uint8)
        out["_wa"], out["_wb"], out["_FA"], out["_mask"] = sa, sb, FA, mask
    return out
