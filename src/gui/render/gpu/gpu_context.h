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
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "gui/render/gpu/match_gpu_painter.h"
#include "gui/render/match_scene_painter.h"

/** Small helpers over SDL_GPU shared by the passes of the match view. */
namespace MatchGpu
{
inline constexpr SDL_GPUTextureFormat HDR_FORMAT =
    SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
inline constexpr SDL_GPUTextureFormat HDR_COMPACT_FORMAT =
    SDL_GPU_TEXTUREFORMAT_R11G11B10_UFLOAT;
inline constexpr SDL_GPUTextureFormat DEPTH_FORMAT =
    SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
inline constexpr SDL_GPUTextureFormat OUTPUT_FORMAT =
    SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
inline constexpr std::uint32_t MAX_LIGHTS = 4;
inline constexpr std::uint32_t SHADOW_SIZE = 2048;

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
  /** rgb linear intensity, w > 0.5 if this light casts a shadow map. */
  std::array<Vec4, MAX_LIGHTS> lightColor{};
  Vec4 skyAmbient{};
  Vec4 groundAmbient{};
  /** rgb colour, w density per metre. */
  Vec4 fog{};
  /** x 1 by day, y wetness, z number of lights, w rain. */
  Vec4 params{};
  /** x sunset (0..1), y snow (0..1), z lightning flash (0..1), w overcast
   * (0..1). */
  Vec4 weather{};
  /** Target size in pixels and its inverse. */
  Vec4 viewport{};
  /** x 0 plain .. 1 detailed turf, y number of the frame while the picture is
   * built over several (else 0). */
  Vec4 quality{};
};

/** Six normalized view-frustum planes extracted from row-major viewProjection.
 */
struct Frustum
{
  std::array<std::array<float, 4>, 6> planes{};

  static Frustum fromViewProjection(const std::array<float, 16>& m)
  {
    // Row-major matrix M: clip.c = dot(row[c], world), with 0 <= clip.z <=
    // clip.w.
    const auto row = [&](std::size_t r) -> std::array<float, 4>
    { return {m[r * 4U], m[r * 4U + 1U], m[r * 4U + 2U], m[r * 4U + 3U]}; };
    const auto r0 = row(0);
    const auto r1 = row(1);
    const auto r2 = row(2);
    const auto r3 = row(3);
    const auto make = [](std::array<float, 4> p)
    {
      const float len = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
      if (len > 1e-6F)
      {
        for (float& v : p) v /= len;
      }
      return p;
    };
    const auto add =
        [](const std::array<float, 4>& a, const std::array<float, 4>& b)
    {
      return std::array<float, 4>{a[0] + b[0], a[1] + b[1], a[2] + b[2],
                                  a[3] + b[3]};
    };
    const auto sub =
        [](const std::array<float, 4>& a, const std::array<float, 4>& b)
    {
      return std::array<float, 4>{a[0] - b[0], a[1] - b[1], a[2] - b[2],
                                  a[3] - b[3]};
    };
    Frustum f;
    f.planes[0] = make(add(r3, r0));  // Left:   w + x >= 0
    f.planes[1] = make(sub(r3, r0));  // Right:  w - x >= 0
    f.planes[2] = make(add(r3, r1));  // Bottom: w + y >= 0
    f.planes[3] = make(sub(r3, r1));  // Top:    w - y >= 0
    f.planes[4] = make(r2);           // Near:   z >= 0 (SDL_GPU 0..1 depth)
    f.planes[5] = make(sub(r3, r2));  // Far:    w - z >= 0
    return f;
  }

  [[nodiscard]] bool intersectsBox(RenderMath::Vec3 lo,
                                   RenderMath::Vec3 hi) const
  {
    for (const auto& p : planes)
    {
      const float px = p[0] >= 0.0F ? hi.x : lo.x;
      const float py = p[1] >= 0.0F ? hi.y : lo.y;
      const float pz = p[2] >= 0.0F ? hi.z : lo.z;
      if ((p[0] * px) + (p[1] * py) + (p[2] * pz) + p[3] < 0.0F)
      {
        return false;
      }
    }
    return true;
  }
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
  /** Fragment alpha is edge coverage: soft cut-outs without sorting. */
  bool alphaToCoverage = false;
  /** Into the motion picture instead. */
  bool motion = false;
  /** Into the shadow maps instead of the picture. */
  bool shadow = false;
  /** A full-screen pass into this format, no depth, one sample. */
  SDL_GPUTextureFormat fullscreen = SDL_GPU_TEXTUREFORMAT_INVALID;
  /** And into a second picture of this one at the same time. */
  SDL_GPUTextureFormat fullscreenSecond = SDL_GPU_TEXTUREFORMAT_INVALID;
};

/** The pixels of a picture among the game's assets; empty if there is none. */
struct SheetPixels
{
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<std::byte> rgba;
};
SheetPixels readSheet(const char* file);

