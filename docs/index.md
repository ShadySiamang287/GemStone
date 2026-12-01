# GemStone Engine

GemStone is a DirectX 12 game engine written in C++23, using HLSL for shader development. It provides a graphics framework built around resource management, rendering abstractions, and hardware-accelerated ray tracing.

## Overview

GemStone provides abstractions for managing GPU resources, issuing graphics commands, configuring rendering pipelines, and building real-time rendering systems.

The engine is designed to provide a foundation for experimentation with modern rendering techniques while maintaining control over the underlying graphics API.

## Core Systems

- **Core** — Application lifecycle, windowing, and engine infrastructure.
- **Graphics** — DirectX 12 graphics context, command execution, and GPU resource management.
- **Renderer** — Rendering infrastructure, render targets, and render passes.
- **Ray Tracing** — Hardware-accelerated ray tracing through DirectX Raytracing (DXR).
- **Shaders** — Shader development and compilation using HLSL.

## Architecture

See [Architecture](architecture.md) for an overview of the engine's systems and how they interact.

## Getting Started

See [Getting Started](getting_started.md) for build requirements and instructions.

## Documentation

- [Architecture](architecture.md)
- [Rendering](rendering.md)
- [Resource Management](resource_management.md)
- [Ray Tracing](raytracing.md)
- [Shaders](shaders.md)