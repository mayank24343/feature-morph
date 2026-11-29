# Feature-Based Image Morphing

A C++17 / OpenGL 3.3 application for **feature-based image morphing** using the Beier–Neely line-correspondence method. It provides an interactive editor for two input images, paired feature lines, a live intermediate morph, MediaPipe-assisted facial feature initialization, JSON correspondence interchange, and PNG / MP4 / GIF export.

This README describes the Milestone 8H project archive and is intended to support both normal development and handoff to the teammate taking over the experiments stage.

---

## 1. Objective and method

Given two images, **Image A** and **Image B**, the application morphs one into the other by interpolating corresponding feature lines and blending inverse-warped samples from both images.

Each correspondence pair contains:

- a source line in Image A, with endpoints `p` and `q`;
- a destination line in Image B, with corresponding endpoints `p` and `q`.

For morph parameter \(t \in [0,1]\), the intermediate line is

\[
D(t) = (1-t)D_A + tD_B.
\]

For each output pixel, the Beier–Neely method computes its displacement relative to the intermediate lines, maps it back into Image A and Image B, samples both images, and cross-dissolves the samples:

\[
C(t) = (1-t)C_A + tC_B.
\]

At `t = 0`, the output should reproduce Image A; at `t = 1`, it should reproduce Image B. Intermediate values produce the transition.

The project supports manually authored feature-line pairs and automatically initialized facial correspondences. The facial initializer detects MediaPipe Face Landmarks in both images and connects the same curated landmark IDs in each image. The generated lines can then be inspected and edited in the application.

### Current application capabilities

- Interactive three-panel workspace: **Image A / Morph / Image B**.
- Load, replace, and swap input images.
- Different input image dimensions, using a shared canvas with centred padding rather than stretching.
- Create feature-line pairs, select them, drag endpoints, and delete pairs.
- Import and export feature-line correspondence JSON.
- Initialize facial feature lines with MediaPipe using curated `sparse`, `medium`, or `dense` landmark chains.
- Scrub, play, pause, reset, and change morph playback speed.
- Export a PNG sequence, MP4, or GIF.
- Select common output FPS values in the UI: 12, 15, 24, 25, 30, 48, 50, and 60.

The shader currently supports **up to 64 feature-line pairs**. The face initializer may reject very short line segments; its JSON output records accepted pairs and rejected candidates separately. The C++ importer consumes the `feature_line_pairs` array.

---

## 2. Repository layout — what each file contains

All paths below are relative to the project root (`feature-morphing-milestone-7E-editor-export/` in the ZIP).

### Build and project configuration

| File | Purpose |
|---|---|
| `CMakeLists.txt` | Defines the C++17 executable, fetches GLFW, GLM, GLAD, Dear ImGui, and stb_image with CMake FetchContent, links dependencies, enables compiler warnings and CTest, and copies runtime assets/shaders/scripts beside the executable. |
| `CMakePresets.json` | Provides `default` (Debug) and `release` (Release) Ninja configure/build presets. |
| `.gitignore` | Excludes generated build and output files from version control. |
| `MILESTONE_8H_UI_PATCH.md` | Records the final UI changes and the validation status of the 8H patch. |
| `README.md` | Project objective, file guide, setup, build, run, and handoff instructions. |

### C++ headers — `include/`

#### `include/core/`
| File | Purpose |
|---|---|
| `Application.h` | Declares the main application coordinator: window, images, morph renderer, editor state, feature pairs, playback, loading, import/export, and face initialization. |
| `Window.h` | Declares the GLFW window and OpenGL context wrapper. |

#### `include/editor/`
| File | Purpose |
|---|---|
| `EditorUI.h` | Declares the Dear ImGui editor interface and the state passed between the UI and application. |

#### `include/features/`
| File | Purpose |
|---|---|
| `FeatureLine.h` | Represents one directed 2D feature line using two endpoints. |
| `FeatureLinePair.h` | Represents a correspondence between a line in Image A and its matching line in Image B. |
| `FeatureLineSet.h` | Owns and manages the collection of feature-line pairs. |
| `LineInterpolator.h` | Interpolates paired line geometry for a given morph parameter. |
| `FeatureLineJsonImporter.h` | Declares JSON import into the application's feature-line representation. |
| `FeatureLineJsonExporter.h` | Declares JSON export of the current feature-line pairs. |

