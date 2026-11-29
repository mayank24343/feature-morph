# Feature Morphing — Milestone 6: Morph sequence export

This milestone extends the two-image morph with deterministic frame-sequence export.

## What is new

- Loads image A and image B (both must currently have identical dimensions).
- Interpolates corresponding feature lines on the CPU.
- In one fragment-shader pass, inverse-warps image A and image B toward the same intermediate feature geometry.
- Cross-dissolves the two warped samples using `mix(colorA, colorB, t)`.
- Displays the intermediate feature lines as an optional overlay.
- Exports evenly spaced PNG frames from t=0 through t=1.
- Includes optional FFmpeg scripts to assemble MP4 and GIF outputs.

## Build and run

From the project root in WSL:

```bash
cmake --preset default
cmake --build --preset default -j$(nproc)
./build/feature_morphing
```

Pass your own same-sized image pair as positional arguments:

```bash
./build/feature_morphing path/to/image_a.png path/to/image_b.png
```

The default demo pair is `assets/images/sample.ppm` and `assets/images/sample_b.ppm`.

## Controls

- `LEFT` / `RIGHT`: move morph time `t` backward / forward.
- `R`: reset to `t = 0.5`.
- `L`: toggle the intermediate feature-line overlay.
- `E`: export 31 PNG frames to `exports/morph_frames/` (without the overlay).
- `ESC`: exit.

## Coordinate and mapping convention

`FeatureLinePair::source` is the line in image A and `destination` is the corresponding line in image B. For each frame, the CPU interpolates a reference line between them:

```text
L(t) = (1 - t) * L_A + t * L_B
```

For each output pixel `X` in this intermediate geometry, the fragment shader performs two inverse mappings:

```text
X_A = map(intermediate line -> image A line, X)
X_B = map(intermediate line -> image B line, X)
```

It samples both endpoint images at those coordinates and computes:

```text
C(t) = (1 - t) * sample(A, X_A) + t * sample(B, X_B)
```

At `t = 0`, the intermediate lines equal image A's lines, so image A is sampled with an identity warp and the output is image A. At `t = 1`, image B is sampled with an identity warp and the output is image B.

## Current limitations

- Images must have identical width and height. A later image-preparation stage can add resize/crop policies.
- Feature correspondences are hard-coded demonstration data. The interactive editor is a later extension.
- The shader currently supports up to 64 line pairs, matching the previous milestone.
- This milestone renders an interactive frame; frame export (PNG sequence, GIF, MP4) is a later stage.


## Exporting a video or GIF

Press `E` while the application is running. The application renders 31 frames, including both endpoints, and writes PNG files at the current framebuffer resolution.

Install FFmpeg for optional video encoding:

```bash
sudo apt update && sudo apt install -y ffmpeg
```

Create an MP4 at 30 fps:

```bash
./scripts/make_video.sh exports/morph_frames exports/morph.mp4 30
```

Or create a GIF at 15 fps:

```bash
./scripts/make_gif.sh exports/morph_frames exports/morph.gif 15
```

PNG is the primary output; FFmpeg is only used for optional encoding. Frames are saved at framebuffer dimensions and include letterbox bars if the window and image aspect ratios differ.


## Milestone 7A — ImGui editor foundation

This milestone adds Dear ImGui using its GLFW and OpenGL3 backends. The editor shows the two loaded input images side-by-side, provides a morph-time slider, toggles the feature-line overlay, and exposes the existing 31-frame export. Drawing/editing feature correspondences is intentionally deferred to Milestone 7B.

### Build

```bash
cmake --preset default
cmake --build --preset default -j$(nproc)
./build/feature_morphing
```

Dear ImGui is fetched by CMake at configure time. An internet connection is required the first time.


## Milestone 7B — three-panel feature editor

The editor now shows Image A, Image B, and the live morph simultaneously. The live morph is rendered at the input images' native resolution into an OpenGL framebuffer color texture, then displayed as an ImGui image. This avoids drawing the morph behind the editor UI and keeps the warp renderer independent from ImGui.

### Drawing feature-line pairs

- Click and drag on Image A to add a source line. A corresponding line with the same initial coordinates is created in Image B.
- Click and drag on Image B to replace the destination line of the most recently added pair.
- Source lines are cyan; destination lines are orange; endpoints are yellow.
- Coordinates are converted from the displayed image rectangle into image-space pixels, with the image's top-left as the origin.

This milestone intentionally supports adding pairs and adjusting the latest destination line only. Selecting arbitrary pairs, moving endpoints independently, and deletion are Milestone 7C.

### Build

```bash
cmake --preset default
cmake --build --preset default -j$(nproc)
./build/feature_morphing
```

The project uses CMake FetchContent for GLFW, GLM, GLAD, Dear ImGui, and stb. A first-time configure therefore needs network access unless those dependencies are already cached.

## Milestone 7C — feature-pair selection and editing

Milestone 7C extends the three-panel editor with direct correspondence editing:

- Click a feature line in either source image to select its pair. The corresponding line in the other image is highlighted as well.
- Drag either endpoint handle to move that endpoint independently on the image where it is displayed.
- Click and drag empty space on either image to add a new pair. The opposite-side line is initialized with the same coordinates and can then be adjusted independently.
- Delete the selected pair with the **Delete selected pair** button or the keyboard Delete key.
- The live morph updates from the edited pair data on the next render.

### Interaction details

Endpoint hit-testing takes priority over line-segment hit-testing. If the pointer is within 12 screen pixels of an endpoint, that endpoint becomes draggable. Otherwise, clicking within 8 screen pixels of a line selects the pair without moving it. Clicking empty image space begins a new line. Selection is shared across Image A and Image B, because both lines belong to one correspondence pair.

### Build

```bash
cmake --preset default
cmake --build --preset default -j$(nproc)
./build/feature_morphing
```


## Milestone 7D — live morph preview controls

Milestone 7D builds on the verified 7C correspondence editor. The third panel remains a live, off-screen-rendered morph preview and now has dedicated playback controls:

- **Play / Pause** animates the morph parameter from its current value to `t = 1`. Reaching the end pauses playback. Press Play at the end to restart from `t = 0`.
- **Reset** returns to `t = 0` and pauses playback.
- **Speed** controls playback rate from 0.1x to 2.0x.
- The existing **Morph time** slider remains available for direct scrubbing and pauses are not required to scrub.
- **Show intermediate feature lines** overlays the interpolated feature geometry on the live morph preview.
- Export pauses playback before exporting the 31 frames and uses the current edited feature correspondences.

Playback is time-step based (`deltaTime * playbackSpeed`), so its speed is independent of frame rate. The source and destination images, feature-pair editing, and export pipeline are otherwise unchanged.

### Build and run

```bash
cmake --preset default
cmake --build --preset default -j$(nproc)
./build/feature_morphing
```


## Milestone 7E — editor-driven sequence export

Milestone 7E connects the live editor state to the frame export pipeline. Export now reads the same native-resolution off-screen framebuffer used by the live preview, rather than rendering at the desktop window resolution. This produces clean frames without editor UI, window scaling, or letterbox bars.

### Export controls

- Set the frame count in the editor (2–240; default 31). Frames are sampled uniformly from `t = 0` through `t = 1`, inclusive.
- Optionally enable **Include lines in export** to burn the interpolated feature-line overlay into every PNG. This is independent of the preview-only overlay toggle.
- Click **Export PNG sequence**. Playback pauses during export, the current edited feature correspondences are used for every frame, and the previous preview time is restored afterward.
- Existing `frame_*.png` files in the output folder are cleared before export, preventing stale frames from a previous longer sequence from being included accidentally.
- PNGs are written at the input image dimensions to `exports/morph_frames/`.

### Assemble MP4 or GIF

From the project root after exporting:

```bash
./scripts/make_video.sh exports/morph_frames exports/morph.mp4 30
./scripts/make_gif.sh exports/morph_frames exports/morph.gif 15
```

The scripts use FFmpeg. Install it in WSL if needed:

```bash
sudo apt update && sudo apt install -y ffmpeg
```

### Export validation

1. Add, move, and delete feature pairs, then export.
2. Confirm the output dimensions match Image A and Image B, not the desktop window.
3. Check that the first frame matches Image A and the final frame matches Image B.
4. Export with a smaller frame count after a larger export and verify there are no leftover higher-numbered PNGs.
5. Toggle **Include lines in export** and compare the resulting PNGs.
6. Assemble the PNG sequence into MP4/GIF with the scripts above.


## Milestone 8 — Checkpoint 1: facial correspondence JSON import

This checkpoint adds an importer for `feature_line_pairs.json` generated by the
standalone 8A.2 face-line tool.

### Import

1. Generate `outputs/feature_line_pairs.json` with the Python 8A.2 tool.
2. Start the C++ application.
3. In the editor's top row, enter the JSON path (default:
   `outputs/feature_line_pairs.json`).
4. Click **Import facial lines**.

The importer reads source endpoints from Image A and destination endpoints
from Image B. It validates that at least one non-degenerate pair was found and
that the total does not exceed the current shader limit (64). Parsing is
transactional: failed imports do not erase the current manually edited pairs.

The imported set replaces the current set only after successful parsing.
Morph time is reset to 0.5 and playback pauses.

### Build

Use a fresh build directory when extracting this archive. CMake caches store
absolute source paths and cannot be reused after moving the project directory.

```bash
cmake --preset default
cmake --build --preset default -j$(nproc)
./build/feature_morphing
```

### Scope of this checkpoint

This is the first integration checkpoint, not the complete 8B–8E release.
Images still need identical dimensions in this checkpoint. Image replacement,
swapping, common-canvas handling, the redesigned top control pane, and direct
GIF/MP4 export are subsequent checkpoints. We are keeping these changes staged
so we can verify import correctness before changing coordinate systems and
export behavior.

## Milestone 8B — shared canvas for differently sized images

