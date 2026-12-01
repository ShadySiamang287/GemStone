# Rendering

## Overview

GemStone uses a modular rendering architecture built on Direct3D 12. Rendering is coordinated by `GEM::Renderer`, which manages frame data, render targets, render passes, raytracing acceleration structures, and ImGui integration.

Individual stages of rendering are implemented as `GEM::RenderPass` objects. This allows rendering functionality to be separated into independent components while sharing access to the renderer's render targets and scene models.

The main components involved in rendering are:

- **`Renderer`** – Coordinates the rendering of each frame.
- **`RenderPass`** – Defines an individual stage of the rendering pipeline.
- **`RenderTargetManager`** – Creates, stores, and resizes render targets.
- **`GraphicsCommands`** – Provides the interface for recording GPU commands.
- **`GraphicsContext`** – Owns the underlying Direct3D 12 graphics infrastructure.
- **`ImGuiContext`** – Integrates Dear ImGui into the rendering process.

## Rendering architecture

The renderer sits above the graphics infrastructure and coordinates the rendering process.

```text
                         Renderer
                            |
          +-----------------+------------------+
          |                 |                  |
   RenderTargetManager  RenderPasses       ImGuiContext
          |                 |                  |
          |            RenderPass 1            |
          |                 |                  |
          |            RenderPass 2            |
          |                 |                  |
          |            RenderPass N            |
          |                 |                  |
          +-----------------+------------------+
                            |
                     GraphicsCommands
                            |
                     GraphicsContext
                            |
                       Direct3D 12
```

The renderer owns the render-pass collection and render-target manager. Each render pass receives the manager and scene models when it executes.

`GraphicsCommands` provides the interface used to record rendering operations against the registered `GraphicsContext`.

## Frame lifecycle

The main entry point for rendering is `GEM::Renderer::Render()`.

Each frame follows this sequence:

1. Begin GPU command recording.
2. Begin the ImGui frame.
3. Upload updated point-light data, if necessary.
4. Upload the current frame data.
5. Clear the renderer's TLAS instance list.
6. Retrieve the models from the current scene.
7. Execute each registered render pass in insertion order.
8. Execute the scene's ImGui rendering callback.
9. Execute each render pass's ImGui callback.
10. Record ImGui draw commands.
11. Submit the command list and present the frame.

The following diagram illustrates this process:

```text
Renderer::Render()
        |
        v
GraphicsCommands::BeginFrame()
        |
        v
ImGuiContext::BeginFrame()
        |
        v
Update Point Lights (if required)
        |
        v
Upload Frame Data
        |
        v
Clear TLAS Instance List
        |
        v
Retrieve Scene Models
        |
        v
Execute Render Passes
        |
        v
Scene ImGui Callback
        |
        v
Render Pass ImGui Callbacks
        |
        v
ImGuiContext::Render()
        |
        v
GraphicsCommands::EndFrame()
        |
        v
Submit Commands and Present
```

### Frame data

The renderer maintains a `FrameData` structure containing information shared by rendering stages.

The renderer exposes its frame constant buffer through `GetFrameDataBuffer()`. Render passes can use this buffer to access the frame-level data required by their shaders.

The camera view matrix is updated through `SetCameraMatrix()`. This also updates the inverse view matrix.

The projection matrix is initially configured using:

- A 60-degree vertical field of view.
- A near clipping plane of 0.1.
- A far clipping plane of 1000.
- An aspect ratio derived from the graphics context's dimensions.

The renderer also maintains ambient lighting information through `SetAmbientLight()`.

### Point lights

Point lights are stored in a structured buffer with a capacity of 1024 entries.

`Renderer::UpdateLights()` stages a span of point lights for upload. The actual GPU buffer copy occurs during the next call to `Renderer::Render()`.

The renderer also updates `FrameData::lightCount` when the staged light data is uploaded.

This avoids performing the point-light upload immediately when the update function is called.

## Render passes

Rendering stages are implemented through the abstract `GEM::RenderPass` class.

Each render pass must implement:

```cpp
virtual void Render(
    RenderTargetManager& manager,
    std::span<Model> models
) = 0;
```

The render pass receives:

- A reference to the renderer's `RenderTargetManager`.
- A span containing the models retrieved from the current scene.

This gives each pass access to the scene geometry and shared render targets without requiring it to own either.

Render passes can also implement `OnImGuiRender()` to expose debugging controls or other UI.

### Adding a render pass

Render passes are registered through `Renderer::AddRenderPass()`:

```cpp
void AddRenderPass(std::unique_ptr<RenderPass> pass);
```

For example:

```cpp
class ExamplePass : public GEM::RenderPass {
public:
    void Render(
        GEM::RenderTargetManager& manager,
        std::span<GEM::Model> models
    ) override {
        // Record rendering commands.
    }

    void OnImGuiRender() override {
        // Optional debugging interface.
    }
};
```