#### `include/graphics/`
| File | Purpose |
|---|---|
| `Shader.h` | Declares shader loading, compilation, linking, and uniform access. |
| `Texture.h` | Declares image texture loading and OpenGL texture management. |
| `Framebuffer.h` | Declares off-screen framebuffer and colour-texture management for the live morph and export. |
| `FullscreenQuad.h` | Declares the screen-filling quad used by the image/morph shaders. |
| `FeatureLineRenderer.h` | Declares rendering of feature-line overlays on the image panels and morph preview. |

#### `include/morph/`
| File | Purpose |
|---|---|
| `WarpMath.h` | Declares the single-line Beier–Neely coordinate mapping calculations. |
| `BeierNeelyWarper.h` | Declares the single-line CPU warping implementation / reference path. |
| `MultiLineWarpMath.h` | Declares the multi-line Beier–Neely displacement and weighting calculations. |
| `MultiLineBeierNeelyWarper.h` | Declares the multi-line CPU warping implementation / reference path. |
| `FeatureMorphRenderer.h` | Declares the GPU morph renderer that binds the images, interpolated feature lines, and warp shader. |

### C++ implementation — `src/`

The implementation files mirror the header groups above.

| File | Purpose |
|---|---|
| `src/main.cpp` | Program entry point. Uses the supplied image paths or the bundled sample pair, constructs the application, and starts its event loop. |
| `src/core/Application.cpp` | Implements application lifecycle, image loading/swapping, morph rendering, editor event handling, JSON operations, facial initialization invocation, playback, PNG sequence export, and FFmpeg-based media export. |
| `src/core/Window.cpp` | Creates and manages the GLFW window and OpenGL context. |
| `src/editor/EditorUI.cpp` | Implements the complete Dear ImGui workspace, controls, image panels, feature-line editing interactions, and export/initialization controls. |
| `src/features/FeatureLine.cpp` | Implements feature-line geometry and endpoint operations. |
| `src/features/FeatureLineSet.cpp` | Implements storage and manipulation of paired feature lines. |
| `src/features/LineInterpolator.cpp` | Implements interpolation of source/destination feature-line pairs at morph time `t`. |
| `src/features/FeatureLineJsonImporter.cpp` | Parses generated correspondence JSON, validates entries, and imports accepted feature-line pairs. |
| `src/features/FeatureLineJsonExporter.cpp` | Serializes the current feature-line pairs to JSON. |
| `src/graphics/Shader.cpp` | Loads shader source, compiles shader stages, links programs, and reports errors. |
| `src/graphics/Texture.cpp` | Loads image files and uploads them as OpenGL textures. |
| `src/graphics/Framebuffer.cpp` | Creates, binds, and reads the off-screen framebuffer used for the morph preview and frame export. |
| `src/graphics/FullscreenQuad.cpp` | Creates and draws the full-screen textured quad. |
| `src/graphics/FeatureLineRenderer.cpp` | Draws feature-line segments and endpoints over the editor's image/morph panels. |
| `src/morph/WarpMath.cpp` | Implements the single-line Beier–Neely mapping equations. |
| `src/morph/BeierNeelyWarper.cpp` | Applies the single-line CPU warping path. |
| `src/morph/MultiLineWarpMath.cpp` | Implements weighted displacement from multiple feature lines. |
| `src/morph/MultiLineBeierNeelyWarper.cpp` | Applies the multi-line CPU warping path. |
| `src/morph/FeatureMorphRenderer.cpp` | Runs the GPU feature-based morph pass and supplies image/line uniforms to the shader. |

### Shaders — `shaders/`

| File | Purpose |
|---|---|
| `shaders/common/fullscreen.vert` | Vertex shader for the full-screen quad. |
| `shaders/display/display.frag` | Displays a texture in an image panel. |
| `shaders/features/feature_lines.vert` | Vertex shader for feature-line overlay geometry. |
| `shaders/features/feature_lines.frag` | Fragment shader for feature-line overlay geometry. |
| `shaders/warp/single_line_warp.frag` | Fragment shader for the single-line warp path. |
| `shaders/warp/multi_line_warp.frag` | Fragment shader for multi-line Beier–Neely inverse mapping. |
| `shaders/warp/feature_morph.frag` | Performs the two-image warp sampling and cross-dissolve for the morph. |

