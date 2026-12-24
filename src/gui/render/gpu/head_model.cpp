// -----------------------------------------------------------------------------
//  Football Management Project
//  Copyright (c) 2025 - 2026 Flavio Milinanni. All Rights Reserved.
//
//  This file is part of the Football Management Project.
//  See the LICENSE file in the project root.
// -----------------------------------------------------------------------------

#include "gui/render/gpu/head_model.h"

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_surface.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <span>
#include <string>

#include "global/logger.h"
#include "global/paths.h"

namespace MatchGpu
{
namespace
{
/** One corner of the shared mesh; positions are looked up by its number. */
struct Corner
{
  std::array<float, 2> uv{};
  /** Kind of surface, beard, share of the head bone, tile or side. */
  std::array<std::uint8_t, 4> info{};
};

/** Reads plain values off a file held in memory; false past its end. */
class Reader
{
 public:
  explicit Reader(std::span<const std::byte> bytes) : rest(bytes) {}
  template <typename T>
  bool into(std::vector<T>& out, std::size_t count)
  {
    if (count > rest.size() / sizeof(T)) return false;
    out.resize(count);
    if (count > 0U) std::memcpy(out.data(), rest.data(), count * sizeof(T));
    rest = rest.subspan(count * sizeof(T));
    return true;
  }

 private:
  std::span<const std::byte> rest;
};
}  // namespace

bool HeadModel::read(const Context& context)
{
  std::size_t size = 0;
  void* data =
      SDL_LoadFile(AssetPaths::file("assets/models/heads.bin").c_str(), &size);
  if (data == nullptr) return false;
  const std::vector<std::byte> bytes(
      static_cast<const std::byte*>(data),
      static_cast<const std::byte*>(data) + size);
  SDL_free(data);

  Reader reader(bytes);
  std::vector<char> magic;
  std::vector<std::uint32_t> header;
  if (!reader.into(magic, 4) ||
      std::string(magic.begin(), magic.end()) != "FMHD" ||
      !reader.into(header, 8) || header[0] != 1U)
  {
    return false;
  }
  const std::uint32_t people = header[1];
  const std::uint32_t corners = header[2];
  const std::uint32_t indexCount = header[3];
  const std::uint32_t expressions = header[4];
  hairs = header[5];
  brows = header[6];
  // The shader knows four expressions; indices have 16 bits.
  if (people == 0U || people > 64U || corners == 0U || corners > 65535U ||
      indexCount > 1000000U || expressions != 4U || hairs > 32U ||
      brows == 0U || brows > 32U)
  {
    return false;
  }
  std::vector<std::uint32_t> spans;
  std::vector<float> means;
  std::vector<float> uvs;
  std::vector<std::uint8_t> info;
  std::vector<std::uint32_t> shapes;
  std::vector<std::uint16_t> indices;
  const std::size_t parts = 2U + brows + hairs;
  if (!reader.into(spans, parts * 2U) || !reader.into(races, people) ||
      !reader.into(means, 9) || !reader.into(uvs, corners * 2U) ||
      !reader.into(info, corners * 4U) ||
      !reader.into(shapes, std::size_t{people + expressions} * corners * 2U) ||
      !reader.into(indices, indexCount))
  {
    return false;
  }
  if (std::ranges::any_of(races,
                          [](std::uint32_t race) { return race > 2U; }) ||
      std::ranges::any_of(
          indices, [corners](std::uint16_t index) { return index >= corners; }))
  {
    return false;
  }
  ranges.clear();
  for (std::size_t part = 0; part < parts; ++part)
  {
    const Range range{.first = spans[part * 2U],
                      .count = spans[(part * 2U) + 1U]};
    if (range.first > indexCount || range.count > indexCount - range.first)
    {
      return false;
    }
    ranges.push_back(range);
  }
  for (std::size_t race = 0; race < 3U; ++race)
  {
    look.skinMean[race] = {means[race * 3U], means[(race * 3U) + 1U],
                           means[(race * 3U) + 2U], 0.0F};
  }
  look.skinMean[0][3] = static_cast<float>(hairs);
  std::vector<Corner> mesh(corners);
  for (std::size_t i = 0; i < corners; ++i)
  {
    mesh[i].uv = {uvs[i * 2U], uvs[(i * 2U) + 1U]};
    std::copy_n(info.begin() + static_cast<std::ptrdiff_t>(i * 4U), 4,
                mesh[i].info.begin());
  }
  look.sheet = {context.samples() == SDL_GPU_SAMPLECOUNT_4   ? 4.0F
                : context.samples() == SDL_GPU_SAMPLECOUNT_2 ? 2.0F
                                                             : 1.0F,
                static_cast<float>(header[7]), static_cast<float>(corners),
                static_cast<float>(people)};
  cornerBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_VERTEX, mesh);
  shapeBuffer =
      context.bufferOf(SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, shapes);
  indexBuffer = context.bufferOf(SDL_GPU_BUFFERUSAGE_INDEX, indices);
  return cornerBuffer != nullptr && shapeBuffer != nullptr &&
         indexBuffer != nullptr;
}