A pass can then be registered with the renderer:

```cpp
renderer.AddRenderPass(
    std::make_unique<ExamplePass>()
);
```

The renderer takes ownership of the supplied `std::unique_ptr`. The pass does not need to be managed separately after registration.

### Pass execution order

Render passes execute in the order in which they are added.

For example:

```cpp
renderer.AddRenderPass(std::make_unique<FirstPass>());
renderer.AddRenderPass(std::make_unique<SecondPass>());
renderer.AddRenderPass(std::make_unique<ThirdPass>());
```

The execution order is:

```text
FirstPass
    |
    v
SecondPass
    |
    v
ThirdPass
```

This is important because later passes may depend on resources produced by earlier passes.

GemStone currently uses explicit pass ordering rather than an automatic render graph. The developer is responsible for ensuring that passes execute in a valid order and that resources are in the correct states when accessed.

## Render targets

Render targets are managed by `GEM::RenderTargetManager`.

The manager is constructed internally by `Renderer` and is shared with every render pass.

It maintains named collections of:

- `RenderTarget` objects.
- `DepthTarget` objects.

Render targets can be retrieved by name, allowing different passes to share intermediate rendering results.

### Creating render targets

A colour render target can be created using:

```cpp
RenderTarget& CreateRenderTarget(
    std::wstring name,
    DXGI_FORMAT format,
    UINT width,
    UINT height,
    const std::array<float, 4>& clearColour,
    const float& scale
);
```

The `scale` argument controls the dimensions relative to the supplied rendering resolution.

For example, a scale of `0.5f` creates a target at half the supplied width and height.

Depth targets can be created using:

```cpp
DepthTarget& CreateDepthTarget(
    std::wstring name,
    UINT width,
    UINT height
);
```

Targets can subsequently be retrieved by name:

```cpp
RenderTarget* GetRenderTarget(std::wstring_view name);
DepthTarget* GetDepthTarget(std::wstring_view name);
```

The manager also provides const overloads of these lookup functions.

### Default render targets

The renderer currently creates the following targets during construction:

| Name | Format | Resolution scale | Purpose |
|---|---|---:|---|
| `Colour GBuffer` | `R8G8B8A8_UNORM` | 1.0 | Colour G-buffer |
| `Normal GBuffer` | `R8G8B8A8_UNORM` | 1.0 | Normal G-buffer |
| `Scene Color` | `R16G16B16A16_FLOAT` | 1.0 | Scene colour |
| `Bloom Ping` | `R16G16B16A16_FLOAT` | 0.5 | Bloom intermediate |
| `Bloom Pong` | `R16G16B16A16_FLOAT` | 0.5 | Bloom intermediate |
| `Shadow Mask` | `R8G8B8A8_UNORM` | 1.0 | Shadow mask |
| `Shadow Ping` | `R8G8B8A8_UNORM` | 1.0 | Shadow intermediate |
| `Default Depth` | Depth target | 1.0 | Default depth buffer |

These targets are created by the renderer and made available through its render-target manager.

Their creation does not imply that a particular rendering effect or pass is automatically executed. Individual render passes are responsible for using the targets.

### Resource views

Colour render targets are created with:

- A render target view (RTV).
- A shader resource view (SRV).
- An unordered access view (UAV).

Depth targets are created with:

- A depth stencil view (DSV).
- A shader resource view (SRV).

This allows render targets to be written by graphics pipelines and subsequently consumed by shader stages.

### Render-target resizing

The manager provides `Resize()` to recreate its targets when the rendering dimensions change.

When `Renderer::Resize()` is called, it:

1. Ignores zero-sized dimensions.
2. Returns early if the dimensions have not changed.
3. Resizes the `GraphicsContext` swap chain.
4. Resizes the managed render targets.
5. Recalculates the projection matrix.
6. Updates the inverse projection matrix.
7. Uploads the updated frame data.

Render targets using a scale factor retain that factor when resized.

## GPU command recording

Rendering commands are issued through `GEM::GraphicsCommands`.

This is a static interface that operates on the `GraphicsContext` registered with it. It does not own the Direct3D 12 command queue or command list.

The interface provides operations for:

- Beginning and ending frames.
- Binding graphics, compute, and raytracing pipelines.
- Binding vertex and index buffers.
- Binding constant buffers, SRVs, and UAVs.
- Binding render targets and viewports.
- Clearing colour and depth targets.
- Drawing and dispatching compute work.
- Dispatching raytracing workloads.
- Transitioning GPU resource states.
- Recording PIX events.
- Copying data to GPU buffers.

### Beginning a frame

`GraphicsCommands::BeginFrame()` resets the graphics command allocator and command list, binds the shader-visible SRV heap, and resets the context's transient upload offset.