### Assets and tests

| File | Purpose |
|---|---|
| `assets/images/sample.ppm` | Bundled default Image A. |
| `assets/images/sample_b.ppm` | Bundled default Image B. |
| `tests/test_feature_geometry.cpp` | CPU-side tests for feature-line geometry, sets, interpolation, and warp-math behaviour. |

### Scripts — `scripts/`

| File | Purpose |
|---|---|
| `scripts/initialize_face_lines.sh` | Shell wrapper that invokes the Python face-line generator. Supports `FACE_PYTHON`; converts WSL paths to Windows paths when the configured interpreter is a Windows `.exe`. |
| `scripts/make_video.sh` | Converts numbered PNG frames (`frame_0000.png`, etc.) into an MP4 with FFmpeg. |
| `scripts/make_gif.sh` | Converts numbered PNG frames into a GIF with FFmpeg palette generation. |
| `scripts/face_initializer/face_topology.py` | **Single source of truth** for the curated landmark chains and region/density definitions used by both the inspector and initializer. |
| `scripts/face_initializer/face_feature_lines.py` | Detects one face in each input image, creates corresponding lines from the selected landmark chains, filters short lines, and writes preview and JSON outputs. |
| `scripts/face_initializer/inspect_face_topology.py` | Interactive single-image topology inspector. Displays landmark IDs and curated chains at sparse/medium/dense levels; can save a preview and topology JSON. |
| `scripts/face_initializer/download_model.py` | Downloads the MediaPipe Face Landmarker task model into `models/face_landmarker.task`. |
| `scripts/face_initializer/requirements.txt` | Python dependencies for facial initialization and inspection: MediaPipe, OpenCV, and NumPy. |

### Generated / runtime directories

These are created when needed and are not source files:

- `build/`, `build-release/`: CMake build trees and executable.
- `models/`: contains `face_landmarker.task`; downloaded separately.
- `outputs/`: facial line JSON and preview generated by the initializer.
- `exports/`: PNG frame sequences and encoded MP4/GIF output.

Do not commit large generated model, build, or export files unless the team explicitly wants them versioned.

---

## 3. Dependencies

### C++ application

- C++17 compiler:
  - Linux / WSL: GCC or Clang.
  - Windows: MSVC from Visual Studio 2022 / Build Tools (Desktop development with C++).
- CMake 3.20 or newer.
- Ninja (the supplied presets use the Ninja generator).
- Git (CMake FetchContent downloads dependencies from GitHub on the first configure).
- OpenGL 3.3-capable graphics driver.
- GLFW platform development dependencies (Linux/WSL packages listed below).

The CMake project fetches these C++ libraries automatically:

- GLFW 3.4
- GLM 1.0.1
- GLAD 2.0.8
- Dear ImGui 1.91.8
- stb

A working internet connection is normally required for the first CMake configure. Later builds can reuse the CMake dependency cache.

### Facial feature initialization / topology inspection

- Python 3.10 or 3.11 is recommended.
- Dependencies from `scripts/face_initializer/requirements.txt`.
- `models/face_landmarker.task` (downloaded separately).
- A single reasonably visible face in each of Image A and Image B.
- GUI-enabled OpenCV (`opencv-python`, not `opencv-python-headless`) for the interactive topology inspector.

The application itself is C++; Python is only used by the facial initialization and topology inspection tools.

### Video / GIF export

- FFmpeg available on `PATH`.
- PNG sequence export is performed by the application; FFmpeg is needed for MP4/GIF encoding.

---

## 4. Download and build

Download and extract the project ZIP, then open a terminal in the extracted project root — the directory containing `CMakeLists.txt`.

> **Important:** Use a fresh build directory after extracting or moving the project. CMake caches absolute source paths, so do not reuse a `build/` directory copied from another machine or folder.

The commands below use the supplied `default` preset (Debug). For an optimized build, replace `default` with `release` and use `build-release/feature_morphing` as the executable path.

### A. Linux (Ubuntu / Debian)

Install system packages:

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build git pkg-config \
    libgl1-mesa-dev xorg-dev
