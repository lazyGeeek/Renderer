# Renderer Architecture

This document describes how the Renderer library is put together: its
objects, their creation order, the frame, shaders, and the build. For building
and using the library, see the [README](../README.md).

## Purpose and scope

Renderer draws with Vulkan into a GLFW window. `Renderer::Vulkan` owns the
Vulkan setup and the frame loop; the application records its own draw calls
into the command buffer of each frame. `ShaderLibrary` and `Pipeline` are the
building blocks for those draw calls, and `renderer_add_shaders()` turns GLSL
sources into the SPIR-V files they load.

## Layers

```mermaid
flowchart TB
    App["Application"]

    subgraph RendererLib["Renderer library"]
        Vulkan["Vulkan (facade)"]
        subgraph Setup["Setup"]
            Instance["Instance + surface"]
            Debug["DebugMessanger (validation)"]
            Device["Device + queues"]
            SwapChain["SwapChain + image views"]
        end
        subgraph Drawing["Drawing"]
            RenderPass
            FrameBuffers
            Pipeline
            Library["ShaderLibrary"] --> Shader
        end
        subgraph Submission["Submission"]
            CommandPool
            CommandBuffers
            SyncObject
        end
    end

    Glfw["GLFW (glfw target)"]
    Loader["Vulkan loader"]

    App -->|"BeginFrame(), EndFrame()"| Vulkan
    App -->|"Load(), Create(), Bind()"| Drawing
    Vulkan --> Setup
    Vulkan --> RenderPass
    Vulkan --> FrameBuffers
    Vulkan --> Submission
    Instance --> Debug
    Instance --> Glfw
    Setup --> Loader
```

| Layer | Classes | Responsibility |
| --- | --- | --- |
| Facade | `Vulkan` | Creates and destroys the setup and submission objects; runs the frame; rebuilds the swap chain. |
| Setup | `Instance`, `DebugMessanger`, `Device`, `SwapChain` | Instance and surface, device selection and queues, swap chain. |
| Drawing | `RenderPass`, `FrameBuffers`, `Pipeline`, `ShaderLibrary`, `Shader` | Where a frame draws, and the pipelines and shaders the application draws with. |
| Submission | `CommandPool`, `CommandBuffers`, `SyncObject` | Recording, submitting and pacing frames. |

## Source layout

```
include/renderer/
├── vulkan.hpp                 Vulkan
├── instance.hpp               Instance
├── debug_messanger.hpp        DebugMessanger
├── device.hpp                 Device, QueueFamilyIndices
├── swap_chain.hpp             SwapChain
├── render_pass.hpp            RenderPass
├── frame_buffers.hpp          FrameBuffers, FrameBuffersInit
├── shader.hpp                 Shader, ShaderInfo, EShaderType, ShaderTypeFromPath
├── shader_library.hpp         ShaderLibrary
├── pipeline.hpp               Pipeline, PipelineInfo
├── command_pool.hpp           CommandPool
├── command_buffers.hpp        CommandBuffers, RenderPassBeginInfo
└── sync_object.hpp            SyncObject
src/                           One .cpp per header
cmake/RendererShaders.cmake    renderer_add_shaders()
tests/                         GoogleTest suite, shaders/ and support/
```

Every public header lives under `include/renderer/` and is included as
`"renderer/<name>.hpp"`.

## Object model and lifetime

```mermaid
sequenceDiagram
    participant App
    participant V as Vulkan
    participant VK as Vulkan objects

    App->>V: construct(GLFWwindow*)
    App->>V: Init()
    V->>VK: Instance (+ DebugMessanger with the validation layer), surface
    V->>VK: Device: best physical device, queues
    V->>VK: SwapChain, RenderPass, FrameBuffers
    V->>VK: CommandPool, CommandBuffers, SyncObject x2
    App->>App: ShaderLibrary, Pipeline (from GetDevice(), GetRenderPass())
    App->>V: WaitIdle(), destroy its pipelines
    App->>V: ~Vulkan()
    V->>VK: wait idle, destroy in reverse order
```

- **`Vulkan` owns the frame objects** through `std::unique_ptr`; each object
  releases its Vulkan handles in its destructor. Objects hold references to
  the ones they depend on, so `~Vulkan()` destroys them in reverse order.
- **The application owns what it draws with.** Pipelines and shader
  libraries reference the device and render pass, so they go before `Vulkan`,
  after `WaitIdle()`.
- **Partial initialization is safe.** If `Init()` throws, the destructor
  releases only what was created. Getters throw `std::logic_error` before
  `Init()`.
- **The window is borrowed.** It must outlive `Vulkan`.
- **Validation layer.** Debug builds enable the Khronos layer when it is
  installed and run without it otherwise. Warnings and errors are printed;
  `DebugMessanger::GetErrorCount()` counts the errors.
- **Device selection.** Devices without geometry shaders are skipped; among
  the rest, discrete GPUs and larger maximum texture sizes rank higher. Queue
  families and swap chain support are not checked while picking.
- **Swap chain choices.** `B8G8R8A8_UNORM` or `R8G8B8A8_UNORM`, so colors are
  written as given (what ImGui expects); mailbox presentation when available,
  otherwise FIFO. One image more than the surface's minimum.

## The frame