Image A and Image B may now have different width/height values. The morph canvas
uses `max(widthA, widthB) x max(heightA, heightB)`. Each image is centred on that
canvas at native pixel scale (no stretching or rescaling); the uncovered region
is rendered as a dark background. Feature-line coordinates remain in their
respective image's native top-left-origin pixel coordinates in the editor and
are translated into canvas coordinates only for morphing.

The JSON importer reads only the `feature_line_pairs` array. Entries in
`rejected_candidates` are intentionally ignored even though they contain a
similar endpoint structure.

## Milestone 8C / 8D — Image management and workspace controls

The editor now exposes image paths and image-management actions in the top control area.

- Enter a path for Image A or Image B and press its Load button.
- Image loading is transactional: if a path is invalid, the previous texture remains active.
- Replacing either image clears all feature pairs because their coordinates may no longer correspond to the new content. The editor status explains this.
- Swap A / B exchanges the textures and paths, reverses every feature pair (source <-> destination), and complements the morph time (`t` becomes `1-t`).
- The shared canvas and centre-padding offsets are recalculated after every successful replacement or swap.
- The three image panels remain below the top controls.

Paths are entered directly in the UI (relative paths are relative to the application's working directory). A native file-picker dependency is intentionally not introduced in this checkpoint.

## Milestone 8E — Direct media export and automatic facial feature initialization

### Direct GIF / MP4 export

The editor now exposes frame count, FPS, and output format. **Export MP4 / GIF** renders the PNG sequence at the shared morph-canvas resolution, then invokes FFmpeg:

- MP4: H.264, `yuv420p`, fast-start metadata.
- GIF: requested frame rate, looping playback.
- Outputs: `exports/morph.mp4` or `exports/morph.gif`.
- The existing **Export PNG sequence** action remains available at `exports/morph_frames/`.

Install FFmpeg in WSL and ensure it is on `PATH`:

```bash
sudo apt update
sudo apt install ffmpeg
ffmpeg -version
```

### Automatic facial feature initialization

The **Initialize facial lines** button runs the existing MediaPipe Face Landmarker + curated semantic topology pipeline against the currently loaded Image A and Image B, then imports the accepted pairs into the editor. It supports region groups (`all`, `jawline`, `eyes`, `eyebrows`, `nose`, `mouth`) and density (`Sparse`, `Medium`, `Dense`). Exactly one face is required in each image. Inspect and edit the generated lines before trusting the morph.

The model file is expected at:

```text
models/face_landmarker.task
```

Download it once with the Windows Python environment that already has MediaPipe installed, or copy it from the earlier 8A prototype:

```powershell
python scripts/face_initializer/download_model.py
```

Install the dependencies in that same environment if needed:

```powershell
python -m pip install -r scripts/face_initializer/requirements.txt
```

The C++ application runs in WSL. To reuse the existing **Windows** Python environment (no PyTorch or duplicate MediaPipe install in WSL), set `FACE_PYTHON` before launching the app. Find the interpreter path in PowerShell using `where.exe python`, then convert/use its mounted path in WSL, for example:

```bash
export FACE_PYTHON="/mnt/c/Users/YOUR_WINDOWS_USER/AppData/Local/Programs/Python/Python313/python.exe"
./build/feature_morphing
```

The helper script converts the image, model, script, and output paths to Windows-compatible paths when `FACE_PYTHON` ends in `.exe`. If `FACE_PYTHON` is unset, it uses `python3` from WSL instead (which must then have the listed MediaPipe dependencies installed).

The initializer writes:

- `outputs/feature_line_pairs.json`
- `outputs/feature_lines_preview.png`

The application imports only `feature_line_pairs`, never `rejected_candidates`. Replacing either image clears the current feature pairs; run initialization again after replacing an image. Swapping images preserves and reverses the existing pairs.

### Notes

The inference and media export calls currently run synchronously from the editor action, so the UI may temporarily stop responding while inference/rendering/FFmpeg is running. Errors are surfaced in the editor status line and terminal. This keeps the integration dependency-light; background job/progress UI can be a later refinement.


## Curated facial topology (sparse / medium / dense)

The MediaPipe initializer now uses the manually selected landmark chains in
`scripts/face_initializer/face_topology.py`. The chains are shared by the
interactive inspector and the two-image feature-line generator, so the
visualized connections and generated correspondences stay in sync.

Run the single-image topology inspector from the project root:

```powershell
python scripts/face_initializer/inspect_face_topology.py .\face.jpg --model .\models\face_landmarker.task
```

Run the two-image feature-line initializer (existing wrapper):

```bash
scripts/initialize_face_lines.sh IMAGE_A IMAGE_B OUTPUT_DIR all dense
```

Supported regions: `head`, `jaw`, `brows`, `eyes`, `nose`, `mouth`, `crease`.
Aliases: `jawline` and `eyebrows`; `all` selects every region. The density
argument selects the explicit chain set; it no longer samples a generic
number of lines per region. Generated JSON retains the `feature_line_pairs`
structure consumed by the C++ importer and also records the selected chains
under `topology`.

The inspector requires a GUI-enabled OpenCV package on Windows
(`opencv-python`, not `opencv-python-headless`) for its interactive window.
