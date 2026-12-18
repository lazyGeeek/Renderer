# Renderer

[![CI](https://github.com/lazyGeeek/Renderer/actions/workflows/ci.yml/badge.svg)](https://github.com/lazyGeeek/Renderer/actions/workflows/ci.yml)

A C++23 shared library that renders with **Vulkan** into a
[GLFW](https://www.glfw.org/) window. It sets up the instance, device, swap
chain and render pass, runs the frame loop, and hands the application a
command buffer to record into each frame. It also compiles GLSL shaders at
build time and loads them by name at run time, with live reloading.

---

## Table of Contents

- [Overview](#overview)
- [Requirements](#requirements)
- [Getting Started](#getting-started)
  - [1. GLFW](#1-glfw)
  - [2. Configure and Build](#2-configure-and-build)
  - [3. Run Tests](#3-run-tests)
- [Usage](#usage)
- [Shaders](#shaders)
- [Configuration](#configuration)
- [Project Structure](#project-structure)
- [Continuous Integration](#continuous-integration)
- [Dependencies](#dependencies)

---

## Overview

```mermaid
flowchart LR
    App["Application"] -->|"BeginFrame(), record, EndFrame()"| Vulkan["Renderer::Vulkan"]
    App -->|"Load(&quot;triangle.vert&quot;)"| Library["Renderer::ShaderLibrary"]
    App -->|"Create(), Bind()"| Pipeline["Renderer::Pipeline"]
    Library --> Spv["Shaders/*.spv"]
    Glsl["shaders/*.vert, *.frag"] -->|"renderer_add_shaders()"| Spv
    Vulkan --> Instance --> Device --> SwapChain
    Vulkan --> RenderPass --> FrameBuffers
    Vulkan --> CommandBuffers
    Vulkan --> SyncObject
```

| Type | Header | Role |
| --- | --- | --- |
| `Renderer::Vulkan` | `renderer/vulkan.hpp` | Owns the Vulkan objects below; `BeginFrame()` and `EndFrame()`. |
| `Renderer::ShaderLibrary` | `renderer/shader_library.hpp` | Loads compiled shaders by name, keeps them, notices rebuilt files. |
| `Renderer::Shader` | `renderer/shader.hpp` | One SPIR-V module; its stage comes from the file name. |
| `Renderer::Pipeline` | `renderer/pipeline.hpp` | Graphics pipeline with optional push constants; re-creatable. |
| `Renderer::Instance` | `renderer/instance.hpp` | `VkInstance`, window surface, validation layer in Debug. |
| `Renderer::DebugMessanger` | `renderer/debug_messanger.hpp` | Prints validation warnings and errors, and counts the errors. |
| `Renderer::Device` | `renderer/device.hpp` | Picks the physical device; logical device and queues. |
| `Renderer::SwapChain` | `renderer/swap_chain.hpp` | Swap chain, image views, per-image semaphores. |
| `Renderer::RenderPass` | `renderer/render_pass.hpp` | One color attachment render pass. |
| `Renderer::FrameBuffers` | `renderer/frame_buffers.hpp` | One framebuffer per swap chain image. |
| `Renderer::CommandPool`, `CommandBuffers` | `renderer/command_pool.hpp`, `command_buffers.hpp` | One command buffer per frame in flight. |
| `Renderer::SyncObject` | `renderer/sync_object.hpp` | Image-available semaphore and fence of a frame in flight. |

Design and internals are described in [docs/Architecture.md](docs/Architecture.md).

---

## Requirements

| Tool | Version |
| --- | --- |
| **CMake** | ≥ 3.25 |
| **C++ compiler** | Clang with C++23 support (CI: Clang 21), including sanitizer and coverage runtimes for those presets |
| **clang-tidy** | Any recent version; runs in Debug builds |
| **Build generator** | Ninja |
| **Vulkan SDK / loader** | 1.3+, with a device that supports geometry shaders |
| **glslc** or **glslang** | Optional: without them glslang is built from source; see [Shaders](#shaders) |
| **Khronos validation layer** | Optional, used by Debug builds when installed (`vulkan-validationlayers`) |
| **GLFW** | 3.3+, not bundled: a parent's `glfw` target, the build's binary folder plus an include path, or an installed GLFW (`libglfw3-dev`); see [GLFW](#1-glfw) |

GoogleTest is downloaded automatically when tests are enabled, unless it is
already installed.

---

## Getting Started

### 1. GLFW

GLFW is not bundled: the build that includes Renderer provides it, so that
the window and the renderer share one GLFW. When configuring, Renderer takes
the first of these and prints which one it uses (`-- Renderer uses GLFW ...`):

1. A `glfw` target that the parent project defines before adding Renderer.
2. The GLFW library in the build's **binary output folder** (where the build
   puts its shared libraries, e.g. `bin/x86_64/linux/Debug`), with the headers
   found through CMake's usual search: `RENDERER_GLFW_INCLUDE_DIR`, then
   `CMAKE_INCLUDE_PATH` and `CMAKE_PREFIX_PATH`, then the system folders.
3. An installed GLFW 3.3+, through `find_package(glfw3)`: for example
   `sudo apt install libglfw3-dev`, or `-Dglfw3_DIR=<dir>`.

To build Renderer on its own, either install GLFW, or copy the library into
Renderer's binary folder for the preset (for example
`bin/x86_64/linux/Debug-tests`) and pass the headers:

```sh
cmake --preset tests -DRENDERER_GLFW_INCLUDE_DIR=/path/to/glfw/include
```

### 2. Configure and Build

Renderer uses [CMake presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html):

```sh
cmake --preset debug
cmake --build --preset debug
```

| Preset | Build type | Purpose |
| --- | --- | --- |
| `debug` | Debug | Everyday development (strict warnings, clang-tidy) |
| `release` | Release | Optimized build, without clang-tidy |
| `tests` | Debug | Unit tests |
| `asan` | Debug | Unit tests with ASan and UBSan |
| `tsan` | Debug | Unit tests with TSan |
| `coverage` | Debug | Unit tests with coverage data |

Binaries go to `bin/<arch>/<os>/<config>`, for example `bin/x86_64/linux/Debug`.
Test and instrumented builds add a suffix (`Debug-tests`, `Debug-asan`, ...), so
presets don't overwrite each other's files.

### 3. Run Tests

```sh
cmake --preset tests
cmake --build --preset tests
ctest --preset tests
```

The tests open a window and draw with a real Vulkan device. Without a display
or a driver they are skipped; set `RENDERER_TESTS_REQUIRE_GPU=1` to make them
fail instead. A test also fails when the validation layer reports an error
while it runs. On a headless Linux machine, run them under Xvfb with Mesa's
lavapipe:

```sh
sudo apt install xvfb mesa-vulkan-drivers vulkan-validationlayers
RENDERER_TESTS_REQUIRE_GPU=1 xvfb-run -a ctest --preset tests
```

---

## Usage

Link against the `Renderer` target (alias `Renderer::Renderer`) and include
headers from `include/`.

```cpp
#include "renderer/pipeline.hpp"
#include "renderer/shader_library.hpp"
#include "renderer/vulkan.hpp"

void Run(GLFWwindow* window, const std::filesystem::path& shaderDir)
{
    Renderer::Vulkan vulkan { window };
    vulkan.Init();

    Renderer::ShaderLibrary shaders { vulkan.GetDevice(), shaderDir };
    Renderer::Pipeline pipeline { vulkan.GetDevice(), vulkan.GetRenderPass() };
    pipeline.Create({ .Vertex = shaders.Load("triangle.vert"),
                      .Fragment = shaders.Load("triangle.frag") });

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        const VkCommandBuffer commandBuffer =
            vulkan.BeginFrame({ { 0.1f, 0.1f, 0.12f, 1.0f } });
        if (commandBuffer == VK_NULL_HANDLE)
            continue; // minimized, or the swap chain was rebuilt

        pipeline.Bind(commandBuffer);
        vkCmdDraw(commandBuffer, 3, 1, 0, 0);
        vulkan.EndFrame();
    }
    vulkan.WaitIdle(); // before the pipeline is destroyed
}
```

- Create the window with `glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API)`.
- `BeginFrame()` begins the render pass with a full-window viewport and
  scissor; everything recorded until `EndFrame()` lands in that frame. Other
  renderers, such as an ImGui backend, record into the same command buffer.
- The swap chain is rebuilt when the window size changes; call
  `SetFramebufferResized()` to force it.
- For libraries that take raw handles, `GetInstance()`, `GetDevice()`,
  `GetSwapChain()` and `GetRenderPass()` expose them, e.g.
  `GetDevice().GetGraphicsQueueFamily()` or `GetSwapChain().GetImageCount()`.
- Failures throw `std::runtime_error`; calling `BeginFrame()` twice, or
  `EndFrame()` without a frame, throws `std::logic_error`.

---

## Shaders

### Building

`renderer_add_shaders()` compiles every shader under a folder to SPIR-V, keeping
the folder structure: `shaders/triangle.vert` becomes `Shaders/triangle.vert.spv`
in the output directory.

```cmake
add_executable(MyApp ...)
target_link_libraries(MyApp PRIVATE Renderer::Renderer)
renderer_add_shaders(MyApp)  # SOURCE_DIR shaders/, DESTINATION <output dir>/Shaders
```

| Argument | Default |
| --- | --- |
| `SOURCE_DIR` | `shaders/` next to the calling `CMakeLists.txt` |
| `DESTINATION` | `Shaders/` in `CMAKE_RUNTIME_OUTPUT_DIRECTORY`, else in the build folder |

- Files ending in `.vert`, `.frag`, `.geom`, `.comp`, `.tesc` and `.tese` are
  compiled; other files in the folder, such as `#include`d `.glsl` files, are
  dependencies only. `SOURCE_DIR` is on the include path.
- Debug builds keep debug info (`-g`); with glslc, other builds optimize.
- Shaders are rebuilt when they or the files they include change, and they
  build before the target. `<target>_shaders` builds one target's shaders, and
  `shaders` builds them all.
- The compiler is the first of: `glslc` (`PATH` or `$VULKAN_SDK/bin`),
  `glslang`/`glslangValidator`, or glslang 16.7.0 built from source during
  the build. The configure output says which:
  `-- Renderer compiles shaders with ...`.
- With glslang, `#include` needs `#extension GL_GOOGLE_include_directive : require`
  in the shader; glslc doesn't need it.

### Loading

`ShaderLibrary` loads `<directory>/<name>.spv` and keeps it, so passes can share
shaders. The name carries the stage: `Load("triangle.vert")` is a vertex shader.

### Live reloading

`ShaderLibrary::PollChanges()` returns `true` when the file of a shader passed
to `Load()` has been rewritten, including one that failed to load. The changed
shaders are dropped, so the next `Load()` reads the new file. With the
pipeline re-created from them, editing a shader looks like this:

```sh
# while the application runs
cmake --build --preset debug --target shaders
```

```cpp
if (shaders.PollChanges()) {
    vulkan.WaitIdle();
    try {
        pipeline.Create({ .Vertex = shaders.Load("triangle.vert"),
                          .Fragment = shaders.Load("triangle.frag") });
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n'; // the old pipeline is kept
    }
}
```

A shader that doesn't compile fails the build with the compiler's message and
leaves the old `.spv` in place.

---

## Configuration

| CMake option | Default | Description |
| --- | --- | --- |
| `RENDERER_STRICT` | `ON` when top-level | Warnings as errors; clang-tidy in Debug. |
| `RENDERER_GLFW_INCLUDE_DIR` | empty | Folder containing `GLFW/glfw3.h`, a hint for when the GLFW library comes from the binary folder; see [GLFW](#1-glfw). |
| `RENDERER_GLSLC_EXECUTABLE` | found | Path to `glslc`. |
| `RENDERER_GLSLANG_EXECUTABLE` | found | Path to `glslang`, used without glslc. |
| `RENDERER_FETCH_GLSLANG` | `ON` | Build glslang from source when neither is installed. |
| `BUILD_TESTING` | `OFF` | Build the GoogleTest suite (set by the test presets). |
| `ENABLE_ASAN` / `ENABLE_TSAN` / `ENABLE_COVERAGE` | `OFF` | Instrumentation (set by the presets). |

### As a Subproject

A parent project adds Renderer with `add_subdirectory(Renderer)`. As a
subproject, Renderer uses the parent's compiler, generator and output
directories, doesn't build its tests, and doesn't enforce `RENDERER_STRICT`
unless the parent sets it. A parent that already has GLFW defines the `glfw`
target first, so the whole program shares one GLFW. `renderer_add_shaders()`
is available to the parent after `add_subdirectory(Renderer)`.

```cmake
add_subdirectory(Renderer)
target_link_libraries(MyApp PRIVATE Renderer::Renderer)
renderer_add_shaders(MyApp)
```

---

## Project Structure

```
Renderer/
├── .github/workflows/ci.yml   CI: build, clang-tidy, tests (+ASan, coverage), formatting
├── cmake/
│   ├── RendererCheckTools.cmake          Checks for Ninja, Clang, clang-tidy, runtimes
│   ├── RendererOutputDirectories.cmake   bin/<arch>/<os>/<config>
│   ├── RendererProjectOptions.cmake      Warnings, clang-tidy, sanitizers, coverage
│   ├── RendererRemoveCoverageData.cmake  Deletes stale .gcda files before linking
│   ├── RendererShaders.cmake             renderer_add_shaders(), shader compiler
│   ├── RendererGlfw.cmake                Finds the shared GLFW
│   └── RendererThirdParty.cmake          GLFW, Vulkan
├── docs/Architecture.md       Design and internals
├── include/renderer/          Public headers
├── src/                       Implementation (mirrors include/renderer)
├── tests/                     GoogleTest suite
│   ├── sanitizers/lsan.supp   LeakSanitizer suppressions for drivers
│   ├── shaders/               Shaders the tests draw with
│   └── support/               Vulkan window fixtures
├── CMakeLists.txt
└── CMakePresets.json
```

New `.cpp` files in `src/` and `tests/` and new shaders in `tests/shaders/`
are picked up automatically.

---

## Continuous Integration

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) runs on Ubuntu 24.04
with Clang 21:

| Job | What it does |
| --- | --- |
| `tests` | Debug build with clang-tidy and `-Werror`; all tests under Xvfb (Mesa lavapipe, validation layer on). |
| `asan` | The same, under ASan and UBSan. |
| `coverage` | The same, with coverage; the HTML report is uploaded as an artifact. |
| `release` | Optimized build. |
| `clang-format` | Checks formatting against `.clang-format`. |

---

## Dependencies

| Dependency | Version | Role |
| --- | --- | --- |
| [Vulkan SDK](https://vulkan.lunarg.com/) | 1.3+ | Vulkan loader, headers, `glslc`, validation layer |
| [glslang](https://github.com/KhronosGroup/glslang) | 16.7.0 | Shader compiler when no glslc or glslang is installed (`FetchContent`) |
| [GLFW](https://www.glfw.org/) | 3.3+ | Window surface; provided by the parent build or the system, see [GLFW](#1-glfw) |
| [GoogleTest](https://github.com/google/googletest) | 1.17.0 | Unit tests (`FetchContent`) |
