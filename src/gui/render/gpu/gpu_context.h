// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#pragma once

#include <SDL3/SDL_gpu.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "gui/render/match_scene_painter.h"

/** Small helpers over SDL_GPU shared by the passes of the match view. */
namespace MatchGpu
{
inline constexpr SDL_GPUTextureFormat HDR_FORMAT =
    SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
inline constexpr SDL_GPUTextureFormat DEPTH_FORMAT =
    SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
inline constexpr SDL_GPUTextureFormat OUTPUT_FORMAT =
    SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
inline constexpr std::uint32_t MAX_LIGHTS = 4;
inline constexpr std::uint32_t SHADOW_SIZE = 3072;

/** Mirrors `Frame` in shaders/frame.glsl (std140, row-major matrices). */
struct FrameUniforms
{
  using Vec4 = std::array<float, 4>;
  using Mat4 = std::array<float, 16>;
  Mat4 viewProjection{};
  Mat4 inverseViewProjection{};
  std::array<Mat4, MAX_LIGHTS> lightViewProjection{};
  /** xyz eye, w seconds. */
  Vec4 eye{};
  /** xyz unit view direction, w pixels per metre at one metre. */
  Vec4 forward{};
  /** xyz position (w 1) or unit direction towards the light (w 0). */
  std::array<Vec4, MAX_LIGHTS> lightPosition{};
  std::array<Vec4, MAX_LIGHTS> lightColor{};
  Vec4 skyAmbient{};
  Vec4 groundAmbient{};
  /** rgb colour, w density per metre. */
  Vec4 fog{};
  /** x 1 by day, y wetness, z number of lights, w rain. */
  Vec4 params{};
  /** Target size in pixels and its inverse. */
  Vec4 viewport{};
};

struct ShaderResources
{
  std::uint32_t samplers = 0;
  std::uint32_t storageTextures = 0;
  std::uint32_t storageBuffers = 0;
  /** Slot 0 is always FrameUniforms. */
  std::uint32_t uniformBuffers = 1;
};

enum class Blend : std::uint8_t
{
  /** Writes colour, and the view depth in metres as alpha. */
  OPAQUE_DEPTH,
  /** Over what is there; the stored depth is kept. */
  ALPHA,
  ADDITIVE,
};

struct PipelineDesc
{
  /** File names under shaders/, e.g. "pitch.vert". No fragment: depth only. */
  std::string vertex;
  std::string fragment;
  ShaderResources vertexResources;
  ShaderResources fragmentResources;
  std::vector<SDL_GPUVertexBufferDescription> vertexBuffers;
  std::vector<SDL_GPUVertexAttribute> vertexAttributes;
  SDL_GPUPrimitiveType primitive = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
  SDL_GPUCullMode cull = SDL_GPU_CULLMODE_BACK;
  Blend blend = Blend::OPAQUE_DEPTH;
  bool depthTest = true;
  bool depthWrite = true;
  /** Into the shadow maps instead of the picture. */
  bool shadow = false;
  /** A full-screen pass into this format, no depth, one sample. */
  SDL_GPUTextureFormat fullscreen = SDL_GPU_TEXTUREFORMAT_INVALID;
};

class Context
{
 public:
  explicit Context(SDL_GPUDevice* gpuDevice);

  [[nodiscard]] SDL_GPUDevice* device() const { return gpu; }
  [[nodiscard]] SDL_GPUSampleCount samples() const { return sampleCount; }

