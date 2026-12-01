# Architecture

## Overview

GemStone is a Windows game-engine and rendering framework written in C++23. It uses Direct3D 12 for GPU execution and resource management, DirectX 12 Memory Allocator (D3D12MA) for resource allocations, and Slang-compiled shader bytecode for programmable GPU work.

The repository is organised around a small set of cooperating systems:

- **Core** provides the window abstraction and platform/export definitions.
- **Graphics** owns the Direct3D 12 context, command submission interface, GPU resource abstractions, and resource/pipeline creation.
- **Renderer** coordinates scene rendering through an ordered collection of render passes and manages the intermediate render targets used by those passes.
- **DXR** extends the graphics layer with acceleration structures, ray-tracing pipeline state, shader tables, and ray dispatch.
- **ImGui integration** provides the Win32 and Direct3D 12 backends used by the renderer for debug and tooling interfaces.

There is no central `Application` class in the current repository. The engine is instead assembled by the host application: it creates the window and graphics context, registers the context with the static graphics services, and constructs the renderer.

## High-level relationships

The following diagram shows the main implementation dependencies. It is a subsystem relationship diagram rather than a complete ownership graph.

```mermaid
flowchart TB
    Host["Host application"]
    Window["Core::Window"]
    Context["GraphicsContext"]
    Commands["GraphicsCommands"]
    Factory["ResourceFactory"]
    Resources["GPU resources and pipelines"]
    Renderer["Renderer"]
    Passes["RenderPass implementations"]
    Targets["RenderTargetManager"]
    ImGui["ImGuiContext"]
    DXR["DXR resources and pipeline"]

    Host --> Window
    Host --> Context
    Host --> Renderer
    Context --> Window
    Host -. "registers context" .-> Commands
    Host -. "registers context" .-> Factory
    Commands --> Context
    Factory --> Context
    Factory --> Resources
    Renderer --> Context
    Renderer --> Targets
    Renderer --> Passes
    Renderer --> ImGui
    Passes --> Targets
    Passes --> Commands
    DXR --> Factory
    DXR --> Commands
```

The host application is responsible for coordinating construction and lifetime. `GraphicsCommands` and `ResourceFactory` do not own the `GraphicsContext`; each stores a static, non-owning pointer registered by the host.

## Core

The Core directory currently contains the platform-facing window abstraction and the engine DLL export definitions. It does not contain an application class, event loop, or concrete window implementation.

### Window

`GEM::Window` is the abstract interface between the host application and the graphics layer. It exposes the window dimensions, close state, and—on Windows—the native `HWND` through `GetHandle()`.

`GraphicsContext` receives a non-owning `Window*` during construction and uses the native handle to create the DXGI swap chain. The concrete Win32 window implementation and the application's main loop are outside the current set of tracked engine source files.

## Graphics

The Graphics subsystem contains the Direct3D 12 implementation used by the renderer and by applications that build on the engine.

### GraphicsContext

`GEM::GraphicsContext` encapsulates the core Direct3D 12 and DXGI objects. Its responsibilities include:

- Creating the DXGI factory and selecting a hardware adapter.
- Creating the Direct3D 12 device and D3D12MA allocator.
- Creating the direct command queue, command allocator, graphics command list, and fence.
- Creating and managing the swap chain and its back-buffer render-target views.
- Creating the shader-visible CBV/SRV/UAV descriptor heap and allocating SRV/UAV descriptor slots.
- Resizing the swap chain and waiting for GPU work before releasing or recreating back buffers.
- Reporting device-removal diagnostics through DRED.

The device is created at feature level 12.1 and the context checks that the selected adapter supports DXR. The context exposes selected native D3D12 interfaces through getters for the other graphics systems.

The swap chain has two back buffers. The context also reserves a descriptor slot for the ImGui backend. The context owns the underlying device, queue, command objects, fence, swap chain, back buffers, and allocator; other systems access these through the context rather than creating independent devices.

### GraphicsCommands

`GEM::GraphicsCommands` is a static command interface. It does not own a command queue or command list; it operates on the `GraphicsContext` registered through `RegisterContext()`.

Its operations fall into several groups:

