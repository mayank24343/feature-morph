# Milestone 8H — Final UI Patch

Based on Milestone 8G (curated facial topology).

## UI changes
- Moved animation, playback, and export controls above the three image previews.
- Reordered image previews to **Image A / Morph / Image B**.
- Changed the ImGui palette to a darker neutral grey.
- Moved face initialization next to the topology-density selector.
- Removed the editable face-region field from the UI; initialization continues to use the project's default `all` region setting.
- Replaced the free-range FPS slider with common export options: 12, 15, 24, 25, 30, 48, 50, and 60 FPS.

## Preserved
- Image loading and swapping.
- JSON feature-line import/export.
- Sparse/medium/dense face initialization.
- Feature-line selection, endpoint editing, creation, and deletion.
- Morph playback, speed, line overlays, PNG sequence export, and MP4/GIF export.

## Validation
- Source-level signature consistency checked across `EditorUI.h`, `EditorUI.cpp`, and `Application.cpp`.
- A clean CMake configure/build could not complete in the packaging environment because GitHub DNS resolution failed while FetchContent attempted to clone GLFW. Build and visual runtime validation should be performed in the user's WSL environment.