class Context
{
 public:
  Context(SDL_GPUDevice* gpuDevice, const MatchGraphics& wanted);

  [[nodiscard]] const MatchGraphics& graphics() const { return quality; }

  [[nodiscard]] SDL_GPUDevice* device() const { return gpu; }
  /** Pictures build on one another instead of standing alone. */
  [[nodiscard]] bool temporal() const { return overTime; }
  [[nodiscard]] SDL_GPUSampleCount samples() const { return sampleCount; }
  [[nodiscard]] SDL_GPUTextureFormat hdrFormat() const { return colorFormat; }
  /** Format of the finished picture: float when it is shown in HDR. */
  [[nodiscard]] SDL_GPUTextureFormat outputFormat() const
  {
    return hdrOutput ? HDR_FORMAT : OUTPUT_FORMAT;
  }
  void showInHdr() { hdrOutput = true; }
  [[nodiscard]] std::uint32_t shadowSize() const { return shadowResolution; }
  [[nodiscard]] SDL_GPUTextureFormat shadowDepthFormat() const
  {
    return shadowFormat;
  }
  [[nodiscard]] SDL_GPUShaderFormat shaderFormat() const
  {
    return activeShaderFormat;
  }
  [[nodiscard]] bool hasShaders() const
  {
    return activeShaderFormat != SDL_GPU_SHADERFORMAT_INVALID;
  }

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
  /** A picture of the game's assets with its mipmaps; null if there is none. */
  [[nodiscard]] SDL_GPUTexture* sheet(const char* file,
                                      SDL_GPUTextureFormat format) const;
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
  SDL_GPUTextureFormat colorFormat = HDR_FORMAT;
  bool hdrOutput = false;
  bool overTime = false;
  MatchGraphics quality;
  std::uint32_t shadowResolution = SHADOW_SIZE;
  SDL_GPUTextureFormat shadowFormat = DEPTH_FORMAT;
  SDL_GPUShaderFormat activeShaderFormat = SDL_GPU_SHADERFORMAT_INVALID;
  const char* shaderExt = ".spv";
  const char* shaderEntry = "main";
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

/** Of players and ball: their way across the screen since the last frame. */
inline constexpr SDL_GPUTextureFormat MOTION_FORMAT =
    SDL_GPU_TEXTUREFORMAT_R16G16_FLOAT;

/** How this picture relates to the last one; mirrors `Temporal` in
 * shaders/post_temporal.frag. */
struct TemporalUniforms
{
  using Vec4 = std::array<float, 4>;
  /** World to the last picture. */
  FrameUniforms::Mat4 before{};
  /** xy offset of this frame in its own pixels, z 1 to start afresh. */
  Vec4 jitter{};
  /** Shown size in pixels and its inverse. */
  Vec4 shown{};
  /** x highlight headroom, y 1 for linear output, z crispness. */
  Vec4 display{};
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
  /** The picture as it is drawn, and as it is shown (at least as large). */
  std::uint32_t width;
  std::uint32_t height;
  std::uint32_t shownWidth;
  std::uint32_t shownHeight;
  /** Brightest highlight over paper white: 1 on a normal screen. */
  float headroom = 1.0F;
  /** Set when the picture is built over several frames. */
  const TemporalUniforms* temporal = nullptr;
  SDL_GPUTexture* depth = nullptr;
  SDL_GPUTexture* motion = nullptr;
  /** The view without this frame's shift. */
  FrameUniforms::Mat4 steadyView{};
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
  /** Static geometry baked once into a cached directional shadow map. */
  virtual void drawStaticShadow(const Frame& /*frame*/,
                                SDL_GPURenderPass* /*pass*/)
  {
  }
  /** Moving or per-frame shadow casters drawn each frame. Defaults to
   * drawShadow() so existing custom passes remain source-compatible. */
  virtual void drawDynamicShadow(const Frame& frame, SDL_GPURenderPass* pass)
  {
    drawShadow(frame, pass);
  }
  /** Depth only, once per light; the light's index is vertex uniform 1. */
  virtual void drawShadow(const Frame& /*frame*/, SDL_GPURenderPass* /*pass*/)
  {
  }
  virtual void drawOpaque(const Frame& /*frame*/, SDL_GPURenderPass* /*pass*/)
  {
  }
  /** Moving things again, writing MOTION_FORMAT over the finished depth. */
  virtual void drawMotion(const Frame& /*frame*/, SDL_GPURenderPass* /*pass*/)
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

/** See makeGpuMatchRenderer(). */
SDL_Renderer* makeRenderer(SDL_Window* window, bool hdr);

/** sRGB `IM_COL32` to linear floats (alpha 1). */
std::array<float, 4> linearColor(ImU32 color);
}  // namespace MatchGpu