bool HeadModel::create(const Context& context)
{
  loaded = false;
  if (!read(context))
  {
    Logger::warn("GPU match view: no detailed heads, using plain ones");
    return false;
  }
  skinSheet = context.sheet("assets/models/heads_skin.png",
                            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB);
  hairSheet = context.sheet("assets/models/heads_hair.png",
                            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM);
  sheetSampler =
      context.sampler(SDL_GPU_FILTER_LINEAR,
                      SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, true, false);

  PipelineDesc solid;
  solid.vertex = "head.vert";
  solid.fragment = "head.frag";
  solid.vertexResources = {.storageBuffers = 2, .uniformBuffers = 2};
  solid.fragmentResources = {.samplers = 3, .uniformBuffers = 2};
  solid.vertexBuffers = {{.slot = 0,
                          .pitch = sizeof(Corner),
                          .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
                          .instance_step_rate = 0}};
  solid.vertexAttributes = {
      {.location = 0,
       .buffer_slot = 0,
       .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
       .offset = static_cast<Uint32>(offsetof(Corner, uv))},
      {.location = 1,
       .buffer_slot = 0,
       .format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4,
       .offset = static_cast<Uint32>(offsetof(Corner, info))}};
  solidPipeline = context.pipeline(solid);

  PipelineDesc hair = solid;
  hair.fragment = "head_hair.frag";
  hair.cull = SDL_GPU_CULLMODE_NONE;
  hairPipeline = context.pipeline(hair);

  PipelineDesc shadow = solid;
  shadow.vertex = "head_shadow.vert";
  shadow.fragment.clear();
  shadow.vertexResources = {.storageBuffers = 2, .uniformBuffers = 3};
  shadow.fragmentResources = {};
  shadow.cull = SDL_GPU_CULLMODE_NONE;
  shadow.shadow = true;
  shadowPipeline = context.pipeline(shadow);
  shadow.fragment = "head_hair_shadow.frag";
  shadow.fragmentResources = {.samplers = 1, .uniformBuffers = 1};
  hairShadowPipeline = context.pipeline(shadow);

  if (context.temporal())
  {
    PipelineDesc motion = solid;
    motion.vertex = "head_motion.vert";
    motion.fragment = "motion.frag";
    motion.vertexResources = {.storageBuffers = 3, .uniformBuffers = 2};
    motion.fragmentResources = {.uniformBuffers = 0};
    motion.cull = SDL_GPU_CULLMODE_NONE;
    motion.motion = true;
    motion.depthWrite = false;
    motionPipeline = context.pipeline(motion);
    motion.fragment = "head_hair_motion.frag";
    motion.fragmentResources = {.samplers = 1, .uniformBuffers = 2};
    hairMotionPipeline = context.pipeline(motion);
    if (motionPipeline == nullptr || hairMotionPipeline == nullptr)
    {
      return false;
    }
  }

  loaded = skinSheet != nullptr && hairSheet != nullptr &&
           sheetSampler != nullptr && solidPipeline != nullptr &&
           hairPipeline != nullptr && shadowPipeline != nullptr &&
           hairShadowPipeline != nullptr;
  return loaded;
}

