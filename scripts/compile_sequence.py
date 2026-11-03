#!/usr/bin/env python3
"""Compile morph frames (frame_0000.png, ...) into GIF and/or MP4."""
import argparse
import sys
from pathlib import Path

import imageio.v2 as imageio


def collect_frames(frames_dir: Path, pattern: str):
    files = sorted(frames_dir.glob(pattern))
    if not files:
        sys.exit(f"No frames matching '{pattern}' in {frames_dir}")
    return files


def write_gif(files, out_path: Path, fps: float, loop: int, pingpong: bool):
    frames = [imageio.imread(f) for f in files]
    if pingpong:
        frames += frames[-2:0:-1]
    # imageio's GIF writer takes per-frame duration in seconds
    imageio.mimsave(out_path, frames, duration=1.0 / fps, loop=loop)
    print(f"Wrote {out_path}")


def write_mp4(files, out_path: Path, fps: float, pingpong: bool):
    frames = [imageio.imread(f) for f in files]
    if pingpong:
        frames += frames[-2:0:-1]
    # TODO: ensure even width/height for yuv420p (crop or pad if needed)
    writer = imageio.get_writer(out_path, fps=fps, codec="libx264",
                                quality=8, macro_block_size=2)
    for fr in frames:
        writer.append_data(fr[..., :3])  # drop alpha
    writer.close()
    print(f"Wrote {out_path}")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--frames-dir", type=Path, default=Path("output/frames"))
    ap.add_argument("--pattern", default="frame_*.png")
    ap.add_argument("--out-dir", type=Path, default=Path("output"))
    ap.add_argument("--name", default="morph")
    ap.add_argument("--fps", type=float, default=24)
    ap.add_argument("--formats", nargs="+", choices=["gif", "mp4"], default=["gif", "mp4"])
    ap.add_argument("--loop", type=int, default=0, help="GIF loop count (0 = forever)")
    ap.add_argument("--pingpong", action="store_true", help="play forward then backward")
    args = ap.parse_args()

    files = collect_frames(args.frames_dir, args.pattern)
    args.out_dir.mkdir(parents=True, exist_ok=True)
    if "gif" in args.formats:
        write_gif(files, args.out_dir / f"{args.name}.gif", args.fps, args.loop, args.pingpong)
    if "mp4" in args.formats:
        write_mp4(files, args.out_dir / f"{args.name}.mp4", args.fps, args.pingpong)


if __name__ == "__main__":
    main()