  /** Null (and a logged warning) when a shader or the pipeline fails. */
  SDL_GPUGraphicsPipeline* pipeline(const PipelineDesc& desc) const;
  /** An immutable buffer filled now. */
  SDL_GPUBuffer* buffer(SDL_GPUBufferUsageFlags usage,
                        std::span<const std::byte> data) const;
  template <typename T>
  SDL_GPUBuffer* bufferOf(SDL_GPUBufferUsageFlags usage,
                          const std::vector<T>& data) const
  {
    return buffer(usage, std::as_bytes(std::span(data)));
  }
  /** A texture filled now, with mipmaps when asked. `layers` pictures one
   * after the other make a 2D array. */
  SDL_GPUTexture* texture(SDL_GPUTextureFormat format, std::uint32_t width,
                          std::uint32_t height, std::span<const std::byte> data,
                          bool mipmaps, std::uint32_t layers = 1) const;
  SDL_GPUTexture* target(SDL_GPUTextureFormat format, std::uint32_t width,
                         std::uint32_t height, SDL_GPUTextureUsageFlags usage,
                         SDL_GPUSampleCount count = SDL_GPU_SAMPLECOUNT_1,
                         std::uint32_t layers = 1) const;
  SDL_GPUSampler* sampler(SDL_GPUFilter filter,
                          SDL_GPUSamplerAddressMode address,
                          bool anisotropic = false,
                          bool shadowCompare = false) const;

 private:
  SDL_GPUShader* shader(const std::string& name, SDL_GPUShaderStage stage,
                        const ShaderResources& resources) const;
  SDL_GPUDevice* gpu;
  SDL_GPUSampleCount sampleCount = SDL_GPU_SAMPLECOUNT_1;
};

/** A buffer rewritten every frame (instances, joints); grows as needed. */
class StreamBuffer
{
 public:
  explicit StreamBuffer(SDL_GPUBufferUsageFlags bufferUsage)
      : usage(bufferUsage)
  {
  }
  void upload(const Context& context, SDL_GPUCopyPass* copy,
              std::span<const std::byte> data);
  template <typename T>
  void uploadOf(const Context& context, SDL_GPUCopyPass* copy,
                const std::vector<T>& data)
  {
    upload(context, copy, std::as_bytes(std::span(data)));
  }
  [[nodiscard]] SDL_GPUBuffer* get() const { return gpuBuffer; }
  void release(const Context& context);

 private:
  SDL_GPUBufferUsageFlags usage;
  SDL_GPUBuffer* gpuBuffer = nullptr;
  SDL_GPUTransferBuffer* transfer = nullptr;
  std::uint32_t capacity = 0;
};

/** What a pass gets each frame. */
struct Frame
{
  const Context& context;
  const MatchWorld& scene;
  const FrameUniforms& uniforms;
  SDL_GPUCommandBuffer* commands;
  /** Fragment sampler slot 0 of every lit pass (sampler2DArrayShadow). */
  SDL_GPUTextureSamplerBinding shadowMap;
  std::uint32_t width;
  std::uint32_t height;
};

/** One layer of the picture. The painter calls the methods in this order. */
class Pass
{
 public:
  virtual ~Pass() = default;
  /** Creates pipelines and static data; false turns the GPU view off. */
  virtual bool create(const Context& context) = 0;
  virtual void release(const Context& context) = 0;
  /** Uploads what changed this frame. */
  virtual void upload(const Frame& /*frame*/, SDL_GPUCopyPass* /*copy*/) {}
  /** Depth only, once per light; the light's index is vertex uniform 1. */
  virtual void drawShadow(const Frame& /*frame*/, SDL_GPURenderPass* /*pass*/)
  {
  }
  virtual void drawOpaque(const Frame& /*frame*/, SDL_GPURenderPass* /*pass*/)
  {
  }
  /** After everything opaque, sky included. */
  virtual void drawTransparent(const Frame& /*frame*/,
                               SDL_GPURenderPass* /*pass*/)
  {
  }
};

/** Uniform 1 of the shadow vertex shaders. */
struct ShadowUniforms
{
  std::uint32_t light = 0;
  std::array<std::uint32_t, 3> pad{};
};

/** sRGB `IM_COL32` to linear floats (alpha 1). */
std::array<float, 4> linearColor(ImU32 color);
}  // namespace MatchGpu
