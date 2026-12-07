# Engine

A C++20 game engine framework and OpenGL demo for Windows. The project provides application lifecycle management, a template-based entity component system, input handling, rendering resources, and a GLFW window host.

## Features

- Application layers and configurable tick lifecycle
- Entity archetypes and typed component storage
- Keyboard and mouse input bindings
- GLFW/OpenGL window and viewport management
- Mesh, shader, texture, and asset loading
- Dear ImGui integration
- CMake build configuration with optional engine and graphics modules

## Build

The supported setup uses MSYS2 UCRT64 on Windows.

GLFW 3.4, GLM 1.0.2, and STB are fetched by CMake. GLAD remains vendored.

1. Set `msys2.root` in VS Code settings to the MSYS2 installation directory.
2. Run **MSYS2: Set Up Environment**.
3. Run **MSYS2: Sync CMake Tools Paths**.
4. Run **CMake: Configure**.
5. Run **CMake: Build**.
6. Run **Run Engine**.

The default build produces `Engine`, `Graphics`, and the `EngineDemo` executable. ImGui support is enabled by default. Use the `BUILD_ENGINE`, `BUILD_GRAPHICS`, and `BUILD_IMGUI` CMake options to customize modules.

## Controls

The demo uses the `W`, `A`, `S`, and `D` keys for movement and `Escape` to exit.