```

If the desktop environment does not provide OpenGL drivers, install the appropriate driver for the machine/GPU.

From the project root:

```bash
cmake --preset default
cmake --build --preset default -j"$(nproc)"
./build/feature_morphing
```

Run with your own image pair:

```bash
./build/feature_morphing /absolute/path/to/image_a.png /absolute/path/to/image_b.png
```

The default sample images are used when no paths are provided.

Run the CPU-side tests:

```bash
ctest --test-dir build --output-on-failure
```

### B. WSL 2 (Ubuntu)

Use **WSL 2**, not WSL 1. For the OpenGL window, use a Windows 11 installation with WSLg enabled, or a correctly configured X server. Update WSL from PowerShell if needed:

```powershell
wsl --update
wsl --shutdown
```

Open the Ubuntu/WSL terminal and install the Linux build dependencies:

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build git pkg-config \
    libgl1-mesa-dev xorg-dev
```

Build and run from the WSL project directory:

```bash
cmake --preset default
cmake --build --preset default -j"$(nproc)"
./build/feature_morphing
```

Run tests:

```bash
ctest --test-dir build --output-on-failure
```

#### Reusing Windows Python from WSL for MediaPipe

This project can call a Windows Python interpreter from WSL, so MediaPipe does not need to be installed again inside Ubuntu.

1. In Windows PowerShell, find the interpreter path:

   ```powershell
   python -c "import sys; print(sys.executable)"
   ```

2. Convert the Windows path to a WSL path. For example:

   ```text
   C:\Users\YOUR_USER\AppData\Local\Programs\Python\Python311\python.exe
   /mnt/c/Users/YOUR_USER/AppData/Local/Programs/Python/Python311/python.exe
   ```

3. In WSL, set `FACE_PYTHON` to the actual mounted path:

   ```bash
   export FACE_PYTHON="/mnt/c/Users/YOUR_USER/AppData/Local/Programs/Python/Python311/python.exe"
   ```

4. Verify that this interpreter can import the required packages:

   ```bash
   "$FACE_PYTHON" --version
   "$FACE_PYTHON" -c "import mediapipe, cv2, numpy; print('Face initializer dependencies OK')"
   ```

5. Launch the application from the project root in the same WSL shell:

   ```bash
   ./build/feature_morphing
   ```

To persist the setting, add the `export FACE_PYTHON=...` line to `~/.bashrc`, then run `source ~/.bashrc`.

The face-initialization wrapper detects a `.exe` interpreter path and uses `wslpath` to convert the image, model, script, and output paths before calling Windows Python. Keep the project and model accessible from the WSL filesystem.

### C. Windows 10 / 11 (native build)

Install:

1. Visual Studio 2022 or Visual Studio 2022 Build Tools with **Desktop development with C++** (MSVC).
2. CMake 3.20+.
3. Ninja.
4. Git.
5. A graphics driver supporting OpenGL 3.3.
6. FFmpeg, if MP4/GIF export is required.

Open **Developer PowerShell for Visual Studio 2022** so that `cl.exe` is available. Confirm the tools:

```powershell
cmake --version
ninja --version
git --version
cl
```

Extract the ZIP and change directory to the project root:

```powershell
cd path\to\feature-morphing-milestone-7E-editor-export
cmake --preset default
cmake --build --preset default
.\build\feature_morphing.exe
```

Run with your own images:

```powershell
.\build\feature_morphing.exe "C:\path\to\image_a.png" "C:\path\to\image_b.png"
```

Run tests:

```powershell
ctest --test-dir build --output-on-failure
```

**Windows integration note:** the C++ application builds as a native Windows executable, but the current automatic facial-initialization action invokes the Bash wrapper `scripts/initialize_face_lines.sh` through `bash`. For that action, use WSL as described above (recommended), or ensure a compatible Bash environment and path handling are configured. The documented and previously used workflow is to run the C++ app in WSL and reuse Windows Python through `FACE_PYTHON`. Manual feature editing and the C++ morph pipeline do not require MediaPipe.

---

## 5. Facial feature initialization

### Download the MediaPipe model

Run from the project root using the Python interpreter that will run MediaPipe:

**Windows PowerShell:**

```powershell
python -m pip install -r scripts\face_initializer\requirements.txt
python scripts\face_initializer\download_model.py
```

**Linux / WSL:**

```bash
python3 -m pip install -r scripts/face_initializer/requirements.txt
python3 scripts/face_initializer/download_model.py
```