void HeadModel::release(const Context& context)
{
  SDL_GPUDevice* device = context.device();
  SDL_ReleaseGPUGraphicsPipeline(device, solidPipeline);
  SDL_ReleaseGPUGraphicsPipeline(device, hairPipeline);
  SDL_ReleaseGPUGraphicsPipeline(device, shadowPipeline);
  SDL_ReleaseGPUGraphicsPipeline(device, motionPipeline);
  SDL_ReleaseGPUGraphicsPipeline(device, hairShadowPipeline);
  SDL_ReleaseGPUGraphicsPipeline(device, hairMotionPipeline);
  SDL_ReleaseGPUBuffer(device, cornerBuffer);
  SDL_ReleaseGPUBuffer(device, shapeBuffer);
  SDL_ReleaseGPUBuffer(device, indexBuffer);
  SDL_ReleaseGPUTexture(device, skinSheet);
  SDL_ReleaseGPUTexture(device, hairSheet);
  SDL_ReleaseGPUSampler(device, sheetSampler);
  loaded = false;
}

HeadModel::Choice HeadModel::choose(const MatchFigure& figure) const
{
  const auto green = (figure.skin >> IM_COL32_G_SHIFT) & 0xFFU;
  const auto hairRed = (figure.hair >> IM_COL32_R_SHIFT) & 0xFFU;
  const std::uint32_t roll = (figure.seed * 2654435761U) >> 8U;
  constexpr std::uint32_t DARK_SKIN = 115;
  constexpr std::uint32_t DARK_HAIR = 50;
  const bool dark = green < DARK_SKIN;
  std::uint32_t race = dark ? 1U : 0U;
  if (!dark && hairRed < DARK_HAIR && roll % 5U == 0U) race = 2U;

  Choice choice;
  choice.photo = race;
  const auto fits = static_cast<std::uint32_t>(std::ranges::count(races, race));
  std::uint32_t nth = fits > 0U ? (roll / 5U) % fits : 0U;
  for (std::uint32_t person = 0; person < races.size(); ++person)
  {
    if (races[person] == race && nth-- == 0U)
    {
      choice.person = person;
      break;
    }
  }
  choice.brow = (roll / 60U) % brows;
  // Haircuts of the file: tousled, wavy, combed back, curls.
  constexpr std::array<int, 5> STRAIGHT{0, -1, 1, 2, -1};
  constexpr std::array<int, 5> CURLY{-1, -1, 3, 3, -1};
  const auto style =
      static_cast<std::size_t>(std::clamp(figure.hairStyle, 0, 4));
  choice.hair = dark ? CURLY[style] : STRAIGHT[style];
  if (choice.hair >= static_cast<int>(hairs)) choice.hair = -1;
  return choice;
}

void HeadModel::bind(SDL_GPURenderPass* pass, SDL_GPUBuffer* figures) const
{
  const SDL_GPUBufferBinding corners{.buffer = cornerBuffer, .offset = 0};
  const SDL_GPUBufferBinding order{.buffer = indexBuffer, .offset = 0};
  SDL_BindGPUVertexBuffers(pass, 0, &corners, 1);
  SDL_BindGPUIndexBuffer(pass, &order, SDL_GPU_INDEXELEMENTSIZE_16BIT);
  const std::array<SDL_GPUBuffer*, 2> storage{figures, shapeBuffer};
  SDL_BindGPUVertexStorageBuffers(pass, 0, storage.data(),
                                  static_cast<Uint32>(storage.size()));
}

void HeadModel::drawRange(SDL_GPURenderPass* pass, const Range& range,
                          std::uint32_t instance)
{
  SDL_DrawGPUIndexedPrimitives(pass, range.count, 1, range.first, 0, instance);
}

void HeadModel::bindHairSheet(SDL_GPURenderPass* pass) const
{
  const SDL_GPUTextureSamplerBinding binding{.texture = hairSheet,
                                             .sampler = sheetSampler};
  SDL_BindGPUFragmentSamplers(pass, 0, &binding, 1);
}