After this call, rendering commands can be recorded into the active command list.

### Ending a frame

`GraphicsCommands::EndFrame()` performs the frame submission process.

It:

1. Transitions the current swap-chain back buffer from `RENDER_TARGET` to `PRESENT`.
2. Closes the command list.
3. Submits the command list to the direct command queue.
4. Presents the swap-chain image.
5. Updates the current back-buffer index.
6. Waits for GPU completion using the context fence.

The current implementation waits for the GPU at the end of every frame. This provides straightforward command allocator and resource synchronisation, but also limits CPU/GPU frame overlap.

### Immediate execution

`GraphicsCommands::ExecuteImmediate()` provides a separate path for executing GPU work outside the normal frame sequence.

It resets the command allocator and command list, invokes a supplied recording callback, submits the resulting command list, and waits for GPU completion.

This is intended for synchronous operations that need to complete before execution continues.

## Resource state management

Direct3D 12 requires resources to be in compatible states before they are accessed by different GPU operations.

GemStone exposes explicit transition functions through `GraphicsCommands`.

For render targets:

```cpp
GraphicsCommands::TransitionRTV(
    renderTarget,
    before,
    after
);
```

For depth targets:

```cpp
GraphicsCommands::TransitionDSV(
    depthTarget,
    before,
    after
);
```

For GPU buffers:

```cpp
GraphicsCommands::TransitionBuffer(
    buffer,
    before,
    after
);
```

The render-target and depth-target transition functions update the state stored in their respective resource wrappers.

The buffer transition function records the barrier but does not maintain a corresponding tracked state in the buffer wrapper.

Render passes are responsible for ensuring that resources are transitioned to the appropriate states before use.

For example, a render target that is written by a graphics pass and subsequently sampled by another pass must be transitioned from `D3D12_RESOURCE_STATE_RENDER_TARGET` to a shader-readable state before the sampling operation.

The exact states depend on how the resource is used.

## Raytracing integration

Raytracing is integrated into the existing graphics infrastructure rather than using a separate rendering context.

The renderer owns a `TLAS` and exposes it through:

```cpp
TLAS* GetTLAS() const;
```

At the start of each frame, the renderer clears the TLAS instance list. Render passes can then populate acceleration structures as part of their rendering work.

`GraphicsCommands` provides operations for rebuilding BLAS and TLAS structures, while raytracing pipelines and shader tables can be bound and dispatched through the same command interface.

See @ref dxr for more information about the DirectX Raytracing implementation.

## ImGui integration

GemStone integrates Dear ImGui through `GEM::ImGuiContext`.

The renderer owns the ImGui context and coordinates its frame lifecycle.

At the beginning of each frame, `Renderer::Render()` calls `ImGuiContext::BeginFrame()`.

After the render passes have executed, the renderer calls:

- `Scene::OnImGuiRenderer()`.
- `RenderPass::OnImGuiRender()` for each registered pass.

Finally, `ImGuiContext::Render()` records the generated ImGui draw data into the active graphics command list.

This allows both scenes and individual rendering stages to expose debugging interfaces without directly managing the ImGui backend.

## Extending the rendering pipeline

The rendering architecture is designed to allow new rendering functionality to be introduced through additional `RenderPass` implementations.

A typical workflow for adding a new rendering stage is:

1. Create a class derived from `RenderPass`.
2. Implement its `Render()` function.
3. Retrieve any required intermediate targets through `RenderTargetManager`.
4. Create additional targets if required.
5. Record the necessary GPU commands through `GraphicsCommands`.
6. Ensure resource transitions are correct.
7. Register the pass with `Renderer::AddRenderPass()` in the required execution order.

This keeps individual rendering stages relatively independent while allowing them to share resources.

## Design considerations

The current rendering architecture has several important characteristics:

- **Explicit execution order:** Passes execute sequentially in registration order.
- **Shared intermediate resources:** Render passes access common render targets through `RenderTargetManager`.
- **Explicit resource transitions:** Passes are responsible for resource state correctness.
- **Centralised frame coordination:** `Renderer` manages frame data, scene models, render passes, and ImGui.
- **Shared graphics infrastructure:** Graphics and raytracing commands use the same registered `GraphicsContext`.
- **Synchronous frame submission:** The current end-of-frame fence wait ensures GPU completion before continuing.

These choices keep the rendering workflow straightforward, but place responsibility for pass dependencies and resource synchronisation on the rendering implementation.

## Related documentation

- @ref architecture – Overall engine architecture.
- @ref dxr – DirectX Raytracing implementation.
- @ref GraphicsCommands – GPU command recording interface.
- @ref Renderer – Main rendering coordinator.
- @ref RenderPass – Render pass interface.
- @ref RenderTargetManager – Render target management.
- @ref GraphicsContext – Direct3D 12 graphics infrastructure.
