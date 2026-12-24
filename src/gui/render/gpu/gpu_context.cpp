// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/render/gpu/gpu_context.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>

#include "global/logger.h"
#include "global/paths.h"

namespace MatchGpu
{
SheetPixels readSheet(const char* file)
{
  SheetPixels sheet;
  SDL_Surface* picture = SDL_LoadPNG(AssetPaths::file(file).c_str());
  SDL_Surface* rgba = picture != nullptr
                          ? SDL_ConvertSurface(picture, SDL_PIXELFORMAT_RGBA32)
                          : nullptr;
  SDL_DestroySurface(picture);
  if (rgba == nullptr) return sheet;
  sheet.width = static_cast<std::uint32_t>(rgba->w);
  sheet.height = static_cast<std::uint32_t>(rgba->h);
  const std::size_t line = static_cast<std::size_t>(sheet.width) * 4U;
  sheet.rgba.resize(line * sheet.height);
  for (std::size_t row = 0; row < sheet.height; ++row)
  {
    std::memcpy(sheet.rgba.data() + (row * line),
                static_cast<const std::byte*>(rgba->pixels) +
                    (row * static_cast<std::size_t>(rgba->pitch)),
                line);
  }
  SDL_DestroySurface(rgba);
  return sheet;
}

namespace
{
/** FM_GPU_SHADER_DIR, else the shaders installed with the game's assets, else
 * those of the build tree. */
std::string shaderDirectory()
{
  if (const char* configured = std::getenv("FM_GPU_SHADER_DIR");
      configured != nullptr)
  {
    return configured;
  }
  std::string installed = AssetPaths::file("assets/shaders");
  std::error_code error;
  return std::filesystem::is_directory(installed, error) ? installed
                                                         : FM_GPU_SHADER_DIR;
}

/** One kind of compiled shader a graphics driver may take. */
struct ShaderFiles
{
  SDL_GPUShaderFormat format;
  const char* ext;
  const char* entry;
};

constexpr std::array<ShaderFiles, 4> SHADER_FILES{{
    {SDL_GPU_SHADERFORMAT_SPIRV, ".spv", "main"},
    {SDL_GPU_SHADERFORMAT_MSL, ".metal", "main0"},
    {SDL_GPU_SHADERFORMAT_DXIL, ".dxil", "main"},
    {SDL_GPU_SHADERFORMAT_DXBC, ".dxbc", "main"},
}};

/** The first kind among `formats` whose files are there; null if none is. */
const ShaderFiles* shaderFilesFor(SDL_GPUShaderFormat formats)
{
  const std::string probe = shaderDirectory() + "/depth.frag";
  for (const ShaderFiles& files : SHADER_FILES)
  {
    std::error_code error;
    if ((formats & files.format) != 0U &&
        std::filesystem::exists(probe + files.ext, error))
    {
      return &files;
    }
  }
  return nullptr;
}

/** A staging buffer holding `data`; null when there is no memory for it. */
SDL_GPUTransferBuffer* stagingOf(SDL_GPUDevice* gpu,
                                 std::span<const std::byte> data)
{
  const SDL_GPUTransferBufferCreateInfo info{
      .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
      .size = static_cast<Uint32>(data.size()),
      .props = 0};
  SDL_GPUTransferBuffer* made = SDL_CreateGPUTransferBuffer(gpu, &info);
  if (made == nullptr) return nullptr;
  void* mapped = SDL_MapGPUTransferBuffer(gpu, made, false);
  if (mapped == nullptr)
  {
    SDL_ReleaseGPUTransferBuffer(gpu, made);
    return nullptr;
  }
  std::memcpy(mapped, data.data(), data.size());
  SDL_UnmapGPUTransferBuffer(gpu, made);
  return made;
}

void warn(const std::string& what)
{
  Logger::warn("GPU match view: " + what + ": " + SDL_GetError());
}

/** Precomputed 256-entry sRGB-to-linear LUT (eliminates ~800 std::pow/frame).
 */
const std::array<float, 256>& srgbLinearLut()
{
  static const std::array<float, 256> LUT = []
  {
    std::array<float, 256> table{};
    for (std::size_t i = 0; i < 256U; ++i)
    {
      const float v = static_cast<float>(i) / 255.0F;
      table[i] =
          v <= 0.04045F ? v / 12.92F : std::pow((v + 0.055F) / 1.055F, 2.4F);
    }
    return table;
  }();
  return LUT;
}
}  // namespace

Context::Context(SDL_GPUDevice* gpuDevice, const MatchGraphics& wanted)
    : gpu(gpuDevice), quality(wanted)
{
  // Prefer compact 32-bit float HDR (R11G11B10_UFLOAT) over 64-bit RGBA16F:
  // halves color & MSAA resolve bandwidth across Vulkan, Metal and D3D12.
  constexpr SDL_GPUTextureUsageFlags HDR_USAGE =
      SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
  if (SDL_GPUTextureSupportsFormat(gpu, HDR_COMPACT_FORMAT,
                                   SDL_GPU_TEXTURETYPE_2D, HDR_USAGE))
  {
    colorFormat = HDR_COMPACT_FORMAT;
  }

  const auto supportsMsaa = [gpuDevice, fmt = colorFormat](SDL_GPUSampleCount c)
  {
    return SDL_GPUTextureSupportsSampleCount(gpuDevice, fmt, c) &&
           SDL_GPUTextureSupportsSampleCount(gpuDevice, DEPTH_FORMAT, c);
  };
  // MSAA smooths pitch lines, players and crowd edges; FM_GPU_MSAA=1|2|4
  // overrides the player's setting.
  int requestedMsaa = quality.edgeSamples;
  const char* overTimeEnv = std::getenv("FM_GPU_TEMPORAL");
  overTime =
      (overTimeEnv != nullptr ? std::atoi(overTimeEnv) != 0
                              : quality.temporal) &&
      SDL_GPUTextureSupportsFormat(gpu, DEPTH_FORMAT, SDL_GPU_TEXTURETYPE_2D,
                                   SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET |
                                       SDL_GPU_TEXTUREUSAGE_SAMPLER);
  // Edges then get their samples over time.
  if (overTime) requestedMsaa = 1;
  if (const char* msaaEnv = std::getenv("FM_GPU_MSAA");
      msaaEnv != nullptr && !overTime)
  {
    requestedMsaa = std::atoi(msaaEnv);
  }
  if (requestedMsaa >= 4 && supportsMsaa(SDL_GPU_SAMPLECOUNT_4))
  {
    sampleCount = SDL_GPU_SAMPLECOUNT_4;
  }
  else if (requestedMsaa >= 2 && supportsMsaa(SDL_GPU_SAMPLECOUNT_2))
  {
    sampleCount = SDL_GPU_SAMPLECOUNT_2;
  }

  shadowResolution = static_cast<std::uint32_t>(quality.shadowSize);
  if (const char* shEnv = std::getenv("FM_GPU_SHADOW_SIZE"); shEnv != nullptr)
  {
    const int parsed = std::atoi(shEnv);
    if (parsed >= 512 && parsed <= 4096)
    {
      shadowResolution = static_cast<std::uint32_t>(parsed);
    }
  }

  // Prefer 16-bit depth for shadow maps (half the VRAM & memory bandwidth on
  // Vulkan, Metal and D3D12) with automatic fallback to D32_FLOAT.
  constexpr SDL_GPUTextureUsageFlags SHADOW_USAGE =
      SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
  if (SDL_GPUTextureSupportsFormat(gpu, SDL_GPU_TEXTUREFORMAT_D16_UNORM,
                                   SDL_GPU_TEXTURETYPE_2D_ARRAY,
                                   SHADOW_USAGE) &&
      SDL_GPUTextureSupportsFormat(gpu, SDL_GPU_TEXTUREFORMAT_D16_UNORM,
                                   SDL_GPU_TEXTURETYPE_2D, SHADOW_USAGE))
  {
    shadowFormat = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
  }

  if (const ShaderFiles* files = shaderFilesFor(SDL_GetGPUShaderFormats(gpu));
      files != nullptr)
  {
    activeShaderFormat = files->format;
    shaderExt = files->ext;
    shaderEntry = files->entry;
  }
}

SDL_GPUShader* Context::shader(const std::string& name,
                               SDL_GPUShaderStage stage,
                               const ShaderResources& resources) const
{
  if (activeShaderFormat == SDL_GPU_SHADERFORMAT_INVALID)
  {
    return nullptr;
  }
  std::ifstream file(shaderDirectory() + "/" + name + shaderExt,
                     std::ios::binary);
  const std::vector<char> code{std::istreambuf_iterator<char>(file), {}};
  if (code.empty())
  {
    Logger::warn("GPU match view: no shader " + name + shaderExt);
    return nullptr;
  }
  SDL_GPUShaderCreateInfo info{};
  info.code_size = code.size();
  info.code = reinterpret_cast<const Uint8*>(code.data());
  info.entrypoint = shaderEntry;
  info.format = activeShaderFormat;
  info.stage = stage;
  info.num_samplers = resources.samplers;
  info.num_storage_textures = resources.storageTextures;
  info.num_storage_buffers = resources.storageBuffers;
  info.num_uniform_buffers = resources.uniformBuffers;
  SDL_GPUShader* made = SDL_CreateGPUShader(gpu, &info);
  if (made == nullptr)
  {
    warn("shader " + name);
  }
  return made;
}

SDL_GPUGraphicsPipeline* Context::pipeline(const PipelineDesc& desc) const
{
  SDL_GPUShader* vertex =
      shader(desc.vertex, SDL_GPU_SHADERSTAGE_VERTEX, desc.vertexResources);
  // SDL always wants a fragment shader; depth-only passes use an empty one.
  SDL_GPUShader* fragment =
      desc.fragment.empty()
          ? shader("depth.frag", SDL_GPU_SHADERSTAGE_FRAGMENT,
                   {.uniformBuffers = 0})
          : shader(desc.fragment, SDL_GPU_SHADERSTAGE_FRAGMENT,
                   desc.fragmentResources);
  SDL_GPUGraphicsPipeline* made = nullptr;
  if (vertex != nullptr && fragment != nullptr)
  {
    const bool fullscreen = desc.fullscreen != SDL_GPU_TEXTUREFORMAT_INVALID;
    SDL_GPUColorTargetDescription color{};
    color.format = fullscreen    ? desc.fullscreen
                   : desc.motion ? MOTION_FORMAT
                                 : colorFormat;
    if (desc.blend != Blend::OPAQUE_DEPTH)
    {
      auto& blend = color.blend_state;
      blend.enable_blend = true;
      blend.color_blend_op = SDL_GPU_BLENDOP_ADD;
      blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
      blend.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
      blend.dst_color_blendfactor =
          desc.blend == Blend::ALPHA ? SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA
                                     : SDL_GPU_BLENDFACTOR_ONE;
      blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
      blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    }
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = vertex;
    info.fragment_shader = fragment;
    info.vertex_input_state.vertex_buffer_descriptions =
        desc.vertexBuffers.data();
    info.vertex_input_state.num_vertex_buffers =
        static_cast<Uint32>(desc.vertexBuffers.size());
    info.vertex_input_state.vertex_attributes = desc.vertexAttributes.data();
    info.vertex_input_state.num_vertex_attributes =
        static_cast<Uint32>(desc.vertexAttributes.size());
    info.primitive_type = desc.primitive;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = desc.cull;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    info.rasterizer_state.enable_depth_clip = true;
    if (desc.shadow)
    {
      info.rasterizer_state.enable_depth_bias = true;
      info.rasterizer_state.depth_bias_constant_factor = 1.0F;
      info.rasterizer_state.depth_bias_slope_factor = 2.0F;
    }
    else if (!fullscreen)
    {
      info.multisample_state.sample_count = sampleCount;
      info.multisample_state.enable_alpha_to_coverage =
          desc.alphaToCoverage && sampleCount != SDL_GPU_SAMPLECOUNT_1;
    }
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    info.depth_stencil_state.enable_depth_test = desc.depthTest && !fullscreen;
    info.depth_stencil_state.enable_depth_write =
        desc.depthWrite && !fullscreen;
    std::array<SDL_GPUColorTargetDescription, 2> targets{color, color};
    targets[1].format = desc.fullscreenSecond;
    const bool two = desc.fullscreenSecond != SDL_GPU_TEXTUREFORMAT_INVALID;
    info.target_info.color_target_descriptions = targets.data();
    info.target_info.num_color_targets = desc.shadow ? 0 : (two ? 2 : 1);
    info.target_info.has_depth_stencil_target = !fullscreen;
    info.target_info.depth_stencil_format =
        fullscreen ? SDL_GPU_TEXTUREFORMAT_INVALID
                   : (desc.shadow ? shadowFormat : DEPTH_FORMAT);
    made = SDL_CreateGPUGraphicsPipeline(gpu, &info);
    if (made == nullptr)
    {
      warn("pipeline " + desc.vertex + " + " + desc.fragment);
    }
  }
  if (vertex != nullptr)
  {
    SDL_ReleaseGPUShader(gpu, vertex);
  }
  if (fragment != nullptr)
  {
    SDL_ReleaseGPUShader(gpu, fragment);
  }
  return made;
}

SDL_GPUBuffer* Context::buffer(SDL_GPUBufferUsageFlags usage,
                               std::span<const std::byte> data) const
{
  if (data.empty())
  {
    return nullptr;
  }
  const auto size = static_cast<Uint32>(data.size());
  const SDL_GPUBufferCreateInfo info{.usage = usage, .size = size, .props = 0};
  SDL_GPUBuffer* made = SDL_CreateGPUBuffer(gpu, &info);
  SDL_GPUTransferBuffer* transfer =
      made != nullptr ? stagingOf(gpu, data) : nullptr;
  SDL_GPUCommandBuffer* commands =
      transfer != nullptr ? SDL_AcquireGPUCommandBuffer(gpu) : nullptr;
  if (commands == nullptr)
  {
    warn("buffer");
    SDL_ReleaseGPUTransferBuffer(gpu, transfer);
    SDL_ReleaseGPUBuffer(gpu, made);
    return nullptr;
  }
  SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
  const SDL_GPUTransferBufferLocation from{.transfer_buffer = transfer,
                                           .offset = 0};
  const SDL_GPUBufferRegion to{.buffer = made, .offset = 0, .size = size};
  SDL_UploadToGPUBuffer(copy, &from, &to, false);
  SDL_EndGPUCopyPass(copy);
  SDL_SubmitGPUCommandBuffer(commands);
  SDL_ReleaseGPUTransferBuffer(gpu, transfer);
  return made;
}

SDL_GPUTexture* Context::target(SDL_GPUTextureFormat format,
                                std::uint32_t width, std::uint32_t height,
                                SDL_GPUTextureUsageFlags usage,
                                SDL_GPUSampleCount count,
                                std::uint32_t layers) const
{
  SDL_GPUTextureCreateInfo info{};
  info.type =
      layers > 1 ? SDL_GPU_TEXTURETYPE_2D_ARRAY : SDL_GPU_TEXTURETYPE_2D;
  info.format = format;
  info.usage = usage;
  info.width = width;
  info.height = height;
  info.layer_count_or_depth = layers;
  info.num_levels = 1;
  info.sample_count = count;
  SDL_GPUTexture* made = SDL_CreateGPUTexture(gpu, &info);
  if (made == nullptr)
  {
    warn("render target");
  }
  return made;
}

SDL_GPUTexture* Context::sheet(const char* file,
                               SDL_GPUTextureFormat format) const
{
  const SheetPixels picture = readSheet(file);
  if (picture.rgba.empty()) return nullptr;
  return texture(format, picture.width, picture.height, picture.rgba, true);
}

SDL_GPUTexture* Context::texture(SDL_GPUTextureFormat format,
                                 std::uint32_t width, std::uint32_t height,
                                 std::span<const std::byte> data, bool mipmaps,
                                 std::uint32_t layers) const
{
  SDL_GPUTextureCreateInfo info{};
  info.type =
      layers > 1 ? SDL_GPU_TEXTURETYPE_2D_ARRAY : SDL_GPU_TEXTURETYPE_2D;
  info.format = format;
  info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
  if (mipmaps)
  {
    info.usage |= SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
  }
  info.width = width;
  info.height = height;
  info.layer_count_or_depth = layers;
  info.num_levels = 1;
  for (std::uint32_t size = std::max(width, height); mipmaps && size > 1;
       size /= 2)
  {
    ++info.num_levels;
  }
  info.sample_count = SDL_GPU_SAMPLECOUNT_1;
  SDL_GPUTexture* made = SDL_CreateGPUTexture(gpu, &info);
  SDL_GPUTransferBuffer* transfer =
      made != nullptr ? stagingOf(gpu, data) : nullptr;
  SDL_GPUCommandBuffer* commands =
      transfer != nullptr ? SDL_AcquireGPUCommandBuffer(gpu) : nullptr;
  if (commands == nullptr)
  {
    warn("texture");
    SDL_ReleaseGPUTransferBuffer(gpu, transfer);
    SDL_ReleaseGPUTexture(gpu, made);
    return nullptr;
  }
  SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
  for (std::uint32_t layer = 0; layer < layers; ++layer)
  {
    SDL_GPUTextureTransferInfo from{};
    from.transfer_buffer = transfer;
    from.offset = static_cast<Uint32>(data.size() / layers * layer);
    SDL_GPUTextureRegion to{};
    to.texture = made;
    to.layer = layer;
    to.w = width;
    to.h = height;
    to.d = 1;
    SDL_UploadToGPUTexture(copy, &from, &to, false);
  }
  SDL_EndGPUCopyPass(copy);
  if (mipmaps)
  {
    SDL_GenerateMipmapsForGPUTexture(commands, made);
  }
  SDL_SubmitGPUCommandBuffer(commands);
  SDL_ReleaseGPUTransferBuffer(gpu, transfer);
  return made;
}

SDL_GPUSampler* Context::sampler(SDL_GPUFilter filter,
                                 SDL_GPUSamplerAddressMode address,
                                 bool anisotropic, bool shadowCompare) const
{
  SDL_GPUSamplerCreateInfo info{};
  info.min_filter = filter;
  info.mag_filter = filter;
  info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
  info.address_mode_u = address;
  info.address_mode_v = address;
  info.address_mode_w = address;
  info.max_lod = 1000.0F;
  // Detail for the picture as shown, not for the smaller one drawn.
  if (overTime && anisotropic)
  {
    info.mip_lod_bias = std::log2(std::clamp(quality.renderScale, 0.4F, 1.0F));
  }
  info.enable_anisotropy = anisotropic;
  info.max_anisotropy = anisotropic ? 4.0F : 1.0F;
  info.enable_compare = shadowCompare;
  info.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
  return SDL_CreateGPUSampler(gpu, &info);
}

void StreamBuffer::upload(const Context& context, SDL_GPUCopyPass* copy,
                          std::span<const std::byte> data)
{
  if (data.empty())
  {
    return;
  }
  const auto size = static_cast<Uint32>(data.size());
  if (size > capacity)
  {
    release(context);
    capacity = size + (size / 2);
    const SDL_GPUBufferCreateInfo info{
        .usage = usage, .size = capacity, .props = 0};
    gpuBuffer = SDL_CreateGPUBuffer(context.device(), &info);
    const SDL_GPUTransferBufferCreateInfo staging{
        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
        .size = capacity,
        .props = 0};
    transfer = SDL_CreateGPUTransferBuffer(context.device(), &staging);
  }
  void* mapped =
      gpuBuffer != nullptr && transfer != nullptr
          ? SDL_MapGPUTransferBuffer(context.device(), transfer, true)
          : nullptr;
  if (mapped == nullptr)
  {
    warn("stream buffer");
    release(context);
    return;
  }
  std::memcpy(mapped, data.data(), size);
  SDL_UnmapGPUTransferBuffer(context.device(), transfer);
  const SDL_GPUTransferBufferLocation from{.transfer_buffer = transfer,
                                           .offset = 0};
  const SDL_GPUBufferRegion to{.buffer = gpuBuffer, .offset = 0, .size = size};
  SDL_UploadToGPUBuffer(copy, &from, &to, true);
}

void StreamBuffer::release(const Context& context)
{
  SDL_ReleaseGPUBuffer(context.device(), gpuBuffer);
  SDL_ReleaseGPUTransferBuffer(context.device(), transfer);
  gpuBuffer = nullptr;
  transfer = nullptr;
  capacity = 0;
}

SDL_Renderer* makeRenderer(SDL_Window* window, bool hdr)
{
  constexpr SDL_GPUShaderFormat ALL =
      SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL |
      SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_DXBC;
  if (shaderFilesFor(ALL) == nullptr)
  {
    Logger::info("GPU match view: no shaders in " + shaderDirectory());
    return nullptr;
  }
  const SDL_PropertiesID props = SDL_CreateProperties();
  SDL_SetStringProperty(props, SDL_PROP_RENDERER_CREATE_NAME_STRING,
                        SDL_GPU_RENDERER);
  SDL_SetPointerProperty(props, SDL_PROP_RENDERER_CREATE_WINDOW_POINTER,
                         window);
  if (hdr)
  {
    SDL_SetNumberProperty(props,
                          SDL_PROP_RENDERER_CREATE_OUTPUT_COLORSPACE_NUMBER,
                          SDL_COLORSPACE_SRGB_LINEAR);
  }
  // SDL then picks a driver that takes the shaders at hand: Vulkan rather than
  // Direct3D on Windows when they are SPIR-V.
  const auto offer = [props](const char* property, SDL_GPUShaderFormat format)
  {
    SDL_SetBooleanProperty(props, property, shaderFilesFor(format) != nullptr);
  };
  offer(SDL_PROP_RENDERER_CREATE_GPU_SHADERS_SPIRV_BOOLEAN,
        SDL_GPU_SHADERFORMAT_SPIRV);
  offer(SDL_PROP_RENDERER_CREATE_GPU_SHADERS_DXIL_BOOLEAN,
        SDL_GPU_SHADERFORMAT_DXIL);
  offer(SDL_PROP_RENDERER_CREATE_GPU_SHADERS_MSL_BOOLEAN,
        SDL_GPU_SHADERFORMAT_MSL);
  SDL_Renderer* made = SDL_CreateRendererWithProperties(props);
  SDL_DestroyProperties(props);
  if (made == nullptr)
  {
    warn("renderer");
    return nullptr;
  }
  SDL_GPUDevice* device = SDL_GetGPURendererDevice(made);
  if (device == nullptr ||
      shaderFilesFor(SDL_GetGPUShaderFormats(device)) == nullptr)
  {
    Logger::info("GPU match view: no shaders for this graphics driver");
    SDL_DestroyRenderer(made);
    return nullptr;
  }
  // No finished pictures waiting in line: each one more is a frame of delay
  // between the stick and the pitch.
  SDL_SetGPUAllowedFramesInFlight(device, 1);
  return made;
}

std::array<float, 4> linearColor(ImU32 color)
{
  const auto& lut = srgbLinearLut();
  return {lut[(color >> IM_COL32_R_SHIFT) & 0xFFU],
          lut[(color >> IM_COL32_G_SHIFT) & 0xFFU],
          lut[(color >> IM_COL32_B_SHIFT) & 0xFFU], 1.0F};
}
}  // namespace MatchGpu