The model is saved to:

```text
models/face_landmarker.task
```

The model is not bundled in the source ZIP.

### Initialize facial lines from the application

1. Load the desired Image A and Image B in the application.
2. Select the topology density: **Sparse**, **Medium**, or **Dense**.
3. Click **Initialize face lines**.
4. Inspect the generated lines in the editor and adjust/remove incorrect correspondences before relying on the morph.

The current topology contains curated chains for `head`, `jaw`, `brows`, `eyes`, `nose`, `mouth`, and `crease`. The UI initializes all configured regions; there is no per-region selector in the 8H UI.

Exactly one face must be detected in each image. Prefer reasonably front-facing, well-lit images with visible facial features. The same landmark IDs are connected across both images; the point coordinates differ per image.

### Inspect topology separately

From Windows PowerShell (the inspector opens an OpenCV window):

```powershell
python scripts\face_initializer\inspect_face_topology.py .\face.jpg --model .\models\face_landmarker.task
```

Inspector keys:

| Key | Action |
|---|---|
| `0` | Show all regions |
| `1`–`7` | Toggle head, jaw, brows, eyes, nose, mouth, crease |
| `d` | Cycle sparse → medium → dense |
| `i` | Toggle landmark IDs |
| `p` | Toggle landmark dots |
| `c` | Toggle curated connections |
| `t` | Toggle MediaPipe tessellation candidate overlay |
| `s` | Save preview PNG and topology JSON |
| `q` / `Esc` | Quit |

Use GUI-enabled OpenCV. If `cv2.namedWindow()` reports that the function is not implemented, remove conflicting/headless OpenCV packages and install `opencv-python` in the same Python environment.

### Generated initializer outputs

The application invokes the initializer and imports:

```text
outputs/feature_line_pairs.json
```

The standalone generator also writes:

```text
outputs/feature_lines_preview.png
```

The JSON contains:
- `feature_line_pairs`: accepted correspondences imported by the C++ application;
- `rejected_candidates`: candidate lines rejected by the minimum-length filter;
- `topology`: the selected chains and edge connections;
- image dimensions, selected density/regions, and generation summary.

The command-line generator can also be run directly:

```bash
scripts/initialize_face_lines.sh IMAGE_A IMAGE_B outputs all sparse
```

Its arguments are:

```text
IMAGE_A IMAGE_B OUTPUT_DIR REGIONS DENSITY
```

Valid density values: `sparse`, `medium`, `dense`. `REGIONS` accepts `all` or comma-separated region names. For the current 8H application workflow, use the UI button rather than changing regions manually.

---

## 6. Working with the application

### Images and feature lines

- The three panels are ordered **Image A / Morph / Image B**.
- Image paths entered in the UI are interpreted relative to the application's working directory unless absolute paths are supplied.
- Replacing an image clears the current feature pairs because their coordinates may no longer correspond to the new image.
- Swapping A and B reverses each pair and complements morph time (`t` becomes `1-t`).
- Images with different dimensions are placed on a shared canvas, centred without stretching. Uncovered canvas regions use the background fill.
- Draw a new line by dragging on either input image. The corresponding line is initialized on the other image and can be adjusted there.
- Select a line to select its pair. Drag endpoint handles to edit. Use the UI delete action or keyboard Delete to remove the selected pair.

### Morph and export

- Scrub the morph-position slider to set `t`.
- Play/Pause, Reset, and Speed control playback.
- The feature-line overlay can be toggled in the preview.
- Export PNG sequence to create numbered frames in `exports/morph_frames/`.
- Export video creates `exports/morph.mp4` or `exports/morph.gif` using the selected frame count, format, and FPS.
- FFmpeg must be installed and discoverable on `PATH` for MP4/GIF encoding.

For manual encoding of an existing PNG sequence:

```bash
./scripts/make_video.sh exports/morph_frames exports/morph.mp4 30
./scripts/make_gif.sh exports/morph_frames exports/morph.gif 15
```

---

## 7. Experiment-stage handoff

The interactive application is the current **baseline system**. The next stage should focus on designing and running controlled experiments rather than changing the morphing implementation without a clear need.

### Useful interfaces for experiments