- **Frame control:** `BeginFrame()`, `GetCommandList()`, and `EndFrame()`.
- **Immediate work:** `ExecuteImmediate()` records and submits a command-list callback, then waits for the GPU to finish.
- **Drawing and dispatch:** draw, indexed draw, compute dispatch, and DXR ray dispatch.
- **Binding:** graphics, compute, and ray-tracing pipelines; vertex/index buffers; root descriptors; and render/depth targets.
- **Resource operations:** resource barriers, clears, and buffer uploads.
- **Diagnostics:** PIX event labels.

At frame start, `BeginFrame()` resets the command allocator and command list, binds the shader-visible descriptor heap, and resets the context's transient upload offset. Rendering work is then recorded into that open command list.

`EndFrame()` transitions the current swap-chain back buffer from render-target to present state, closes and submits the command list, presents the swap chain, updates the current back-buffer index, and waits on the context fence. In the current implementation this wait occurs at the end of each frame, so although the swap chain contains two buffers, the frame submission path waits for the submitted GPU work before returning.

The command interface is global to the process through its static context pointer. Consequently, it assumes one registered graphics context and a coordinated frame-recording path; it is not currently an independently-instantiable command context.

### ResourceFactory

`GEM::ResourceFactory` is the static creation interface for graphics resources and pipeline objects. Like `GraphicsCommands`, it uses a non-owning `GraphicsContext*` registered by the host.

The factory creates:

- Graphics and compute pipelines.
- DXR ray-tracing pipelines and shader tables.
- Root signatures.
- Vertex and index buffers.
- Typed constant buffers and structured buffers.
- Image textures.
- Bottom-level and top-level acceleration structures.

The factory centralises device and allocator access, descriptor creation, resource initialisation, and the upload work needed for resources such as structured buffers. Most creation functions return `std::unique_ptr`; root signatures are returned as `std::shared_ptr` because they may be shared by pipeline objects.

### GPU resources

The resource types in `GEM::GPUResource.h` wrap D3D12MA allocations and expose the underlying `ID3D12Resource` when native access is required.

The current hierarchy includes:

- `GPUResource`: common allocation ownership and reset functionality.
- `GPUBuffer`: common buffer base with a byte size.
- `VertexBuffer` and `IndexBuffer`: buffers with the corresponding D3D12 input-assembler views and element counts.
- `GPUTexture`: texture description, format, dimensions, resource state, and SRV/UAV handles.
- `RenderTarget`: a texture with an RTV and clear value.
- `DepthTarget`: a texture with a DSV and clear value.
- `ConstantBuffer<T>`: a persistently mapped upload-heap constant buffer.
- `StructuredBuffer<T, Capacity>`: a fixed-capacity structured buffer with an SRV.

The renderer owns added passes: AddRenderPass(std::unique_ptr<RenderPass>) transfers ownership into its pass collection. Passes execute in the order in which they are added.

The renderer also owns shared frame data, a point-light structured buffer, and a TLAS that can be accessed by passes through its public accessors. Camera and ambient-light values are written into the renderer's frame data; point-light changes are staged and copied to the GPU during rendering.

The Scene type is consumed by the renderer as an input. Its implementation is not present among the currently tracked public headers in this repository, so scene ownership and the broader scene lifecycle are not specified here.

RenderPass

GEM::RenderPass is the abstract base class for renderer stages. Implementations provide Render(RenderTargetManager&, std::span<Model>) and may optionally implement OnImGuiRender().

A pass receives the shared render-target manager and the models for the current scene. It is responsible for recording its own rendering work using the graphics interfaces and for respecting the resource-state requirements of the resources it accesses.

The base class does not impose a dependency graph or automatically determine resource transitions. The current renderer executes passes sequentially in registration order, so the host or renderer configuration must add them in an order that satisfies their input/output dependencies.

RenderTargetManager

GEM::RenderTargetManager owns named render-target and depth-target collections. It is created by the renderer using the same GraphicsContext.

It provides functions to create targets, retrieve them by name, and resize all managed targets. Render targets are stored by name and expose RTV, SRV, and UAV views; depth targets expose DSV and SRV views.

The manager owns separate RTV and DSV descriptor heaps. SRV and UAV descriptors are allocated from the shader-visible heap managed by GraphicsContext. Render targets can be created with a scale relative to the current render resolution, allowing intermediate targets to use a different resolution from the swap chain.

