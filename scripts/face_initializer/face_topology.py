"""Curated MediaPipe landmark chains selected for feature-based morphing."""
SPARSE_CHAINS = {
    "head": [[234, 103, 10, 332, 454]],
    "jaw": [[454, 288, 400, 176, 58, 234]],
    "brows": [[276, 282, 285], [46, 52, 55]],
    "eyes": [[263, 362], [33, 133]],
    "nose": [[168, 2]],
    "mouth": [[61, 17, 291], [61, 0, 291]],
    "crease": [],
}
MEDIUM_CHAINS = {
    "head": [[234, 103, 10, 332, 454]],
    "jaw": [[454, 288, 400, 176, 58, 234]],
    "brows": [[276, 282, 285], [46, 52, 55]],
    "eyes": [[263, 362], [33, 133]],
    "nose": [[168, 2], [98, 2, 327]],
    "mouth": [[61, 17, 291], [61, 0, 291], [78, 14, 308], [78, 13, 308]],
    "crease": [],
}
DENSE_CHAINS = {
    "head": [[234, 103, 10, 332, 454]],
    "jaw": [[454, 288, 400, 176, 58, 234]],
    "brows": [[276, 282, 285], [46, 52, 55]],
    "eyes": [[263, 362], [33, 133],
             [263, 374, 362], [263, 386, 362],
             [33, 145, 133], [33, 159, 133]],
    "nose": [[168, 2], [168, 1, 2], [98, 2, 327], [278, 4, 48]],
    "mouth": [[61, 17, 291], [61, 0, 291], [78, 14, 308], [78, 13, 308]],
    "crease": [[165, 57], [391, 287]],
}
CHAINS_BY_DENSITY = {"sparse": SPARSE_CHAINS, "medium": MEDIUM_CHAINS, "dense": DENSE_CHAINS}
REGION_ORDER = ["head", "jaw", "brows", "eyes", "nose", "mouth", "crease"]
REGION_ALIASES = {"jawline": "jaw", "eyebrows": "brows"}
GROUP_ALIASES = {"all": REGION_ORDER, "face": REGION_ORDER}

def chain_edges(chains):
    return [(int(a), int(b)) for chain in chains for a, b in zip(chain[:-1], chain[1:])]

def parse_regions(raw):
    requested = [part.strip().lower() for part in raw.split(",") if part.strip()]
    if not requested:
        raise ValueError("Select at least one facial region.")
    expanded = []
    for name in requested:
        expanded.extend(GROUP_ALIASES[name] if name in GROUP_ALIASES else [REGION_ALIASES.get(name, name)])
    unknown = sorted(set(expanded) - set(REGION_ORDER))
    if unknown:
        valid = sorted(set(REGION_ORDER) | set(REGION_ALIASES) | set(GROUP_ALIASES))
        raise ValueError(f"Unknown region(s): {', '.join(unknown)}. Valid: {', '.join(valid)}")
    return list(dict.fromkeys(expanded))