void HeadModel::drawHaircut(SDL_GPURenderPass* pass, const Wearer& wearer) const
{
  if (wearer.head.hair < 0) return;
  drawRange(pass,
            ranges[2U + brows + static_cast<std::size_t>(wearer.head.hair)],
            wearer.instance);
}

void HeadModel::draw(const Frame& frame, SDL_GPURenderPass* pass,
                     SDL_GPUBuffer* figures,
                     const std::vector<Wearer>& wearers) const
{
  if (!loaded || wearers.empty()) return;
  const std::array<SDL_GPUTextureSamplerBinding, 3> bindings{{
      frame.shadowMap,
      {.texture = skinSheet, .sampler = sheetSampler},
      {.texture = hairSheet, .sampler = sheetSampler},
  }};
  SDL_BindGPUGraphicsPipeline(pass, solidPipeline);
  bind(pass, figures);
  SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(),
                              static_cast<Uint32>(bindings.size()));
  SDL_PushGPUVertexUniformData(frame.commands, 1, &look, sizeof(look));
  SDL_PushGPUFragmentUniformData(frame.commands, 1, &look, sizeof(look));
  for (const Wearer& wearer : wearers)
  {
    drawRange(pass, ranges[0], wearer.instance);
  }
  SDL_BindGPUGraphicsPipeline(pass, hairPipeline);
  bind(pass, figures);
  SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(),
                              static_cast<Uint32>(bindings.size()));
  for (const Wearer& wearer : wearers)
  {
    drawRange(pass, ranges[1], wearer.instance);
    drawRange(pass, ranges[2U + wearer.head.brow], wearer.instance);
    drawHaircut(pass, wearer);
  }
}

void HeadModel::drawShadow(const Frame& frame, SDL_GPURenderPass* pass,
                           SDL_GPUBuffer* figures,
                           const std::vector<Wearer>& wearers) const
{
  if (!loaded || wearers.empty()) return;
  SDL_BindGPUGraphicsPipeline(pass, shadowPipeline);
  SDL_PushGPUVertexUniformData(frame.commands, 2, &look, sizeof(look));
  bind(pass, figures);
  for (const Wearer& wearer : wearers)
  {
    drawRange(pass, ranges[0], wearer.instance);
  }
  SDL_BindGPUGraphicsPipeline(pass, hairShadowPipeline);
  bind(pass, figures);
  bindHairSheet(pass);
  for (const Wearer& wearer : wearers)
  {
    drawHaircut(pass, wearer);
  }
}

void HeadModel::drawMotion(const Frame& frame, SDL_GPURenderPass* pass,
                           Steps steps, SDL_GPUBuffer* figures,
                           SDL_GPUBuffer* oldFigures,
                           const std::vector<Wearer>& wearers) const
{
  if (!loaded || motionPipeline == nullptr || wearers.empty()) return;
  SDL_BindGPUGraphicsPipeline(pass, motionPipeline);
  bind(pass, figures);
  SDL_BindGPUVertexStorageBuffers(pass, 2, &oldFigures, 1);
  steps.sheet = look.sheet;
  SDL_PushGPUVertexUniformData(frame.commands, 1, &steps, sizeof(steps));
  for (const Wearer& wearer : wearers)
  {
    drawRange(pass, ranges[0], wearer.instance);
  }
  SDL_BindGPUGraphicsPipeline(pass, hairMotionPipeline);
  bind(pass, figures);
  SDL_BindGPUVertexStorageBuffers(pass, 2, &oldFigures, 1);
  bindHairSheet(pass);
  SDL_PushGPUFragmentUniformData(frame.commands, 1, &look, sizeof(look));
  for (const Wearer& wearer : wearers)
  {
    drawRange(pass, ranges[1], wearer.instance);
    drawRange(pass, ranges[2U + wearer.head.brow], wearer.instance);
    drawHaircut(pass, wearer);
  }
}
}  // namespace MatchGpu