1. **Feature correspondences:** `FeatureLineSet` / `FeatureLinePair` represent the line constraints. JSON generated by the facial initializer provides a reproducible input format.
2. **Morph parameter:** `t` controls the interpolation between Image A and Image B.
3. **Warping implementation:** `MultiLineWarpMath` contains the multi-line Beier–Neely weighting/mapping calculations; `MultiLineBeierNeelyWarper` is the CPU implementation/reference path.
4. **GPU rendering:** `FeatureMorphRenderer` and `shaders/warp/feature_morph.frag` implement the interactive GPU morph.
5. **Output artifacts:** PNG frame sequences are suitable for quantitative image analysis; MP4/GIF are presentation outputs and should not be the primary source for pixel-level measurements.

### Suggested experiment workflow

- Keep experiment code separate from the interactive editor where possible (for example, a new `experiments/` directory).
- Record input image paths or dataset identifiers, image dimensions, feature-line JSON/configuration, density, morph sample values, output resolution, and software/runtime versions for every run.
- Use PNG frames or lossless intermediate images for measurements; do not compute image metrics from GIFs or compressed MP4s unless compression is itself part of the experiment.
- Preserve a copy of the exact JSON correspondence input alongside each result.
- Include a small smoke test and a reproducible command for every experiment.
- Keep generated datasets, large outputs, and model weights outside source control unless the team agrees otherwise.

### Current technical constraints to account for

- The fragment shader is configured for a maximum of 64 feature-line pairs. Confirm the active limit before designing experiments that need more constraints.
- Facial initialization currently expects exactly one detected face in each image.
- The initializer's minimum-line-length filter can reject candidate lines; inspect `summary` and `rejected_candidates` in the JSON rather than assuming every topology edge was accepted.
- Different input image dimensions are supported by the application through a shared canvas. For controlled image comparisons, decide explicitly whether to preserve native sizes, pre-align images, or use a fixed preprocessing policy.
- The GPU renderer is the application path; CPU warp classes are available as a reference/experimental path. Do not assume their performance or outputs are identical without testing.
- The current application invokes MediaPipe and FFmpeg synchronously, so the UI can temporarily stop responding during those operations.

### Suggested first handoff checks

1. Build and launch the application on the experiment machine.
2. Run `ctest --test-dir build --output-on-failure`.
3. Load a known image pair and confirm the first and last morph states correspond to A and B.
4. Import a saved feature-line JSON and verify the pair count and geometry.
5. Generate sparse, medium, and dense face-line JSON for a test pair; inspect accepted/rejected counts and previews.
6. Export a PNG sequence and verify frame count, dimensions, and endpoint frames.
7. Record the exact commit/archive version and configuration used before collecting experiment results.

---

## 8. Validation status and known limitations

This Milestone 8H archive contains the final UI patch on top of the 8G curated-topology project. The source-level UI signature consistency was checked during patching. A clean CMake build could not be completed in the packaging environment because GitHub DNS resolution failed while CMake FetchContent attempted to retrieve GLFW. Therefore:

- Do not treat this archive as independently build-verified on every OS.
- Build and run it on the target Linux / WSL / Windows machine before beginning experiments.
- Run the CPU test suite and the smoke checks in the handoff section.
- Report any build/runtime failure with the OS, compiler, CMake version, full command, and complete error output.

The project is an experimental image-morphing application, not a production image editor. Feature-line quality and landmark detection quality materially affect the visual result; automatic correspondences should be inspected and corrected when necessary.

---

## 9. Quick command reference

### Linux / WSL

```bash
cmake --preset default
cmake --build --preset default -j"$(nproc)"
ctest --test-dir build --output-on-failure
./build/feature_morphing
```

### Windows PowerShell (Developer PowerShell for VS 2022)

```powershell
cmake --preset default
cmake --build --preset default
ctest --test-dir build --output-on-failure
.\build\feature_morphing.exe
```

### Face model download

```powershell
python scripts\face_initializer\download_model.py
```

### Face initializer wrapper (Linux / WSL)

```bash
scripts/initialize_face_lines.sh IMAGE_A IMAGE_B outputs all medium
```

### Video / GIF from exported PNG frames

```bash
./scripts/make_video.sh exports/morph_frames exports/morph.mp4 30
./scripts/make_gif.sh exports/morph_frames exports/morph.gif 15
```