On resize, the manager recreates the underlying allocations and views using the new dimensions. The renderer coordinates resizing by resizing the swap chain through GraphicsContext and then resizing the managed targets and updating the projection matrix.

ImGuiContext

GEM::ImGuiContext owns the Dear ImGui context and initialises its Win32 and Direct3D 12 backends. The renderer owns an instance of this class.

The renderer starts ImGui at the beginning of a frame, invokes the scene and pass UI hooks, and records ImGui draw data into the frame's open D3D12 command list before submission. ImGui uses a descriptor slot reserved by GraphicsContext.

DirectX Raytracing (DXR)

The DXR types live under Graphics/DXR. They are GPU resource and pipeline abstractions used by the renderer and render passes; they are not a separate device or command-submission system.

Acceleration structures

BLAS represents a bottom-level acceleration structure built from geometry. It retains the geometry descriptions and references to the source primitives needed for rebuilding. ProceduralBLAS is the corresponding procedural-geometry type; its creation path is marked unfinished in the current API.

TLAS represents a top-level acceleration structure containing instances of BLAS objects. AddInstance() records an instance transform, instance ID, hit-group contribution, visibility mask, and reference to the BLAS. Clear() removes the CPU-side instance list.

Creation is provided by ResourceFactory; recording BLAS and TLAS rebuild operations is provided by GraphicsCommands. The TLAS exposes its SRV handles so ray-tracing shaders can access it.

Ray-tracing pipeline

RaytracingPipeline wraps a D3D12 state object together with the global root signature and local-root-signature associations. RTPipelineDesc supplies shader library bytecode, hit groups, root signatures, and the maximum recursion depth. The pipeline is created through ResourceFactory and bound through GraphicsCommands.

Shader tables and dispatch

ShaderTable is a GPU buffer containing the ray-generation, miss, and hit-group shader records described by ShaderTableDesc. Each record identifies an exported shader and may include local arguments.

The shader table prepares a D3D12_DISPATCH_RAYS_DESC through FillDispatchDesc(). GraphicsCommands::DispatchRays() fills in the dispatch dimensions and records the DXR dispatch on the current command list.

Frame and resource execution model

GemStone currently uses one direct command queue and one primary graphics command list managed by GraphicsContext. The normal renderer path records a frame into that command list and submits it through GraphicsCommands.

Resource creation may also use GraphicsCommands::ExecuteImmediate(). This helper resets the command objects, records the supplied callback, submits it, and waits for completion. It is therefore a synchronous setup/upload path rather than a deferred frame operation.

The engine uses explicit D3D12 resource barriers. Render-target and depth-target state is tracked in the texture wrappers and updated by the corresponding transition helpers. Buffer transitions are recorded by the command helper, with the caller responsible for supplying the correct before/after states.

The context's fence is also used before swap-chain resize and during immediate execution. The current end-of-frame wait makes the frame path straightforward but limits CPU/GPU overlap; this is an implementation detail that may evolve independently of the renderer's pass architecture.

Architectural boundaries

The current division of responsibilities can be summarised as follows:

System

Primary responsibility

Host application

Creates and coordinates the window, context, registrations, renderer, and main loop.

Window

Exposes window dimensions, close state, and native Win32 handle.

GraphicsContext

Owns the Direct3D 12 device infrastructure, allocator, queue, command objects, fence, swap chain, and shared descriptor heap.

GraphicsCommands

Records and submits GPU work against the registered context.

ResourceFactory

Creates GPU resources, views, root signatures, and pipeline objects.

GPU resource wrappers

Hold D3D12MA allocations and resource/view metadata.

Renderer

Coordinates frame rendering, pass execution, frame data, lighting data, TLAS, and ImGui.

RenderPass

Implements one ordered stage of the rendering pipeline.

RenderTargetManager

Owns named intermediate render/depth targets and recreates them on resize.

ImGuiContext

Owns and drives the Dear ImGui Win32/D3D12 integration.

DXR types

Represent acceleration structures, ray-tracing state, and shader tables.

The static registration used by GraphicsCommands and ResourceFactory is an important architectural constraint: these services currently target one active GraphicsContext. Similarly, render-pass ordering is explicit rather than dependency-driven. These choices keep the current implementation direct, while also identifying areas that would need additional design if the engine later requires multiple graphics contexts, parallel command recording, or automatic render-graph scheduling.