```mermaid
sequenceDiagram
    participant App
    participant V as Vulkan
    participant GPU

    App->>V: BeginFrame(clearColor)
    alt window has no area
        V-->>App: VK_NULL_HANDLE
    end
    opt size changed or resize requested
        V->>V: rebuild swap chain and framebuffers
    end
    V->>GPU: wait for this frame's fence
    V->>GPU: vkAcquireNextImageKHR
    alt out of date
        V->>V: rebuild, return VK_NULL_HANDLE
    end
    V->>GPU: reset fence, begin command buffer and render pass
    V-->>App: command buffer (viewport and scissor set)
    App->>GPU: bind pipelines, draw, ...
    App->>V: EndFrame()
    V->>GPU: end render pass, submit (wait image available, signal render finished)
    V->>GPU: vkQueuePresentKHR
    opt out of date, suboptimal or resize requested
        V->>V: rebuild swap chain and framebuffers
    end
```

- Two frames are in flight, each with its own command buffer, fence and
  image-available semaphore.
- Render-finished semaphores belong to swap chain images, not to frames: the
  presentation engine holds one until its image is acquired again, so reusing
  it for the next frame in flight would be a race.
- Rebuilding waits for the device first, then destroys the framebuffers,
  recreates the swap chain and its semaphores, and creates the framebuffers
  again. The render pass and pipelines stay valid because the format doesn't
  change.
- A minimized window never blocks: `BeginFrame()` returns `VK_NULL_HANDLE`
  until it has an area again.

## Shaders

```mermaid
flowchart LR
    Src["shaders/triangle.vert"] -->|"glslc or glslang (build)"| Spv["Shaders/triangle.vert.spv"]
    Spv -->|"Load(&quot;triangle.vert&quot;)"| Library["ShaderLibrary"]
    Library -->|"Shader&"| Pipeline
    Spv -. "rewritten" .-> Poll["PollChanges()"]
    Poll -->|"true: drop, re-create pipeline"| Library
```

- **Build.** `renderer_add_shaders(<target>)` adds one custom command per
  shader, with a depfile so `#include`d files are tracked, and the
  `<target>_shaders` and `shaders` targets. The compiler is glslc, else an
  installed glslang, else glslang 16.7.0 built with `FetchContent` (its
  output stays in the build folder).
- **Naming.** The stage comes from the source extension and stays in the
  name: `triangle.vert` → `triangle.vert.spv` → `Load("triangle.vert")`.
  Subfolders are kept.
- **Store.** `ShaderLibrary` keeps one `Shader` per name; loading the same
  name again returns the same object. Pipelines don't keep shader modules, so
  shaders can be dropped once pipelines are built.
- **Reload.** `PollChanges()` compares each requested file's write time with
  the one it was loaded from, ignoring files younger than 200 ms, which may
  still be being written. Failed loads are watched too, so fixing a shader
  reloads it. `Pipeline::Create()` builds the new pipeline before destroying
  the old one, so a bad shader leaves the old pipeline working.
- **Validation.** `Shader` checks the SPIR-V size and magic number before
  creating the module.

## Build structure

```mermaid
flowchart LR
    Glfw["glfw: parent target, binary output folder, or find_package"]
    Glfw --> Lib["libRenderer (SHARED)"]
    Src["src/*.cpp"] --> Lib
    Lib --> Tests["renderer_tests"]
    GTest["GoogleTest (FetchContent)"] --> Tests
    TestShaders["tests/shaders"] -->|renderer_add_shaders| Tests
```

- **One GLFW per process.** Renderer bundles no GLFW. `cmake/RendererGlfw.cmake`
  uses a parent's `glfw` target if there is one, else the GLFW library in the
  build's binary output folder, else an installed GLFW, and exposes it as
  `Renderer::glfw`.
- **The library has no shaders of its own.** Shaders belong to whoever draws
  with them; `renderer_add_shaders()` is available to the parent project too.
- **Strictness applies to Renderer's code only.** `RENDERER_STRICT` (on when
  Renderer is the top-level project) turns warnings into errors and runs
  clang-tidy in Debug builds. Vulkan's signed flag bits and zero-initialized
  structs are accepted by the clang-tidy configuration.
- **Subproject friendly.** As a subdirectory of another project, Renderer
  skips the tool checks, the output directory setup and its tests.

## Testing strategy

| Level | What | Needs |
| --- | --- | --- |
| Unit | `ShaderTypeFromPath()` | Nothing |
| Integration | Construction without `Init()`, getters, the validation layer setting, drawing frames, drawing after a resize, frame call order, push constant sizes, shader loading, caching, bad files and reloading. | Display, Vulkan device |

Tests skip themselves without a display or a Vulkan driver;
`RENDERER_TESTS_REQUIRE_GPU=1` turns the skips into failures. A test fails
when the validation layer reports an error while it runs. CI runs them under
Xvfb with Mesa's lavapipe and the validation layer. Each test has a two-minute
timeout, so a stuck present fails instead of hanging the run.

## Known constraints

- **One render pass.** Everything draws into the swap chain image in a single
  pass; there are no depth buffers, vertex buffers or descriptors yet.
- **Geometry shaders required.** Devices without them are not selected.
- **Main thread only**, like GLFW.
