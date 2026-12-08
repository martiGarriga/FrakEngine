# FrakEngine v1

## Overview

FrakEngine is a 3D rendering engine developed in C++ using Microsoft DirectX 12.

This version focuses on the implementation of a basic rendering pipeline, texture management, camera controls and an integrated editor interface.

## Features

- DirectX 12 rendering pipeline.
- Textured 3D quad rendering.
- Vertex and pixel shaders compiled to ".cso" files.
- Texture loading using DirectXTex.
- Automatic mipmap generation for supported textures without mipmaps.
- Bilinear and point sampling.
- Wrap and clamp texture addressing modes.
- Perspective camera with interactive controls.
- Grid and axis visualization.
- Integrated editor interface using Dear ImGui.
- FPS and frame-time display.
- Window resizing with aspect-ratio correction.

## Requirements

- Windows 10 or Windows 11.
- A graphics card compatible with DirectX 12.
- All files and folders included in the distribution.

## How to Run

1. Extract the FrakEngine distribution.
2. Keep the original folder structure intact.
3. Open the "Engine" folder.
4. Run "Engine.exe".

Do not move the executable independently from its resource folders and required DLLs.

## Camera Controls

| Input | Action |
|---|---|
| Right Mouse Button + WASD | Move the camera |
| Right Mouse Button + Mouse | Look around |
| Q / E | Move vertically |
| Mouse Wheel | Zoom |
| Alt + Left Mouse Button | Orbit around the focus point |
| F | Focus camera |
| Shift | Increase movement speed |

## Editor Controls

The integrated editor provides:

- FPS and frame-time information.
- Grid visibility toggle.
- Axis visibility toggle.
- Texture sampler selection.

### Available Sampler Modes

- Wrap + Bilinear
- Clamp + Bilinear
- Wrap + Point
- Clamp + Point

## Project Structure

```text
FrakEngine_v1/
├── Engine/
│   ├── Engine.exe
│   ├── WinPixEventRuntime.dll
│   ├── Textures/
│   ├── Exercise2/
│   ├── Exercise3/
│   └── Exercise4/
├── README.md
├── LICENCE.md
└── Licences/
```

The "Licences" folder contains the licenses of the third-party libraries used by the project.

## Technologies

- C++
- DirectX 12
- HLSL
- DirectXTex
- DirectXTK
- Dear ImGui
- DirectXMath

